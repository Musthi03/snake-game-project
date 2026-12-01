#include <ncurses.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>
#include <unistd.h>

#define PIT_WIDTH 20
#define PIT_HEIGHT 20
#define INITIAL_LENGTH 3
#define MAX_LENGTH 400
#define SPEED_US 150000

typedef struct {
    int x;
    int y;
} Point:

typedef enum{
    UP,
    DOWN,
    LEFT,
    RIGHT
} Direction;

/*
* partner name:[Ahmed]
* Funtinality: Initiliazes ncurses for non-blocking keyboard input and hidden cursor
*/
void init_screen(void){
    initscr();
    cbreak();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);
}
/*
*Partner name: [Ahmed]
Functinality: Drwas the visible border around the snake pit and displays the food and score
*/
void draw_board(Point food, int length, int win_length){
    for (int x = 0; x <= PIT_WIDTH + 1; x++){
        mvaddch(0, x, '#');
        mvaddch(PIT_HEIGHT + 1, x, '#');
    }
    for(int y = 0; y <= PIT_HEIGHT + 1; y++){
        mvaddch(y, 0, '#');
        mvaddch(PIT_HEIGHT + 1,'#');
    }
    mvaddch(food.y, food.x, '*');
    mvprintw(PIT_HEIGHT + 3, 0,"length: %d / %d(win)",length,win_length);
    mvprintw(PIT_HEIGHT + 4, 0, "Controls: Arrow keys or WASD, Q to quit");

}
