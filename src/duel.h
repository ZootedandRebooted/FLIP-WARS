// SPDX-License-Identifier: GPL-3.0-only
#ifndef DUEL_H
#define DUEL_H
#include <stdbool.h>
enum {MAX_TRACKS=32};
enum {COMMAND,TRACK_LIST,BATTLE_BAG,BATTLE_GEAR,PERFORMING,FACE_OFF,REPORT,FADE_OUT,RETREAT_CHECK};
typedef struct {char name[20];int type,power,accuracy,limit,crit,kind,effect,chance,level,visual,clip,priority,field;} Track;
typedef struct {
    char name[21];int rig,level,hp,max,style,presence,creative,calm,tempo;
    int boost,slow,stun,echo,charge,focus,moves[4],left[4],shown;
} Producer;
typedef struct {
    Producer side[2];unsigned rng;
    int kind,id,mode,pos,turn,second,pending,actor,clip,timer,damage,result;
    bool critical,miss,official;
    int venue,duration,last_slot,gear_choice,spent,before[2],start_xp;
    char message[192],announce[96];
} Duel;
extern Track tracks[MAX_TRACKS];
extern int track_count;
extern int matrix[8][8];
extern char types[8][13];
extern int phrases[32][10];
bool load_tracks(void);
Producer artist(const char *name,int rig,int level,int gear);
int damage_roll(Producer *from,Producer *to,Track *t,bool critical,int variance);
unsigned roll(Duel *d,int n);
int perform(Duel *d,int who,int slot);
#endif
