#include <ncurses.h>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <chrono>
#include <fstream>
#include <filesystem>
#include "parser.hpp"
#include <stb_vorbis.c>
#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>

using namespace std;
namespace fs = std::filesystem;

// ==========================================
// STRUCT UNTUK LAGU (sesuai materi struct)
// ==========================================
struct SongInfo {
    string osuPath;      // Path lengkap file .osu
    string displayName;  // Nama lagu untuk ditampilkan
    int highscore;       // Highscore dari file .txt
};

// ==========================================
// FUNGSI SCAN FOLDER (FITUR 1: DETEKSI FILE .osu)
// ==========================================
// Menggunakan std::filesystem untuk membaca isi folder
// Sesuai materi Pertemuan 9 (File Text) dan struct
vector<SongInfo> scanSongs(const string& folder) {
    vector<SongInfo> songs;
    
    // Jika folder tidak ada, buat folder
    if (!fs::exists(folder)) {
        fs::create_directory(folder);
    }
    
    // Perulangan untuk setiap file di folder (materi Pertemuan 4)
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
            
            // Baca highscore dari file .txt (materi Pertemuan 9)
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

// ==========================================
// FUNGSI SIMPAN SCORE (FITUR 3 & 5)
// ==========================================
void saveHighscore(const string& osuPath, int score) {
    fs::path scorePath = osuPath;
    scorePath.replace_extension(".txt");
    
    // Baca highscore lama
    int oldHighscore = 0;
    ifstream in(scorePath);
    if (in.is_open()) {
        in >> oldHighscore;
        in.close();
    }
    
    // Simpan jika skor baru lebih tinggi (percabangan)
    if (score > oldHighscore) {
        ofstream out(scorePath);
        if (out.is_open()) {
            out << score;
            out.close();
        }
    }
}

// ==========================================
// FUNGSI MAIN MENU (FITUR 2 & 5)
// ==========================================
int showMainMenu(vector<SongInfo>& songList, int& selectedSong) {
    int menuChoice = 0;
    int scrollOffset = 0;
    const int maxVisibleSongs = 10;
    
    // Perulangan while untuk menu (materi Pertemuan 4)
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
        
        // Tampilkan daftar lagu (perulangan for)
        for (int i = 0; i < (int)songList.size(); i++) {
            if (i < scrollOffset || i >= scrollOffset + maxVisibleSongs) continue;
            
            int yPos = 7 + (i - scrollOffset);
            
            // Highlight lagu yang dipilih (percabangan)
            if (i == menuChoice) attron(A_REVERSE | A_BOLD);
            
            // FITUR 5: Tampilkan highscore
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

// ==========================================
// FUNGSI COUNTDOWN 3-2-1
// ==========================================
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

// ==========================================
// FUNGSI PAUSE MENU
// ==========================================
bool showPauseMenu() {
    int choice = 0;
    while (true) {
        erase();
        int height, width;
        getmaxyx(stdscr, height, width);
        
        mvprintw(height/2 - 3, (width - 20)/2, "=== PAUSED ===");
        
        if (choice == 0) attron(A_REVERSE | A_BOLD);
        mvprintw(height/2 - 1, (width - 20)/2, "Resume");
        if (choice == 0) attroff(A_REVERSE | A_BOLD);
        
        if (choice == 1) attron(A_REVERSE | A_BOLD);
        mvprintw(height/2 + 1, (width - 20)/2, "Quit to Menu");
        if (choice == 1) attroff(A_REVERSE | A_BOLD);
        
        mvprintw(height - 2, (width - 30)/2, "W/S: Navigate | ENTER: Select");
        refresh();
        
        int ch = getch();
        if (ch == 'w' || ch == 'W' || ch == KEY_UP) choice = 0;
        if (ch == 's' || ch == 'S' || ch == KEY_DOWN) choice = 1;
        if (ch == '\n' || ch == KEY_ENTER) {
            if (choice == 0) return false;
            else return true;
        }
        if (ch == 27) return false;
        napms(30);
    }
}

// ==========================================
// FUNGSI RESULT SCREEN (FITUR 3 & 4)
// ==========================================
void showResultScreen(SongInfo& song, int finalScore, int maxCombo, 
                      int p, int g, int b, int m, bool failed) {
    // Hitung total note dan akurasi
    int totalNotes = p + g + b + m;
    float accuracy = 0.0f;
    if (totalNotes > 0) {
        accuracy = ((p * 100.0f) + (g * 66.0f) + (b * 33.0f)) / totalNotes;
    }
    
    // Simpan highscore (FITUR 5)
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
    
    // FITUR 4: Tampilkan result sampai user menekan tombol
    while (true) {
        erase();
        int height, width;
        getmaxyx(stdscr, height, width);
        
        // Header
        if (failed) {
            attron(COLOR_PAIR(3) | A_BOLD);
            mvprintw(height/2 - 10, (width - 30)/2, "=== SONG FAILED ===");
            attroff(COLOR_PAIR(3) | A_BOLD);
        } else {
            attron(A_BOLD);
            mvprintw(height/2 - 10, (width - 30)/2, "=== SONG FINISHED ===");
            attroff(A_BOLD);
        }
        
        // Nama lagu
        mvprintw(height/2 - 8, (width - 40)/2, "Song: %s", song.displayName.c_str());
        
        // Score & Combo
        mvprintw(height/2 - 6, (width - 30)/2, "Final Score: %d", finalScore);
        mvprintw(height/2 - 4, (width - 30)/2, "Max Combo: %d", maxCombo);
        
        // Akurasi
        attron(A_BOLD);
        mvprintw(height/2 - 2, (width - 30)/2, "Accuracy: %.2f%%", accuracy);
        attroff(A_BOLD);
        
        // Detail judgment (FITUR 3)
        attron(COLOR_PAIR(2));
        mvprintw(height/2, (width - 30)/2, "PERFECT: %d", p);
        attroff(COLOR_PAIR(2));
        mvprintw(height/2 + 1, (width - 30)/2, "GREAT:   %d", g);
        mvprintw(height/2 + 2, (width - 30)/2, "BAD:     %d", b);
        mvprintw(height/2 + 3, (width - 30)/2, "MISS:    %d", m);
        
        // Total note
        mvprintw(height/2 + 5, (width - 30)/2, "Total Notes: %d", totalNotes);
        
        // Highscore
        if (finalScore > highscore) {
            attron(A_BLINK | A_BOLD);
            mvprintw(height/2 + 7, (width - 30)/2, "*** NEW HIGHSCORE! ***");
            attroff(A_BLINK | A_BOLD);
        } else {
            mvprintw(height/2 + 7, (width - 30)/2, "Highscore: %d", highscore);
        }
        
        // FITUR 4: Petunjuk untuk kembali ke menu
        attron(A_BOLD);
        mvprintw(height - 2, (width - 40)/2, "Press ENTER to return to Main Menu");
        attroff(A_BOLD);
        
        refresh();
        
        // Tunggu input user
        int ch = getch();
        if (ch == '\n' || ch == KEY_ENTER || ch == 'q' || ch == 'Q') break;
        napms(30);
    }
}

// ==========================================
// MAIN FUNCTION
// ==========================================
int main() {
    // FITUR 1: Scan folder songs
    vector<SongInfo> songList = scanSongs("songs");
    
    // Inisialisasi ncurses
    initscr();
    start_color();
    use_default_colors();
    init_pair(1, COLOR_WHITE, -1);
    init_pair(2, COLOR_BLUE, -1);
    init_pair(3, COLOR_RED, -1);
    init_pair(4, COLOR_GREEN, -1);
    noecho();
    curs_set(0);
    nodelay(stdscr, TRUE);
    keypad(stdscr, TRUE);
    
    int selectedSongIdx = 0;
    bool running = true;
    
    while (running) {
        // Cek jika tidak ada lagu
        if (songList.empty()) {
            erase();
            mvprintw(LINES/2, (COLS-40)/2, "No .osu files found in 'songs' folder!");
            mvprintw(LINES/2 + 2, (COLS-40)/2, "Please add .osu files to the 'songs' folder.");
            refresh();
            napms(3000);
            break;
        }
        
        // FITUR 2: Tampilkan menu dan pilih lagu
        int menuResult = showMainMenu(songList, selectedSongIdx);
        if (menuResult == -1) break;
        
        // Parse lagu yang dipilih
        string audioFile;
        vector<note> notes = osuParser(songList[selectedSongIdx].osuPath, audioFile);
        
        // Cek apakah audio valid
        bool hasAudio = !audioFile.empty() && audioFile != "none";
        
        // Inisialisasi audio
        ma_engine engine;
        ma_sound music;
        if (hasAudio) {
            if(ma_engine_init(NULL, &engine) != MA_SUCCESS) { endwin(); return 1; }
            if(ma_sound_init_from_file(&engine, audioFile.c_str(), 0, NULL, NULL, &music) != MA_SUCCESS) {
                ma_engine_uninit(&engine); endwin(); return 1;
            }
        }
        
        // Countdown
        showCountdown();
        
        // Variabel game
        int height, width;
        getmaxyx(stdscr, height, width);
        int startX = (width - 16) / 2;
        int hitLineY = height - 4;
        
        float rowsPerMs = 0.025f;
        int score = 0, combo = 0, maxCombo = 0, offset = 10;
        string lastJudgment = "";
        int countPerfect = 0, countGreat = 0, countBad = 0, countMiss = 0;
        int hp = 100;
        bool failed = false;
        
        bool keyHeld[4] = {false, false, false, false};
        int laneFlash[4] = {0,0,0,0};
        
        auto startTime = std::chrono::steady_clock::now();
        bool songFinished = false, forceQuit = false;
        
        if (hasAudio) ma_sound_start(&music);
        
        // GAME LOOP
        while (!songFinished) {
            int currentMs;
            
            if (hasAudio) {
                float curSec = 0.0f;
                ma_sound_get_cursor_in_seconds(&music, &curSec);
                currentMs = static_cast<int>(curSec * 1000.0f) + offset;
                if (ma_sound_at_end(&music)) { songFinished = true; break; }
            } else {
                auto now = std::chrono::steady_clock::now();
                auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - startTime).count();
                currentMs = static_cast<int>(elapsed) + offset;
                
                if (!notes.empty()) {
                    int lastNoteTime = 0;
                    for (const auto& n : notes) {
                        if (n.endTime > lastNoteTime) lastNoteTime = n.endTime;
                        if (n.time > lastNoteTime) lastNoteTime = n.time;
                    }
                    if (currentMs > lastNoteTime + 2000) { songFinished = true; break; }
                }
            }
            
            for (int i = 0; i < 4; i++) keyHeld[i] = false;
            
            int ch;
            while ((ch = getch()) != ERR) {
                // Pause menu
                if (ch == 27) {
                    if (hasAudio) ma_sound_stop(&music);
                    bool quitToMenu = showPauseMenu();
                    if (quitToMenu) {
                        forceQuit = true;
                        songFinished = true;
                        break;
                    } else {
                        if (hasAudio) ma_sound_start(&music);
                    }
                }
                
                if (ch == 'q' || ch == 'Q') { forceQuit = true; songFinished = true; break; }
                if (ch == '-') offset -= 10;
                if (ch == '=' || ch == '+') offset += 10;
                
                int pressedLane = -1;
                if (ch == 'd' || ch == 'D') pressedLane = 0;
                else if (ch == 'f' || ch == 'F') pressedLane = 1;
                else if (ch == 'j' || ch == 'J') pressedLane = 2;
                else if (ch == 'k' || ch == 'K') pressedLane = 3;
                
                if (pressedLane != -1) {
                    keyHeld[pressedLane] = true;
                    laneFlash[pressedLane] = 5;
                    
                    for (int i = 0; i < (int)notes.size(); i++) {
                        note& n = notes[i];
                        if (!n.hit && n.lane == pressedLane) {
                            int diff = abs(n.time - currentMs);
                            if (diff <= 150) {
                                n.hit = true;
                                if (diff <= 50) {
                                    lastJudgment = "PERFECT!";
                                    score += 300;
                                    countPerfect++;
                                    hp = min(100, hp+2);
                                } else if (diff <= 100) {
                                    lastJudgment = "GREAT";
                                    score += 100;
                                    countGreat++;
                                    hp = min(100, hp+2);
                                } else {
                                    lastJudgment = "BAD";
                                    score += 50;
                                    countBad++;
                                }
                                combo++;
                                if (combo > maxCombo) maxCombo = combo;
                                break;
                            }
                        }
                    }
                }
            }
            
            if (songFinished || failed) break;
            
            // Cek miss
            for (auto& n : notes) {
                if (!n.hit && currentMs - n.time > 150) {
                    n.hit = true;
                    lastJudgment = "MISS";
                    countMiss++;
                    combo = 0;
                    hp -= 10;
                    if (hp <= 0) { hp = 0; failed = true; songFinished = true; }
                }
            }
            
            // DRAWING
            erase();
            
            // Health bar
            int hpBarWidth = 20;
            int hpFill = (hp * hpBarWidth) / 100;
            attron(COLOR_PAIR(hp > 30 ? 4 : 3) | A_BOLD);
            mvprintw(0, 2, "[");
            for (int i = 0; i < hpBarWidth; i++) {
                if (i < hpFill) addch('=');
                else addch('-');
            }
            addch(']');
            attroff(COLOR_PAIR(hp > 30 ? 4 : 3) | A_BOLD);
            
            // Score & Combo
            mvprintw(0, 30, "Score: %d | Combo: %d | Time: %d ms", score, combo, currentMs);
            
            // Progress bar
            int totalJudged = countPerfect + countGreat + countBad + countMiss;
            if (!notes.empty()) {
                int progress = (totalJudged * 100) / notes.size();
                mvprintw(0, 70, "Progress: [");
                for (int i = 0; i < 20; i++) {
                    if (i < (progress * 20 / 100)) addch('#');
                    else addch('.');
                }
                addch(']');
                mvprintw(0, 95, "%d%%", progress);
            }
            
            // Receptor
            for(int i=0; i<4; i++){
                int pair = (laneFlash[i]>0) ? 2 : 1;
                attron(COLOR_PAIR(pair) | A_BOLD);
                mvprintw(hitLineY, startX + (i*4), "[==]");
                attroff(COLOR_PAIR(pair) | A_BOLD);
                if(laneFlash[i]>0) laneFlash[i]--;
            }
            
            mvprintw(hitLineY + 1, startX, " D   F   J   K  ");
            mvprintw(hitLineY - 2, startX + 4, "%s", lastJudgment.c_str());
            
            // Draw notes
            for (const auto& n : notes) {
                if (n.hit) continue;
                
                int timeUntilHit = n.time - currentMs;
                int noteY = hitLineY - static_cast<int>(timeUntilHit * rowsPerMs);
                int noteX = startX + (n.lane * 4);
                
                if (noteY >= 1 && noteY <= hitLineY) {
                    mvprintw(noteY, noteX, "[##]");
                }
            }
            
            refresh();
            napms(16);
        }
        
        // Cleanup audio
        if (hasAudio) {
            ma_sound_uninit(&music);
            ma_engine_uninit(&engine);
        }
        
        // FITUR 3 & 4: Tampilkan result screen
        if (!forceQuit) {
            showResultScreen(songList[selectedSongIdx], score, maxCombo,
                             countPerfect, countGreat, countBad, countMiss, failed);
            
            // Refresh data highscore dari file
            vector<SongInfo> updatedSongs = scanSongs("songs");
            for (int i = 0; i < (int)songList.size(); i++) {
                songList[i].highscore = updatedSongs[i].highscore;
            }
        }
        erase();
    }
    
    endwin();
    return 0;
}
