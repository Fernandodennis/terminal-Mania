#include <ncurses.h>
#include <vector>
#include <string>
#include <cmath>
#include "parser.hpp"
#include <stb_vorbis.c>
#define MINIAUDIO_IMPLEMENTATION
#include <miniaudio.h>
using namespace std;



int play(songFiles& song){
    string audioFile;
    vector<note> notes = osuParser(song.path, audioFile);
    if(notes.empty() || audioFile.empty()){
        return -1;
    }

    ma_engine engine;
    if(ma_engine_init(NULL, &engine) != MA_SUCCESS){
        return 1;
    }

    ma_sound music;
    if(ma_sound_init_from_file(&engine, audioFile.c_str(), 0, NULL, NULL, &music) != MA_SUCCESS){
        ma_engine_uninit(&engine);
        return 1;
    }

    nodelay(stdscr, TRUE); //dont pause when getch() checks for keypress

    int height, width;
    getmaxyx(stdscr, height, width);
    int startX = (width - 16) / 2;
    int hitLineY = height - 4;

    float rowsPerMs = 0.025f;
    int score = 0;
    int perfect = 0;
    int great = 0;
    int bad = 0;
    int miss = 0;
    int combo = 0;
    int offset = 10;
    string lastJudgment = "";
    ma_sound_start(&music);
    int laneFlash[4] = {0,0,0,0};

    while (!ma_sound_at_end(&music)) {
        float curSec = 0.0f;
        ma_sound_get_cursor_in_seconds(&music, &curSec);
        int currentMs = static_cast<int>(curSec * 1000.0f) + offset;

        // 1. Check key presses (drain all queued keys in this frame)
        int ch;
        while ((ch = getch()) != ERR) {
            if (ch == 'q' || ch == 'Q') {
                ma_sound_uninit(&music);
                ma_engine_uninit(&engine);
                return 0;
            }

            if (ch == '-') offset -= 10;
            if (ch == '=' || ch == '+') offset += 10;

            int pressedLane = -1;
            if (ch == 'd' || ch == 'D') pressedLane = 0;
            else if (ch == 'f' || ch == 'F') pressedLane = 1;
            else if (ch == 'j' || ch == 'J') pressedLane = 2;
            else if (ch == 'k' || ch == 'K') pressedLane = 3;

            // Find the earliest unhit note in pressedLane within 150ms
            if (pressedLane != -1) {
                laneFlash[pressedLane] = 5;
                for (auto& n : notes) {
                    if (!n.hit && n.lane == pressedLane) {
                        int diff = abs(n.time - currentMs);
                        if (diff <= 150) {
                            n.hit = true;
                            if (diff <= 50) {
                                lastJudgment = "PERFECT!";
                                score += 300;
                                perfect++;
                            } else if (diff <= 100) {
                                lastJudgment = "GREAT";
                                score += 100;
                                great++;
                            } else {
                                lastJudgment = "BAD";
                                score += 50;
                                bad++;
                            }
                            combo++;
                            break; // Only hit one note per keypress
                        }
                    }
                }
            }
        }

        // 2. Check for notes that fell past the hit window (Misses)
        for (auto& n : notes) {
            if (!n.hit && currentMs - n.time > 150) {
                n.hit = true;
                lastJudgment = "MISS";
                miss++;
                combo = 0;
            }
        }

        // 3. Draw UI, Receptors, and Unhit Notes
        erase();
        mvprintw(0, 2, "Score: %d | Combo: %d | Time: %d ms | Q to quit", score, combo, currentMs);
        for(int i=0; i<4; i++){
            int pair = (laneFlash[i]>0) ? 2 : 1;
            attron(COLOR_PAIR(pair) | A_BOLD);
            mvprintw(hitLineY, startX + (i*4), "[==]");
            attroff(COLOR_PAIR(pair) | A_BOLD);
            if(laneFlash[i]>0) laneFlash[i]--;
        }
        mvprintw(hitLineY + 1, startX, " D   F   J   K  ");
        mvprintw(hitLineY - 2, startX + 4, "%s", lastJudgment.c_str());

        for (const auto& n : notes) {
            if (n.hit) continue; // Don't draw notes already hit or missed

            int timeUntilHit = n.time - currentMs;
            int noteY = hitLineY - static_cast<int>(timeUntilHit * rowsPerMs);

            if (noteY >= 1 && noteY <= hitLineY) {
                int noteX = startX + (n.lane * 4);
                mvprintw(noteY, noteX, "[##]");
            }
        }
        refresh();
        napms(16);
    }
    ma_sound_uninit(&music);
    ma_engine_uninit(&engine);
    saveScore(song, score, perfect, great, bad, miss);
    return score;
}

int main() {
    initscr(); //initialize screen
    start_color(); //start color
    use_default_colors(); //allows -1 as transparent
    init_pair(1, COLOR_WHITE, -1);
    init_pair(2, COLOR_BLUE, -1);
    noecho();
    curs_set(0);
    vector<songFiles> songs = scan("songs");
    while(true){
        string selected = pickSong(songs);
        if(selected.empty()){
            break;
        }
        for(auto& s : songs){
            if(s.path == selected){
                play(s);
                break;
            }
        }

    }
    endwin();
    return 0;
}

//note for update:
// make a working main menu and add more songs
// add a scoreboard
// add a result board after every song
//devlog:
// made em blinking, documentation soon
//function documentations:
// ma_engine engine and its error detector
// ma_engine is a C struct that holds audio device state
// and ma_engine_init(config, &engine) fills the empty struct
// with live speaker connections and returns a status code.

//ma_sound and ma_sound_init_from_file()
// ma_sound is the same C struct representing 1 playable audio track
// (decoder, volume, pitch, loop state, current playback cursor)
// ma_sound_init_from_file() loads audio file and attaches it to &engine
// so it could output actually play the sound. there are 6 arguments in order:
// ma_sound_init_from_file(&engine, audioFile.c_str(), 0, NULL, NULL, &music)
// &engine->pointer to initialized audio engine
// audioFile.c_str()->file path of the song converted from string to C const char*
// 0->(ma_uint32 flags)->bitmask flags for how to load audio (0 means default stream from disk, ma_sound_flag_decode means decode entire song to ram up front)
// NULL->(ma_sound_group*)optional sound group("music" or "sfx" volume channel), null puts it to main master output
// NULL->(ma_fence*)optional async fence object to wait for background loading to finish, null skips this
// &music->(ma_sound*) pointer to empty 'ma_sound music' struct which gets filled with loaded decoder and playback state

//
