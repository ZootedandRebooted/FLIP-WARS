// SPDX-License-Identifier: GPL-3.0-only
#ifndef FW_WORLD_H
#define FW_WORLD_H
#include <stdbool.h>
#include <stdint.h>
enum { W=1216, H=912, TILE=16, COLS=105, ROWS=59, ART_W=1671, ART_H=941 };
enum { LEFT=1, RIGHT=2, UP=4, DOWN=8, RUN=16, PLAY=32, SAVE=64, LOAD=128, EXIT=256 };
typedef struct {
    char grid[ROWS][COLS+1];
    uint32_t id;
    int start_x, start_y;
} Map;
typedef struct {
    int x,y,dir,walk,cx,cy;
    unsigned collisions;
} Actor;
typedef struct {
    int sound, dash, save, load, exit, volume;
} Config;
bool read_map(Map *m,const char *path);
bool read_config(Config *c,const char *path);
bool clear_at(const Map *m,int x,int y);
void follow_actor(Actor *a);
void spawn(Actor *a,const Map *m);
void move_player(Actor *a,const Map *m,unsigned held);
bool save_game(const Map *m,const Actor *a,const char *dir);
bool load_game(const Map *m,Actor *a,const char *dir);
#endif
