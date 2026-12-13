// SPDX-License-Identifier: GPL-3.0-only
#include "act.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
Track tracks[MAX_TRACKS];
int track_count,matrix[8][8],phrases[32][10];
char types[8][13];
bool load_tracks(void){
    FILE *f=fopen("content/phrases.tbl","r");if(!f)return false;
    int clips=0;
    for(;clips<32;clips++){
        int j=0;
        for(;j<10;j++)if(fscanf(f,"%3d",&phrases[clips][j])!=1)break;
        if(j!=10||phrases[clips][0]<65||phrases[clips][0]>150)break;
    }
    fclose(f);f=fopen("content/types.tbl","r");if(!f)return false;
    int n=0;char buf[256];
    while(n<8&&fgets(buf,sizeof buf,f)){
        char *sep=strchr(buf,'|');if(!sep||sep-buf>12)break;*sep++=0;
        strcpy(types[n],buf);
        for(int i=0;i<8;i++){
            char *end;long v=strtol(sep,&end,10);if(end==sep||v<0||v>40)break;
            matrix[n][i]=(int)v;sep=end;
        }
        n++;
    }
    fclose(f);
    for(int i=0;i<rigcount;i++)if(rigs[i].stat[5]<0||rigs[i].stat[5]>=n)return false;
    f=fopen("content/tracks.tbl","r");if(!f)return false;
    track_count=0;
    while(track_count<MAX_TRACKS&&fgets(buf,sizeof buf,f)){
        Track *t=tracks+track_count;
        if(sscanf(buf,"%19[^|]|%1d %3d %3d %2d %3d %1d %1d %3d %3d %1d %2d %2d %1d",
            t->name,&t->type,&t->power,&t->accuracy,&t->limit,&t->crit,&t->kind,&t->effect,&t->chance,
            &t->level,&t->visual,&t->clip,&t->priority,&t->field)!=14||t->type>=n||t->clip<0||t->clip>=clips||
            t->limit<=0||t->kind>2||t->effect>7||t->chance>100||t->accuracy<1||t->accuracy>100||t->power<0){fclose(f);return false;}
        track_count++;
    }
    fclose(f);return track_count>=26;
}
Producer artist(const char *name,int rig,int level,int gear){
    int *v=rigs[rig].stat;
    int base=10+level*2+gear*3;
    Producer p={.rig=rig,.level=level,.max=23+level*5+gear*4,.style=base+v[0],.presence=base+v[1],
       .creative=base+v[2],.calm=base+v[3],.tempo=base+v[4],.charge=-1};
    snprintf(p.name,sizeof p.name,"%s",name);p.shown=p.hp=p.max;
    for(int i=0;i<4;i++){p.moves[i]=i;p.left[i]=tracks[i].limit;}
    return p;
}
unsigned roll(Duel *d,int n){d->rng=1664525u*d->rng+1013904223u;return (d->rng>>8)%(unsigned)n;}
int damage_roll(Producer *a,Producer *b,Track *t,bool critical,int variance){
    int mult=matrix[t->type][rigs[b->rig].stat[5]];
    if(!mult||!t->power)return 0;
    double atk=(t->kind?a->creative:a->style)*(a->boost?1.5:1.);
    double def=t->kind?b->calm:b->presence;
    double base=(2*a->level/5.+2)*t->power*atk/def/50.+2;
    double same=rigs[a->rig].stat[5]==t->type?1.5:1.;
    int hit=(int)(base*(mult/10.)*(critical?1.5:1.)*same*variance/100.);
    return hit>0?hit:1;
}
int perform(Duel *d,int who,int slot){
    Producer *a=d->side+who,*b=d->side+1-who;
    d->actor=who;d->critical=d->miss=false;d->clip=-1;d->damage=d->spent=0;
    if(a->echo>0){a->echo--;a->hp-=a->max/10;if(a->hp<=0){a->hp=0;snprintf(d->message,sizeof d->message,"Echo knocked out %s!",a->name);return 1;}}
    if(a->stun){a->stun--;snprintf(d->message,sizeof d->message,"%s lost the beat this turn.",a->name);return 1;}
    if(slot==4){
        d->spent=1;
        a->hp+=a->max/2;if(a->hp>a->max)a->hp=a->max;
        snprintf(d->message,sizeof d->message,"%s used a juice. Hype restored!",a->name);return 1;
    }
    bool charged=a->charge>=0;
    if(charged){slot=a->charge;a->charge=-1;}
    int id=a->moves[slot];Track *t=tracks+id;
    if(!charged&&a->left[slot]<=0)return 0;
    if(!charged)a->left[slot]--;
    d->clip=id;
    if(!charged&&t->effect==6){a->charge=slot;snprintf(d->message,sizeof d->message,"%s is building %s for next turn.",a->name,t->name);return 1;}
    if(a->slow)a->slow--;
    if(roll(d,100)>=(unsigned)t->accuracy){d->miss=true;snprintf(d->message,sizeof d->message,"%s / %s missed!",a->name,t->name);return 1;}
    d->critical=t->power&&roll(d,100)<(unsigned)t->crit;
    d->damage=damage_roll(a,b,t,d->critical,85+(int)roll(d,16));
    if(a->boost)a->boost--;
    b->hp-=d->damage;if(b->hp<0)b->hp=0;
    int factor=matrix[t->type][rigs[b->rig].stat[5]];
    const char *extra="";
    if((!t->power||factor)&&roll(d,100)<(unsigned)t->chance){
        switch(t->effect){
        case 1:a->hp+=a->max/3;if(a->hp>a->max)a->hp=a->max;extra=" Hype restored!";break;
        case 2:a->boost=3;extra=" Power up for 3 plays.";break;
        case 3:b->slow=3;extra=" Tempo fell.";break;
        case 4:b->echo=3;extra=" Echo for 3 turns.";break;
        case 5:b->stun=1;extra=" Lost a turn!";break;
        case 7:a->hp+=d->damage/3;if(a->hp>a->max)a->hp=a->max;extra=" Hype stolen.";break;
        }
    }
    const char *eff=!t->power?"":!factor?" Immune.":factor>10?" Super effective!":factor<10?" Not very effective.":"";
    if(d->damage){
        snprintf(d->message,sizeof d->message,"%s lost %d Hype.%s%s%s",b->name,d->damage,d->critical?" Critical hit!":"",eff,extra);
    }else snprintf(d->message,sizeof d->message,"%s%s",a->name,extra[0]?extra:!factor?" found no opening. Immune!":" could not land the effect.");
    return 1;
}
