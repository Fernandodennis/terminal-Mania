#include <ncurses.h>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include "parser.hpp"
#include <stb_vorbis.c>
#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>

using namespace std;
namespace fs = std::filesystem;

// ============================================================
// STRUCT UNTUK MENYIMPAN INFO LAGU
// ============================================================
struct SongInfo {
    string osuPath;      // Path lengkap file .osu
    string displayName;  // Nama lagu untuk ditampilkan
    int highscore;       // Highscore dari file .txt (FITUR 5)
};

// ============================================================
// FITUR 1: SCAN FOLDER UNTUK DETEKSI FILE .osu
// ============================================================
// Fungsi ini membaca semua file .osu di folder "songs"
// dan mengembalikan vector berisi info setiap lagu.
vector<SongInfo> scanSongs(const string& folder) {
    vector<SongInfo> songs;
    
    // Jika folder tidak ada, buat folder
    if (!fs::exists(folder)) {
        fs::create_directory(folder);
    }
    
    // Perulangan untuk setiap file di folder
    for (const auto& entry : fs::directory_iterator(folder)) {
        // Cek apakah file berekstensi .osu
        if (entry.is_regular_file() && entry.path().extension() == ".osu") {
            SongInfo song;
            song.osuPath = entry.path().string();
            
            // Ambil nama file tanpa path dan ekstensi
            string filename = entry.path().filename().string();
            size_t extPos = filename.find(".osu");
            if (extPos != string::npos) {
                filename = filename.substr(0, extPos);
            }
            song.displayName = filename;
            
            // FITUR 5: Baca highscore dari file .txt
            fs::path scorePath = entry.path();
            scorePath.replace_extension(".txt");
            song.highscore = 0;
            if (fs::exists(scorePath)) {
                ifstream in(scorePath);
                if (in.is_open()) {
                    in >> song.highscore;
                    in.close();
                }
            } else {
                // Buat file .txt baru jika belum ada
                ofstream out(scorePath);
                if (out.is_open()) {
                    out << "0";
                    out.close();
                }
            }
            
            songs.push_back(song);
        }
    }
    
    return songs;
}

// ============================================================
// FITUR 5: SIMPAN HIGHSCORE
// ============================================================
void saveHighscore(const string& osuPath, int score) {
    fs::path scorePath = osuPath;
    scorePath.replace_extension(".txt");
    
    int oldHighscore = 0;
    ifstream in(scorePath);
    if (in.is_open()) {
        in >> oldHighscore;
        in.close();
    }
    
    if (score > oldHighscore) {
        ofstream out(scorePath);
        if (out.is_open()) {
            out << score;
            out.close();
        }
    }
}

// ============================================================
// FITUR 2 & 5: MAIN MENU UNTUK MEMILIH LAGU
// ============================================================
// Menampilkan daftar lagu + highscore, navigasi W/S, ENTER untuk pilih.
int showMainMenu(vector<SongInfo>& songList, int& selectedSong) {
    int menuChoice = 0;
    int scrollOffset = 0;
    const int maxVisibleSongs = 10;
    
    while (true) {
        erase();
        int height, width;
        getmaxyx(stdscr, height, width);
        
        // Header
        mvprintw(2, (width - 28)/2, "=== OSU! MANIA NCURSES ===");
        mvprintw(3, (width - 28)/2, "Total songs: %d", (int)songList.size());
        mvprintw(5, (width - 20)/2, "SELECT A SONG:");
        
        // Logika scrolling
        if (menuChoice < scrollOffset) scrollOffset = menuChoice;
        if (menuChoice >= scrollOffset + maxVisibleSongs) 
            scrollOffset = menuChoice - maxVisibleSongs + 1;
        
        // Tampilkan daftar lagu (FITUR 5: highscore ditampilkan)
        for (int i = 0; i < (int)songList.size(); i++) {
            if (i < scrollOffset || i >= scrollOffset + maxVisibleSongs) continue;
            
            int yPos = 7 + (i - scrollOffset);
            
            if (i == menuChoice) attron(A_REVERSE | A_BOLD);
            mvprintw(yPos, (width - 60)/2, "%-40s | HS: %6d", 
                     songList[i].displayName.c_str(), songList[i].highscore);
            if (i == menuChoice) attroff(A_REVERSE | A_BOLD);
        }
        
        // Petunjuk
        mvprintw(height - 2, 2, "W/S: Navigate | ENTER: Play | Q: Quit");
        refresh();
        
        // Input user
        int ch = getch();
        if (ch == 'q' || ch == 'Q') return -1;
        
        if ((ch == 'w' || ch == 'W' || ch == KEY_UP) && !songList.empty())
            menuChoice = (menuChoice - 1 + songList.size()) % songList.size();
        
        if ((ch == 's' || ch == 'S' || ch == KEY_DOWN) && !songList.empty())
            menuChoice = (menuChoice + 1) % songList.size();
        
        if ((ch == '\n' || ch == KEY_ENTER) && !songList.empty()) {
            selectedSong = menuChoice;
            return 1;
        }
        
        napms(30);
    }
}

// ============================================================
// FUNGSI COUNTDOWN 3-2-1
// ============================================================
void showCountdown() {
    for (int i = 3; i >= 1; i--) {
        erase();
        int height, width;
        getmaxyx(stdscr, height, width);
        attron(A_BOLD | COLOR_PAIR(4));
        mvprintw(height/2, (width - 1)/2, "%d", i);
        attroff(A_BOLD | COLOR_PAIR(4));
        refresh();
        napms(1000);
    }
    
    erase();
    int height, width;
    getmaxyx(stdscr, height, width);
    attron(A_BOLD | COLOR_PAIR(2));
    mvprintw(height/2, (width - 4)/2, "GO!");
    attroff(A_BOLD | COLOR_PAIR(2));
    refresh();
    napms(500);
}

// ============================================================
// FITUR 3 & 4: RESULT SCREEN
// ============================================================
// Menampilkan skor akhir, akurasi, detail judgment, dan highscore.
// Tekan ENTER untuk kembali ke menu (FITUR 4).
void showResultScreen(SongInfo& song, int finalScore, int maxCombo,
                      int p, int g, int b, int m, bool failed) {
    // Hitung total note dan akurasi
    int totalNotes = p + g + b + m;
    float accuracy = 0.0f;
    if (totalNotes > 0) {
        accuracy = ((p * 100.0f) + (g * 66.0f) + (b * 33.0f)) / totalNotes;
    }
    
    // FITUR 5: Simpan highscore
    saveHighscore(song.osuPath, finalScore);
    
    // Baca highscore terbaru
    fs::path scorePath = song.osuPath;
    scorePath.replace_extension(".txt");
    int highscore = 0;
    ifstream in(scorePath);
    if (in.is_open()) {
        in >> highscore;
        in.close();
    }
