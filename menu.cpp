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
