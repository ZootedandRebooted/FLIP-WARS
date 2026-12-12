// SPDX-License-Identifier: GPL-3.0-only
#include "act.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void challenge(Game *g,int kind,int id,const char *name,int level,int rig,bool official){
    Career *p=&g->p;Duel *d=&g->match;
    if(g->audio&&g->audio->playing)toggle_sound(g->audio);
    *d=(Duel){.rng=(unsigned)g->tick+686u,.kind=kind,.id=id,.official=official,.clip=-1};
    d->side[0]=artist(p->name,p->machine,p->level,p->gear);
    d->side[1]=artist(name,rig,level,0);
    Producer *a=&d->side[0],*b=&d->side[1];
    for(int i=0;i<4;i++){a->moves[i]=p->kit[i];a->left[i]=tracks[p->kit[i]].limit;}
    if(kind>0){b->moves[0]=10+id%8;b->left[0]=tracks[b->moves[0]].limit;}
    if(!kind){b->max=b->hp=b->shown=20;}
    snprintf(d->message,144,"%s steps up. Pick a track.",name);
    page(g,FIGHT);
}
static void finish_round(Game *g,int result){
    Duel *d=&g->match;Career *p=&g->p;
    d->result=result;
    if(result==1){
        int prize=60+15*d->side[1].level;
        p->cash+=prize;p->rep+=d->official?12:4;p->xp+=110;
        if(p->level<100){p->level+=p->xp/100;if(p->level>100)p->level=100;p->xp%=100;}
        p->won++;p->chapter=2;reward(g);
        snprintf(d->message,144,"You beat %s! 110 XP and %d cash. Level %d.",d->side[1].name,prize,p->level);
        tour_reward(g);
    }else snprintf(d->message,144,result==2?"You left the set.":"Out of hype! Take a breath and try again.");
    p->hp=artist(p->name,p->machine,p->level,p->gear).max;
    page(g,RESULT);
}
static void cue(Game *g,int who,int slot){
    Duel *d=&g->match;
    if(!perform(d,who,slot)){snprintf(d->message,144,"No plays left.");d->mode=0;return;}
    if(d->clip>=0)phrase(g->audio,phrases[tracks[d->clip].clip],d->critical);
    d->timer=(int[]){71,32,3}[g->speed];d->mode=4;
}
static void turn(Game *g,int choice){
    Duel *d=&g->match;Producer *a=d->side,*b=a+1;
    if(a->charge>=0)choice=a->charge;
    if(choice<4&&a->left[choice]<=0&&a->charge<0){
        snprintf(d->message,144,"No plays left. Pick a different track.");return;
    }
    if(choice==4)g->p.juice--;
    int i=b->charge>=0?b->charge:(int)roll(d,3);
    if(d->kind&&d->turn%3==0)i=0;
    if(!b->left[i]&&b->charge<0){for(i=0;i<4&&b->left[i]<=0;i++){}if(i==4){finish_round(g,1);return;}}
    int lp=choice==4?9:tracks[a->moves[choice]].priority,rp=tracks[b->moves[i]].priority;
    int x=a->tempo/(a->slow?2:1),y=b->tempo/(b->slow?2:1);
    bool first=lp>rp||(lp==rp&&(x>y||(x==y&&roll(d,2))));
    d->turn++;d->second=first?1:0;d->pending=first?i:choice;cue(g,!first,first?choice:i);
}
void fight_input(Game *g,unsigned k){
    Duel *d=&g->match;Producer *a=d->side,*b=a+1;
    if(d->mode==4){
        for(int i=0;i<2;i++){
            Producer *p=d->side+i;int gap=p->hp-p->shown;
            p->shown+=gap>0?1+gap/5:gap<0?-1+gap/5:0;
        }
        if(--d->timer>0&&!(k&(PLAY|RUN)))return;
        a->shown=a->hp;b->shown=b->hp;
        if(!a->hp||!b->hp){finish_round(g,a->hp?1:-1);return;}
        if(d->second>=0){cue(g,d->second,d->pending);d->second=-1;return;}
        d->mode=0;d->pos=0;
        if(a->charge>=0)turn(g,a->charge);
        else if(!a->left[0]&&!a->left[1]&&!a->left[2]&&!a->left[3])finish_round(g,-1);
        return;
    }
    if(k&RUN){d->mode=d->pos=0;return;}
    if(d->mode<2){
        if(k&(UP|DOWN))d->pos^=2;
        if(k&(LEFT|RIGHT))d->pos^=1;
    }
    if(!(k&PLAY))return;
    switch(d->mode){
    case 0:
        if(d->pos==3){
            if(d->official)snprintf(d->message,144,"Official match. No retreat.");
            else finish_round(g,2);
        }else{d->mode=d->pos+1;d->pos=0;}
        break;
    case 1:turn(g,d->pos);break;
    case 2:
        if(g->p.juice>0&&a->hp<a->max)turn(g,4);
        else{d->mode=0;snprintf(d->message,144,"No juice needed or none left.");}
        break;
    case 3:d->mode=0;break;
    }
}
