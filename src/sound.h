// SPDX-License-Identifier: GPL-3.0-only
#ifndef FW_SOUND_H
#define FW_SOUND_H
#include <SDL.h>
#include "district.h"
#include <stdbool.h>
enum {NO_MUSIC,STORY_MUSIC,BATTLE_MUSIC};
typedef struct {
    int16_t *pcm;
    int frames,pos,gain;
    unsigned long long nonzero;
} Bed;
typedef struct {
    Bed bed[2];
    int score;
    SDL_AudioDeviceID device;
    int16_t *samples,*phrase;
    int16_t *title;
    int title_frames,title_pos,title_gain;
    bool title_mode;
    unsigned long long title_emitted;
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
void soundtrack(Sound *s,int mode);
void title_music(Sound *s,bool enabled);
void title_bars(Sound *s,int bars[11]);
int sound_meter(Sound *s);
void set_ambience(Sound *s,Ambience v);
void close_sound(Sound *s);
#endif
