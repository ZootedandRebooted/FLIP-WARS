// SPDX-License-Identifier: GPL-3.0-only
#ifndef FW_SOUND_H
#define FW_SOUND_H
#include <SDL.h>
#include "district.h"
#include <stdbool.h>
typedef struct {
    SDL_AudioDeviceID device;
    int16_t *samples,*phrase;
    int pos,length;
    Ambience targets;
    int volume,phase,studio_filter,noise,rumble;
    unsigned seed;
    int gain[6];
    int frames, index, playing, meter;
    unsigned long long emitted, nonzero;
} Sound;
bool open_sound(Sound *s, int volume, const char *score);
void phrase(Sound *s,const int *notes,int accent);
int toggle_sound(Sound *s);
int sound_meter(Sound *s);
void set_ambience(Sound *s,Ambience v);
void close_sound(Sound *s);
#endif
