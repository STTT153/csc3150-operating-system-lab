// main.cpp
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <termios.h>
#include <fcntl.h>

constexpr int NUM_ROW = 17;
constexpr int NUM_COL = 49;
    
constexpr char HORI_LINE = '-';
constexpr char VERT_LINE = '|';
constexpr char CORNER = '+';
constexpr char PLAYER = '0';
constexpr char EMPTY = ' ';
constexpr char WALL = '#';
constexpr char COIN = '$';

constexpr int COINS_INIT_ROWS[6] = {1, 3, 5, 11, 13, 15};
constexpr int WALLS_INIT_ROWS[6] = {2, 4, 6, 10, 12, 14};

constexpr int NUM_COINS = 6;
constexpr int NUM_WALLS = 6;

constexpr int WALL_LENGTH = 15;
using Map = char[NUM_ROW][NUM_COL];

class Coin {
public:
    int x;
    int y;
    int next_x;
    bool active;

    pthread_mutex_t coin_lock; 

    Coin(int init_x, int init_y)
        : x(init_x), y(init_y), next_x(init_x), active(true) {
        pthread_mutex_init(&coin_lock, NULL);
    }

    ~Coin() {
        pthread_mutex_destroy(&coin_lock);
    }

    // used in main thread
    bool init_coin(Map &map) {
        if (map[y][x] == EMPTY) {
            map[y][x] = COIN;
            pthread_mutex_lock(&coin_lock);
            active = true;
            next_x = x;
            pthread_mutex_unlock(&coin_lock);
            return true;
        } else {
            return false;
        }
    }

    // used in coin thread
    void propose_move(int dx) {
        pthread_mutex_lock(&coin_lock);
        if (!active) {
            pthread_mutex_unlock(&coin_lock);
            return;
        }
        int nx = x + dx;
        if (nx < 1) nx = NUM_COL - 2;
        else if (nx > NUM_COL - 2) nx = 1;
        next_x = nx;
        pthread_mutex_unlock(&coin_lock);
    }

    // Used in main thread apply changes
    void apply_move(Map &map) {
        pthread_mutex_lock(&coin_lock);
        if (!active) {
            pthread_mutex_unlock(&coin_lock);
            return;
        }
        int nx = next_x;
        pthread_mutex_unlock(&coin_lock);

        if (map[y][x] == COIN) {
            map[y][x] = EMPTY;
        }

        x = nx;

        if (map[y][x] != PLAYER) {
            map[y][x] = COIN;
        }
    }

    // used in main thread deactive the coin
    void deactivate(Map &map) {
        pthread_mutex_lock(&coin_lock);
        if (active) {
            if (map[y][x] == COIN) map[y][x] = EMPTY;
            active = false;
        }
        pthread_mutex_unlock(&coin_lock);
    }

    bool is_active() {
        pthread_mutex_lock(&coin_lock);
        bool a = active;
        pthread_mutex_unlock(&coin_lock);
        return a;
    }

    bool is_touch(int ax, int ay) {
        pthread_mutex_lock(&coin_lock);
        bool touch = (ax == x && ay == y);
        pthread_mutex_unlock(&coin_lock);
        return touch;
    }
};


class Wall {
public:
    int x;              // Most left point of the wall
    int y;
    int next_x;         // proposed x
    bool active;

    pthread_mutex_t wall_lock;

    Wall(int init_x, int init_y)
        : x(init_x), y(init_y), next_x(init_x), active(true) {
        pthread_mutex_init(&wall_lock, NULL);
    }

    ~Wall() {
        pthread_mutex_destroy(&wall_lock);
    }

    bool init_wall(Map &map) {
        for (int i = 0; i < WALL_LENGTH; ++i) {
            int pos = x + i;
            if (pos > NUM_COL - 2) pos = pos - (NUM_COL - 2) + 1; // 环绕
            map[y][pos] = '=';
        }

        pthread_mutex_lock(&wall_lock);
        next_x = x;
        pthread_mutex_unlock(&wall_lock);
        return true;
    }

    void propose_move(int dx) {
        pthread_mutex_lock(&wall_lock);
        int nx = x + dx;
        if (nx < 1) nx = NUM_COL - 2;
        else if (nx > NUM_COL - 2) nx = 1;
        next_x = nx;
        pthread_mutex_unlock(&wall_lock);
    }

    void apply_move(Map &map) {
        pthread_mutex_lock(&wall_lock);
        if (!active) { pthread_mutex_unlock(&wall_lock); return; }
        int nx = next_x;
        pthread_mutex_unlock(&wall_lock);

        int dx = nx - x;
        if (dx > (NUM_COL-2)/2) dx -= (NUM_COL-2);
        else if (dx < -(NUM_COL-2)/2) dx += (NUM_COL-2);
        if (dx == 0) return; 

        if (dx > 0) { 
            int left = x;
            if (left < 1) left = NUM_COL-2;
            if (map[y][left] == '=') map[y][left] = ' ';

            int right = x + WALL_LENGTH;
            if (right > NUM_COL-2) right = right - (NUM_COL-2);
            if (map[y][right] != PLAYER) map[y][right] = '=';

            x++;
            if (x > NUM_COL-2) x = 1;
        }
        else if (dx < 0) { 
            int left = (x - 2 + (NUM_COL-2)) % (NUM_COL-2) + 1;
            if (map[y][left] != PLAYER) map[y][left] = '=';

            int right = (x + WALL_LENGTH - 1 -1) % (NUM_COL-2) + 1;
            if (map[y][right] == '=') map[y][right] = ' ';

            x = (x - 2 + (NUM_COL-2)) % (NUM_COL-2) + 1;
        }
    }

    bool is_touch(int ax, int ay) {
        if (ay != y) return false;
        for (int i = 0; i < WALL_LENGTH; ++i) {
            int pos = (x + i);
            if (pos > NUM_COL - 2) pos = pos - (NUM_COL - 2) + 1;
            if (ax == pos) return true;
        }
        return false;
    }
};

/* global variables */
int player_x;
int player_y;
int game_running = 1;
int score = 0;

Map map;
Coin* coins[NUM_COINS] = {nullptr};
Wall* walls[NUM_WALLS] = {nullptr};  

pthread_mutex_t* lock;

/* function declarations */
int kbhit(void);
void map_print(void);
void init_map(void);
void handle_input(char c);
void move_player(int dx, int dy);
void* coins_routine(void* args);
void* walls_routine(void* args);     
void game_finish(int state);
void check_collisions();
void game_init();
void cleanup_resource();

/* kbhit unchanged */
int kbhit(void)
{
    struct termios oldt, newt;
    int ch;
    int oldf;
    tcgetattr(STDIN_FILENO, &oldt);
    newt = oldt;
    newt.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newt);
    oldf = fcntl(STDIN_FILENO, F_GETFL, 0);
    fcntl(STDIN_FILENO, F_SETFL, oldf | O_NONBLOCK);
    ch = getchar();
    tcsetattr(STDIN_FILENO, TCSANOW, &oldt);
    fcntl(STDIN_FILENO, F_SETFL, oldf);
    if (ch != EOF)
    {
        ungetc(ch, stdin);
        return 1;
    }
    return 0;
}

void map_print(void)
{
    pthread_mutex_lock(lock);
    printf("\033[H\033[J");
    for (int i = 0; i < NUM_ROW; ++i) {
        for (int j = 0; j < NUM_COL; ++j) {
            putchar(map[i][j]);
        }
        putchar('\n');
    }
    fflush(stdout);
    pthread_mutex_unlock(lock);
}

int main(int argc, char *argv[])
{
    srand(time(NULL));
    game_init();

    pthread_t coin_threads[NUM_COINS];
    for (int i = 0; i < NUM_COINS; i++){
        int coin_y = COINS_INIT_ROWS[i];
        int coin_x = rand() % (NUM_COL - 2) + 1;
        coins[i] = new Coin(coin_x, coin_y);
        pthread_mutex_lock(lock);
        bool ok = coins[i]->init_coin(map);
        pthread_mutex_unlock(lock);
        pthread_create(&coin_threads[i], NULL, coins_routine, (void*)(long)i);
    }

    pthread_t wall_threads[NUM_WALLS];
    for (int i = 0; i < NUM_WALLS; i++) {
        int wall_y = WALLS_INIT_ROWS[i];
        int wall_x = rand() % (NUM_COL - WALL_LENGTH - 2) + 1;
        walls[i] = new Wall(wall_x, wall_y);
        pthread_mutex_lock(lock);
        bool ok = walls[i]->init_wall(map);
        pthread_mutex_unlock(lock);
        pthread_create(&wall_threads[i], NULL, walls_routine, (void*)(long)i);
    }

    while (game_running) {
        if (kbhit()) handle_input(getchar());

        pthread_mutex_lock(lock);
        // Update map 
        for (int i = 0; i < NUM_COINS; ++i){
            if (coins[i] && coins[i]->is_active())
                coins[i]->apply_move(map);
        }
        for (int i = 0; i < NUM_WALLS; ++i){
              if (walls[i])
                  walls[i]->apply_move(map);
        }

        // Check collision
        for (int i = 0; i < NUM_COINS; ++i){
            if (coins[i] && coins[i]->is_active() && coins[i]->is_touch(player_x, player_y)){
                coins[i]->deactivate(map);
                score += 1;
            }
        }
        for (int i = 0; i < NUM_WALLS; ++i){
            if (walls[i] && walls[i]->is_touch(player_x, player_y)){
                pthread_mutex_unlock(lock);
                game_finish(0);
                goto GAME_OVER;
            }
        }
        if (score == NUM_COINS) {
            pthread_mutex_unlock(lock);
            game_finish(1);
            break;
        }
        
        // render the graph
        printf("\033[H\033[J");
        for (int r = 0; r < NUM_ROW; ++r) {
            for (int c = 0; c < NUM_COL; ++c) putchar(map[r][c]);
            putchar('\n');
        }
        fflush(stdout);
        pthread_mutex_unlock(lock);

        usleep(10000);
    }

GAME_OVER:
    for (int i = 0; i < NUM_COINS; ++i) pthread_join(coin_threads[i], NULL);
    for (int i = 0; i < NUM_WALLS; ++i) pthread_join(wall_threads[i], NULL);
    cleanup_resource();
    return 0;
}

void init_map(){
    memset(map, 0, sizeof(map));
    for (int i = 1; i <= NUM_ROW - 2; i++)
        for (int j = 1; j <= NUM_COL - 2; j++)
            map[i][j] = ' ';
    for (int j = 1; j <= NUM_COL - 2; j++) {
        map[0][j] = HORI_LINE;
        map[NUM_ROW - 1][j] = HORI_LINE;
    }
    for (int i = 1; i <= NUM_ROW - 2; i++) {
        map[i][0] = VERT_LINE;
        map[i][NUM_COL - 1] = VERT_LINE;
    }
    map[0][0] = CORNER;
    map[0][NUM_COL - 1] = CORNER;
    map[NUM_ROW - 1][0] = CORNER;
    map[NUM_ROW - 1][NUM_COL - 1] = CORNER;
    player_x = NUM_COL / 2;
    player_y = NUM_ROW / 2;
    map[player_y][player_x] = PLAYER;
}

void handle_input(char c) {
    switch(c) {
        case 'w': case 'W': move_player(0, -1); break;
        case 's': case 'S': move_player(0, 1);  break;
        case 'a': case 'A': move_player(-1, 0); break;
        case 'd': case 'D': move_player(1, 0);  break;
        case 'q': case 'Q': 
            game_finish(2); 
            exit(0);
            break;
    }
}

void move_player(int dx, int dy) {
    pthread_mutex_lock(lock);
    int new_x = player_x + dx;
    int new_y = player_y + dy;
    if (new_x >= 1 && new_x <= NUM_COL - 2 && new_y >= 1 && new_y <= NUM_ROW - 2) {
        if (map[player_y][player_x] == PLAYER) map[player_y][player_x] = ' ';
        player_x = new_x;
        player_y = new_y;
        map[player_y][player_x] = PLAYER;
    }
    pthread_mutex_unlock(lock);
}

/* --- Threads --- */
void* coins_routine(void* arg){
    int coin_idx = (long)arg;
    Coin* coin = coins[coin_idx];
    int dir = (rand() % 2) ? 1 : -1;
    while (game_running && coin->is_active()){
        coin->propose_move(dir);
        usleep(100000);
    }
    pthread_exit(NULL);
}

void* walls_routine(void* arg){
    int idx = (long)arg;
    Wall* wall = walls[idx];
    int dir = (idx % 2 == 0) ? 1 : -1; 
    while (game_running) {
        wall->propose_move(dir);
        usleep(120000);
    }
    pthread_exit(NULL);
}

/* --- Game Control --- */
void game_finish(int state){
    game_running = 0;
    map_print();
    switch (state){
        case 0: printf("You lose the game!! SCORE=%d\n", score); break;
        case 1: printf("You win the game!!\n"); break;
        case 2: printf("You exit the game!!\n"); break;
    }
    fflush(stdout);
}

void game_init(){
    lock = new pthread_mutex_t();
    pthread_mutex_init(lock, NULL);
    init_map();
}

void cleanup_resource(){
    for (int i=0; i < NUM_COINS; i++) delete coins[i];
    for (int i=0; i < NUM_WALLS; i++) delete walls[i];
    pthread_mutex_destroy(lock);
    delete lock;
}
