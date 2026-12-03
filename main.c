#include <ncurses.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>
#include <unistd.h>
#include <stdio.h>

#define PIT_WIDTH 20
#define PIT_HEIGHT 20
#define INITIAL_LENGTH 3
#define MAX_LENGTH 400

// movement intervals in microseconds for each difficulty
#define EASY_SPEED 250000
#define NORMAL_SPEED 200000
#define HARD_SPEED 100000
#define DEMON_SPEED 50000

// food spawning delay and lifetime in seconds
#define FOOD_SPAWN_DELAY 2
#define FOOD_LIFETIME 8

/*
- Primary Author: Ahmed Sohail
- Represents a position within the game board.
 */
typedef struct {
    int x;
    int y;
} Point;

/*
- Primary Author: Ahmed Sohail
- Represents the possible movement directions.
 */
typedef enum {
    UP,
    DOWN,
    LEFT,
    RIGHT
} Direction;

/*
- Primary Authors: Ashton Rader and Ahmed Sohail
- Initializes the ncurses terminal and defines color pairs.
 */
void init_screen(void) {
    initscr();
    start_color();
    use_default_colors();

    // Defines color pairs
    init_pair(1, COLOR_GREEN, -1);
    init_pair(2, COLOR_YELLOW, -1);
    init_pair(3, COLOR_BLUE, -1);
    init_pair(4, COLOR_WHITE, -1);
    init_pair(5, COLOR_MAGENTA, -1);
    init_pair(6, COLOR_RED, -1);

    cbreak();
    noecho();
    curs_set(0);
    keypad(stdscr, TRUE);
    // allows the game to continue without waiting for a key press
    nodelay(stdscr, TRUE);
}

/*
- Primary Authors: Ashton Rader and Ahmed Sohail
- Draws the game border, active food, length, and controls.
 */
void draw_board(Point food, bool food_active, int length, int win_length) {
    attron(COLOR_PAIR(3));

    // use two terminal characters per space so proportions of game are better
    for (int x = 0; x <= PIT_WIDTH + 1; x++) {
        mvaddstr(0, x * 2, "##");
        mvaddstr(PIT_HEIGHT + 1, x * 2, "##");
    }

    for (int y = 0; y <= PIT_HEIGHT + 1; y++) {
        mvaddstr(y, 0, "##");
        mvaddstr(y, (PIT_WIDTH + 1) * 2, "##");
    }

    attroff(COLOR_PAIR(3));

    if (food_active) {
        attron(COLOR_PAIR(2));
        mvaddstr(food.y, food.x * 2, "**");
        attroff(COLOR_PAIR(2));
    }

    mvprintw(PIT_HEIGHT + 3, 0, "Length: %d / %d (Win)", length, win_length);
    mvprintw(PIT_HEIGHT + 4, 0, "Controls: Arrow keys or WASD, Q to quit");
}

/*
- Primary Author: Ahmed Sohail
- Initializes the snake's starting position, length, and direction.
 */
void init_snake(Point snake[], int *length, Direction *dir) {
    *length = INITIAL_LENGTH;
    *dir = RIGHT;
    int start_x = PIT_WIDTH / 2;
    int start_y = PIT_HEIGHT / 2;

    for (int i = 0; i < *length; i++) {
        snake[i].x = start_x - i;
        snake[i].y = start_y;
    }
}

/*
- Primary Author: Ahmed Sohail
- Randomly generates food without overlapping the snake.
 */
void spawn_food(Point *food, const Point snake[], int length) {
    bool on_snake;
    do {
        on_snake = false;
        food->x = (rand() % PIT_WIDTH) + 1;
        food->y = (rand() % PIT_HEIGHT) + 1;
        for (int i = 0; i < length; i++) {
            if (snake[i].x == food->x && snake[i].y == food->y) {
                on_snake = true;
                break;
            }
        }
    } while (on_snake);
}

/*
- Primary Author: Ahmed Sohail
- Expires active food after FOOD_LIFETIME seconds and schedules the next spawn.
 */
void update_food_expiration(bool *food_active, time_t food_spawned_at,
                            time_t *next_spawn_time) {
    // Expire uncollected food once its lifetime elapses so stale food cannot be eaten
    if (*food_active && difftime(time(NULL), food_spawned_at) >= FOOD_LIFETIME) {
        *food_active = false;
        *next_spawn_time = time(NULL) + FOOD_SPAWN_DELAY;
    }
}

/*
- Primary Author: Ahmed Sohail
- Spawns food once the scheduled spawn timestamp is reached.
 */
void update_food_spawn(Point *food, const Point snake[], int length,
                       bool *food_active, time_t *food_spawned_at,
                       time_t *next_spawn_time) {
    if (!(*food_active) && time(NULL) >= *next_spawn_time) {
        spawn_food(food, snake, length);
        *food_active = true;
        *food_spawned_at = time(NULL);
    }
}

/*
- Primary Author: Ahmed Sohail
- Modified by: Ashton Rader
- Processes keyboard input independently of snake movement
  while preventing direction reversal.
*/
void handle_input(Direction dir, Direction *next_dir, bool *running) {
    int ch = getch();

    // validates requested directions versus the snake's current direction
    switch (ch) {
        case KEY_UP:
        case 'w':
            if (dir != DOWN) *next_dir = UP;
            break;
        case KEY_DOWN:
        case 's':
            if (dir != UP) *next_dir = DOWN;
            break;
        case KEY_LEFT:
        case 'a':
            if (dir != RIGHT) *next_dir = LEFT;
            break;
        case KEY_RIGHT:
        case 'd':
            if (dir != LEFT) *next_dir = RIGHT;
            break;
        case 'q':
            *running = false;
            break;
    }
}

/*
- Primary Author: Ahmed Sohail
- Updates the snake's position and grows the snake when active food is consumed.
 */
void update_snake(Point snake[], int *length, Direction dir, Point *food,
                  bool *food_active, time_t *next_spawn_time, bool *ate_food) {

    // save the previous tail position in case the snake grows              
    Point prev_tail = snake[*length - 1];
    *ate_food = false;

    // shifts each body segment to the position of the segment in front of it
    for (int i = *length - 1; i > 0; i--) {
        snake[i] = snake[i - 1];
    }

    if (dir == UP) snake[0].y--;
    if (dir == DOWN) snake[0].y++;
    if (dir == LEFT) snake[0].x--;
    if (dir == RIGHT) snake[0].x++;

    if (*food_active && snake[0].x == food->x && snake[0].y == food->y) {
        if (*length < MAX_LENGTH) {
            snake[*length] = prev_tail;
            (*length)++;
        }
        *ate_food = true;
        *food_active = false;
        *next_spawn_time = time(NULL) + FOOD_SPAWN_DELAY;
    }
}

/*
- Primary Author: Ahmed Sohail
- Checks for wall collisions, self-collisions, and the win condition.
 */
int check_game_state(const Point snake[], int length, int win_length) {
    if (snake[0].x <= 0 || snake[0].x > PIT_WIDTH ||
        snake[0].y <= 0 || snake[0].y > PIT_HEIGHT) {
        return -1; // Loss: hit wall
    }
    for (int i = 1; i < length; i++) {
        if (snake[0].x == snake[i].x && snake[0].y == snake[i].y) {
            return -1; // Loss: hit self
        }
    }
    if (length >= win_length) {
        return 1; // Win
    }
    return 0;
}

/*
- Primary Authors: Ashton Rader and Ahmed Sohail
- Draws the snake's head and body using separate colors.
 */
void draw_snake(const Point snake[], int length) {
    attron(COLOR_PAIR(4));
    mvaddstr(snake[0].y, snake[0].x * 2, "()");
    attroff(COLOR_PAIR(4));

    attron(COLOR_PAIR(1));
    for (int i = 1; i < length; i++) {
        mvaddstr(snake[i].y, snake[i].x * 2, "[]");
    }
    attroff(COLOR_PAIR(1));
}

/*
- Primary Author: Ashton Rader
- Displays the main menu and handles player selection.
 */
bool main_menu(void) {
    nodelay(stdscr, FALSE);
    clear();

    attron(COLOR_PAIR(1));
    mvprintw(2, 17, "SNAKE");
    mvprintw(4, 16, "[][][]()");
    attroff(COLOR_PAIR(1));

    mvprintw(7, 16, "1. Play");
    mvprintw(8, 16, "2. Quit");
    mvprintw(11, 9, "Press 1 or 2 to select.");
    refresh();

    while (true) {
        int choice = getch();

        if (choice == '1') {
            nodelay(stdscr, TRUE);
            clear();
            return true;
        }

        if (choice == '2') {
            return false;
        }
    }
}

/*
- Primary Author: Ashton Rader
- Allows the player to select difficulty / movement speed.
 */
int select_difficulty(void) {
    nodelay(stdscr, FALSE);
    clear();
    mvprintw(2, 13, "SELECT DIFFICULTY");

    attron(COLOR_PAIR(1));
    mvprintw(5, 16, "1. Easy");
    attroff(COLOR_PAIR(1));

    attron(COLOR_PAIR(2));
    mvprintw(6, 16, "2. Normal");
    attroff(COLOR_PAIR(2));

    attron(COLOR_PAIR(6));
    mvprintw(7, 16, "3. Hard");
    attroff(COLOR_PAIR(6));

    attron(COLOR_PAIR(5));
    mvprintw(8, 16, "4. DEMON");
    attroff(COLOR_PAIR(5));

    mvprintw(10, 9, "Press 1, 2, 3, or 4 to select.");
    refresh();

    while (true) {
        int choice = getch();

        if (choice == '1') {
            return EASY_SPEED;
        }
        if (choice == '2') {
            return NORMAL_SPEED;
        }
        if (choice == '3') {
            return HARD_SPEED;
        }
        if (choice == '4') {
            return DEMON_SPEED;
        }
    }
}

/*
- Primary Author: Ashton Rader
- Returns the current time in microseconds.
*/
long long get_time_us(void) {
    struct timespec ts;
    // use monotonic clock to avoid time affecting movement
    clock_gettime(CLOCK_MONOTONIC, &ts);

    return (long long)ts.tv_sec * 1000000 + ts.tv_nsec / 1000;
}

/*
- Primary Author: Ahmed Sohail
- Refactored and extended by: Ashton Rader
- Runs a single game and returns the player's end-game menu selection.
 */
int play_game(int speed) {
    Point snake[MAX_LENGTH];
    Point food = {0, 0};
    int length = 0;
    // win the game when snake length is half of the board's perimeter
    int win_length = (2 * (PIT_WIDTH + PIT_HEIGHT)) / 2;
    Direction dir = RIGHT;
    bool running = true;
    bool ate_food = false;
    bool food_active = false;
    time_t food_spawned_at = 0;
    time_t next_spawn_time = time(NULL) + FOOD_SPAWN_DELAY;
    int status = 0;

    nodelay(stdscr, TRUE);
    clear();

    init_snake(snake, &length, &dir);

    // stores requested direction separately from the current one
    Direction next_dir = dir;
    
    draw_board(food, food_active, length, win_length);
    draw_snake(snake, length);
    refresh();

    long long last_move_time = get_time_us();

    while (running) {
        // process keyboard input separately from movement
        handle_input(dir, &next_dir, &running);

        if (!running) {
            break;
        }

        long long current_time = get_time_us();

        // only move the snake once the selected movement interval passes
        if (current_time - last_move_time >= speed) {
            dir = next_dir;

            // Check expiration before spawning or eating so expired food disappears on time
            update_food_expiration(&food_active, food_spawned_at, &next_spawn_time);
            update_food_spawn(&food, snake, length, &food_active, &food_spawned_at, &next_spawn_time);
            update_snake(snake, &length, dir, &food, &food_active, &next_spawn_time, &ate_food);
            status = check_game_state(snake, length, win_length);

            erase();
            draw_board(food, food_active, length, win_length);
            draw_snake(snake, length);
            refresh();

            last_move_time = current_time;

            if (status != 0) {
                break;
            }
        }

        usleep(1000);
    }

    // waits for the player to press a key before continuing
    nodelay(stdscr, FALSE);
    clear();

    if (status == 1) {
        mvprintw(5, 5, "YOU WIN! Reached target length %d.", length);
    } else if (status == -1) {
        mvprintw(5, 5, "GAME OVER! Final length: %d.", length);
    } else {
        mvprintw(5, 5, "Game ended. Final length: %d.", length);
    }

    mvprintw(9, 13, "1. Play again.");
    mvprintw(10, 13, "2. Main menu");
    mvprintw(11, 13, "3. Quit");
    mvprintw(14, 5, "Press 1, 2, or 3 to select");
    refresh();

    while (true) {
        int choice = getch();

        if (choice == '1') {
            return 1;
        }
        if (choice == '2') {
            return 2;
        }
        if (choice == '3') {
            return 3;
        }
    }
}

/*
- Primary Authors: Ahmed Sohail and Ashton Rader
- Initializes the terminal and manages menus, difficulty, and replay.
 */
int main(void) {
    srand((unsigned int)time(NULL));
    init_screen();

    // makes sure the terminal is large enough to display the board and controls
    if (LINES < PIT_HEIGHT + 5 || COLS < (PIT_WIDTH + 2) * 2) {
        endwin();
        printf("Terminal is too small. Please enlarge your terminal.\n");
        return 1;
    }

    while (main_menu()) {
        int speed = select_difficulty();
        int choice;

        // replay the game with same difficulty until player selects another option
        do {
            choice = play_game(speed);
        } while (choice == 1);

        if (choice == 3) {
            break;
        }
    }

    endwin();
    return 0;
}