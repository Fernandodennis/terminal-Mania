#pragma once
#include <vector>
#include <string>

struct note {
    int lane;
    int time;
    int endTime;
    bool hold;
    bool hit = false;
};

std::vector<note> osuParser(const std::string& filepth, std::string& audio);
