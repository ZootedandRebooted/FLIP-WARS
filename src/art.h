// SPDX-License-Identifier: GPL-3.0-only
#ifndef FW_ART_H
#define FW_ART_H
#include "menu.h"
#include <SDL.h>
typedef struct {
    int fps,level,exit_progress;
    bool music,pad;
    const char *notice;
    Menu menu;
} Hud;
bool open_art(SDL_Renderer *renderer);
int draw_scene(SDL_Renderer *r,const Actor *actor,const Hud *hud,const District *d);
void close_art(void);
#endif
