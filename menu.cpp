#include "parser.hpp"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
#include <ncurses.h>
namespace fs = std::filesystem;
using namespace std;

vector<songFiles> scan(const string &rootfolder){
    vector<songFiles> songs;
    songFiles s;

    if(!fs::exists(rootfolder)){
        fs::create_directory(rootfolder);
    }

    for(const auto& entry : fs::recursive_directory_iterator(rootfolder)){ //for every file/folder or whatever, fill it in entry
        if(entry.is_regular_file() && entry.path().extension() == ".osu"){
            s.path = entry.path().string();
            fs::path score = entry.path();
            score.replace_extension(".txt");

            if(fs::exists(score)){
                ifstream in(score);
                in >> s.highscore >> s.perfect >> s.great >> s.bad >> s.miss;
            }else{
                ofstream out(score);
                out << "0 0 0 0 0\n";
            }
            songs.push_back(s);
        }
    }
    return songs;
}

string pickSong(const vector<songFiles>& songs){
    if(songs.empty()) return "";

    keypad(stdscr, TRUE);
    nodelay(stdscr, FALSE);

    int select = 0;
    int scrollOffset = 0;

    while(true){
        erase();
        int height, width;
        getmaxyx(stdscr, height, width);
        mvprintw(1, 2, "select the beatmaps ya got: UP/DOWN navigate | ENTER play | Q quit");

        int listStart = 3;
        int maxVis = height - listStart - 3;
        if(maxVis < 1) maxVis = 1;

        if(select < scrollOffset){
            scrollOffset = select;
        }else if(select >= scrollOffset + maxVis){
            scrollOffset = select - maxVis + 1;
        }

        for(int i = 0; i < maxVis && (scrollOffset + i) < (int)songs.size(); i++){
            int idx = scrollOffset + i;
            string name = fs::path(songs[idx].path).stem().string();

            if((int)name.length() > width - 8){
                name = name.substr(0, width - 11) + "...";
            }

            if(idx == select){
                attron(A_REVERSE);
                mvprintw(listStart + i, 2, " > %s ", name.c_str());
                attroff(A_REVERSE);
            }else{
                mvprintw(listStart + i, 2, "    %s", name.c_str());
            }
        }
        const auto& cur = songs[select];
        mvprintw(height-1, 2, "Highscore: %d | Perfect: %d | Great: %d | Bad: %d | Miss: %d", cur.highscore, cur.perfect, cur.great, cur.bad, cur.miss);
        refresh();

        int ch = getch();
        if(ch==KEY_UP){
            select = (select-1+songs.size()) % songs.size();
        }else if(ch==KEY_DOWN){
            select = (select+1)%songs.size();
        }else if(ch=='\n' || ch=='\r' || ch==KEY_ENTER){
            return songs[select].path;
        }else if(ch == 'q' || ch=='Q'){
            return "";
        }
    }
}

void saveScore(songFiles& song, int score, int perfect, int great, int bad, int miss){
    if(score > song.highscore){
        song.highscore = score;
    }
    song.perfect = perfect;
    song.great = great;
    song.bad = bad;
    song.miss = miss;
    fs::path path = song.path;
    ofstream out(path.replace_extension(".txt"));
    out << song.highscore << " " << perfect << " " << great << " " << bad << " " << miss;
}
