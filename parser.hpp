#pragma once
#include <vector>
#include <string>
using namespace std;

struct note {
    int lane;
    int time;
    int endTime;
    bool hold;
    bool hit = false;
};

struct songFiles{
    string path;
    int highscore = 0;
    int perfect = 0;
    int great = 0;
    int bad = 0;
    int miss = 0;
};

vector<note> osuParser(const string& filepth, string& audio);
vector<songFiles> scan(const string& rootfolder);
void saveScore(songFiles& song, int score, int perfect, int great, int bad, int miss);
string pickSong(const vector<songFiles>& songs);
