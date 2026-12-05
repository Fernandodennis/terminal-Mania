#include <cstddef>
#include "parser.hpp"
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <filesystem>
using namespace std;
namespace fs = std::filesystem;

vector<note> osuParser(const string& filepth, string& audio){
    vector<note> notes;
    ifstream file(filepth);
    string line;
    bool hit = false;

    while(getline(file, line)){
        if(!line.empty() && line.back() == '\r'){
            line.pop_back();
        }
        if(line.empty()){
            continue;
        }
        if(line.rfind("AudioFilename:", 0) == 0){
            audio = line.substr(14);
            if(!audio.empty() && audio[0] == ' '){
                audio.erase(0,1);
            }

            fs::path osudir = fs::path(filepth).parent_path();
            if(!osudir.empty()){
                audio = (osudir/audio).string();
            }

        }else if(line=="[HitObjects]"){
                hit = true;
            }else if(hit && line[0] == '['){
                break;
            }else if(hit){
                stringstream ss(line);
                string part;
                vector<string> fields;

                while(getline(ss, part, ',')){
                    fields.push_back(part);
                }

                if(fields.size() >= 5){
                    int x = stoi(fields[0]);
                    int timeMs = stoi(fields[2]);
                    int type = stoi(fields[3]);

                    note n;
                    n.lane = clamp(static_cast<int>(floor(x*4.0/512.0)), 0, 3);
                    n.time = timeMs;
                    n.hold = (type & 128) != 0;
                    n.endTime = 0;

                    if(n.hold && fields.size() >= 6){
                        size_t colonPos = fields[5].find(':');
                        if(colonPos != string::npos){
                            n.endTime = stoi(fields[5].substr(0, colonPos));
                        }
                    }
                    notes.push_back(n);
                }
            }
        }
    return notes;
}

//note for builtin funcs so wont forgor:
// fstream=filestream;ifstream=inputFileStream;sstream=stringStream;
// file interaction;open and read file one line at a time;take a line of string and chop at every comma

// .empty() and .erase()
// .empty() returns 1 if a string is empty, 0 otherwise.
// .erase(startIndex, n) deletes n characters starting at startIndex
// string test = "   Hello"; test.erase(0, 3); -> deletes the 3 empty spaces

// static_cast<int>(...) and why clamp requires it
// floor(2.9) returns a double not an int, clamp(value, min, max) requires all
// three arguments to be the exact same data type, so static_cast<int> simply converts
// double into an int so clamp() accepts it:
// double a = 2.9; int b = static_cast<int>(floor(a)); -> turns 2.0 into 2
// clamp(b, 0, 3) -> outputs 2.

// .find(), size_t and string::npos
// .find(:) searches a string for ':' and return its index, if doesnt exist
// then .find() returns a constant 'string::npos' -> 'no position'
// size_t is an unsigned integer data type which holds only 0 to positive whole num
// but never negative, designed to store size, counts, and array/string indices.
// string a = "1500:0:0"; string b = "1500"; size_t c = a.find(':'); size_t d = b.find(':');
// c outputs 4 while d outputs nothing.

// .substr(startIndex, length)
// cuts out and returns a smaller piece of string
// text.substr(5) -> grabs everything from index 5 to the end
// text.substr(0, 4) -> starts at index 0 and grabs 4 characters.
// string a = "1500:999"; a.substr(5); -> 999, a.substr(0,4) -> 1500.

// vector<string> fields, getline() and stringstream ss(line)
// creates a new stringstream object named ss and copies texts of line into it
// so getline can read it piece by piece. While vector<string> fields is a
// dynamic array that holds a string, each time getline(ss, part, ',') runs,
// fields.push_back(part) adds the next piece to the back of that array.
// string a = "red,blue,green"; stringstream ss(a); string part;
// vector<string> b; while(getline(ss, part, ',')){fields.push_back(part);}
// fields[0]->red, fields[1]->blue, fields[2]->green
// getline() have 2 version, ones that stop on \n and one on custom delimiter
// stringstream a("first\nsecond"); string line; getline(a, line)->'first'
// stringstream tags("fire|water|earth"); string word;
// while(getline(tags, word, '|')){cout<<word<<"\n";} -> outputs fire water and earth
