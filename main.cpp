#include <ncurses.h>



int main(){
    initscr();
    int height, width;
    getmaxyx(stdscr, height, width);
    int startX = (width-16)/2;
    int hitLineY = height-4;
    mvprintw(hitLineY, startX, "[==][==][==][==]");
    refresh();

    getch();
    endwin();
    return 0;
}
