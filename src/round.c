// SPDX-License-Identifier: GPL-3.0-only
#include "act.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
Producer story_artist(const char *name,int rig,int level,int gear){
    Producer p=artist(name,rig,level,gear);
    p.max+=p.max/4;p.hp=p.shown=p.max;
    p.style+=p.style/6;p.creative+=p.creative/6;
    return p;
}
void challenge(Game *g,int kind,int id,const char *name,int level,int rig,bool official){
    Career *p=&g->p;Duel *d=&g->match;
    if(g->audio&&g->audio->playing)toggle_sound(g->audio);
    g->new_medal=false;
    *d=(Duel){.rng=(unsigned)g->tick+686u,.kind=kind,.id=id,.official=official,.clip=-1};
    d->side[0]=story_artist(p->name,p->machine,p->level,p->gear);
    d->side[1]=artist(name,rig,level,0);
    Producer *a=&d->side[0],*b=&d->side[1];
    for(int i=0;i<4;i++){a->moves[i]=p->kit[i];a->left[i]=tracks[p->kit[i]].limit;}
    if(kind==1||kind==3){
        b->max-=b->max/5;b->hp=b->shown=b->max;
        b->style-=b->style/6;b->creative-=b->creative/6;
    }
    if(kind>0){b->moves[0]=10+id%8;b->left[0]=tracks[b->moves[0]].limit;}
    if(!kind){b->max=b->hp=b->shown=20;}
    d->start_xp=p->xp;
    d->mode=g->speed==2?COMMAND:FACE_OFF;
    d->timer=d->duration=g->speed==0?104:39;
    snprintf(d->message,sizeof d->message,"%s challenges you with the %s!",name,rigs[rig].name);
    page(g,FIGHT);
}
static void finish_round(Game *g,int result){
    Duel *d=&g->match;Career *p=&g->p;
    d->result=result;d->mode=COMMAND;
    if(result==1){
        int prize=60+15*d->side[1].level;
        p->cash+=prize;p->rep+=d->official?12:4;
        if(p->level<100){p->xp+=110;p->level+=p->xp/100;p->xp%=100;}
        if(p->level>=100){p->level=100;p->xp=100;}
        p->won++;p->chapter=2;reward(g);
        snprintf(d->message,144,"You beat %s! 110 XP and %d cash. Level %d.",d->side[1].name,prize,p->level);
        tour_reward(g);
    }else snprintf(d->message,144,result==2?"You left the set.":"Out of Hype! Miss Vee takes you home to recover.");
    p->hp=result<0?0:story_artist(p->name,p->machine,p->level,p->gear).max;
    page(g,RESULT);
}
static void command(Duel *d){
    d->mode=COMMAND;d->pos=0;d->message[0]=0;
}
static void timed(Game *g,int mode,int standard,int fast){
    Duel *d=&g->match;
    d->mode=mode;
    d->timer=d->duration=g->speed==0?standard:g->speed==1?fast:1;
}
static void cue(Game *g,int who,int slot){
    Duel *d=&g->match;Producer *a=&d->side[who];
    for(int i=0;i<2;i++)d->before[i]=d->side[i].hp;
    if(slot>=5){
        // Equipment swaps reassign stats for this set only. Keep plays,
        // statuses and current Hype. The rival still gets a response.
        int id=slot-5;
        Producer fresh=story_artist(a->name,id,a->level,g->p.gear);
        a->rig=id;a->style=fresh.style;a->presence=fresh.presence;
        a->creative=fresh.creative;a->calm=fresh.calm;a->tempo=fresh.tempo;
        d->actor=who;d->clip=-1;d->miss=d->critical=false;d->damage=0;
        snprintf(d->announce,sizeof d->announce,"%s switches gear!",a->name);
        snprintf(d->message,sizeof d->message,"%s is ready. Your type is now %s.",rigs[id].name,rigs[id].type);
        timed(g,PERFORMING,36,18);return;
    }
    if(!perform(d,who,slot)){
        command(d);snprintf(d->message,sizeof d->message,"No plays left.");return;
    }
    if(!who&&d->spent)g->p.juice--;
    if(d->clip>=0){
        Track *t=&tracks[d->clip];
        snprintf(d->announce,sizeof d->announce,"%s plays %s!",a->name,t->name);
        phrase(g->audio,phrases[t->clip],d->critical);
        timed(g,PERFORMING,7200/phrases[t->clip][0],32);
    }else{
        snprintf(d->announce,sizeof d->announce,"%s%s",a->name,d->spent?" uses Juice!":" loses the beat!");
        timed(g,PERFORMING,30,12);
    }
}
static void turn(Game *g,int choice){
    Duel *d=&g->match;Producer *a=d->side,*b=a+1;
    if(a->charge>=0)choice=a->charge;
    if(choice<4&&a->left[choice]<=0&&a->charge<0){
        snprintf(d->message,sizeof d->message,"Out of plays. Choose another track.");return;
    }
    int i=b->charge>=0?b->charge:(int)roll(d,3);
    if(b->charge<0&&d->kind&&d->turn%3==0)i=0;
    if(!b->left[i]&&b->charge<0){for(i=0;i<4&&b->left[i]<=0;i++){}if(i==4){finish_round(g,1);return;}}
    int lp=choice>=4?9:tracks[a->moves[choice]].priority,rp=tracks[b->moves[i]].priority;
    int x=a->tempo/(a->slow?2:1),y=b->tempo/(b->slow?2:1);
    bool first=choice>=4||lp>rp||(lp==rp&&(x>y||(x==y&&roll(d,2))));
    d->turn++;d->second=first?1:0;d->pending=first?i:choice;
    cue(g,!first,first?choice:i);
}
static void next_action(Game *g){
    Duel *d=&g->match;Producer *a=d->side,*b=a+1;
    if(!a->hp||!b->hp){
        if(g->speed==2){finish_round(g,a->hp?1:-1);return;}
        snprintf(d->message,sizeof d->message,"%s ran out of Hype!",a->hp?b->name:a->name);
        timed(g,FADE_OUT,54,22);return;
    }
    if(d->second>=0){cue(g,d->second,d->pending);d->second=-1;return;}
    command(d);
    if(a->charge>=0)turn(g,a->charge);
    else if(!a->left[0]&&!a->left[1]&&!a->left[2]&&!a->left[3])finish_round(g,-1);
}
void fight_input(Game *g,unsigned k){
    Duel *d=&g->match;Producer *a=d->side,*b=a+1;
    bool next=!!(k&(PLAY|RUN));
    if(d->mode==FACE_OFF){
        if(next||--d->timer<=0)command(d);
        return;
    }
    if(d->mode==FADE_OUT){
        if(next||--d->timer<=0)finish_round(g,a->hp?1:-1);
        return;
    }
    if(d->mode==PERFORMING){
        int t=d->duration-(--d->timer),windup=d->duration/3;
        if(t>windup)for(int i=0;i<2;i++){
            Producer *p=d->side+i;
            p->shown=d->before[i]+(p->hp-d->before[i])*(t-windup)/(d->duration-windup);
        }
        if(!next&&d->timer>0)return;
        a->shown=a->hp;b->shown=b->hp;
        if(g->speed==2)next_action(g);
        else timed(g,REPORT,1,32);
        return;
    }
    if(d->mode==REPORT){
        if(next||(g->speed&&--d->timer<=0))next_action(g);
        return;
    }
    if(k&RUN){
        int mode=d->mode;
        command(d);
        if(mode>=TRACK_LIST&&mode<=BATTLE_GEAR)d->pos=mode-1;
        return;
    }
    if(d->mode==RETREAT_CHECK){
        if(k&(LEFT|RIGHT|UP|DOWN))d->pos^=1;
        if(k&PLAY){
            if(!d->pos)finish_round(g,2);
            else command(d);
        }
        return;
    }
    if(d->mode==BATTLE_GEAR&&(k&(LEFT|RIGHT|UP|DOWN))){
        for(int i=0;i<rigcount;i++){
            d->gear_choice=step_index(d->gear_choice,rigcount,k);
            if(g->p.machines&(1<<d->gear_choice))break;
        }
    }
    if(d->mode<2){
        if(k&(UP|DOWN))d->pos^=2;
        if(k&(LEFT|RIGHT))d->pos^=1;
        if(k&(UP|DOWN|LEFT|RIGHT))d->message[0]=0;
    }
    if(!(k&PLAY))return;
    switch(d->mode){
    case COMMAND:
        if(d->pos==3){
            if(d->official)snprintf(d->message,sizeof d->message,"Official set. You must finish the battle.");
            else{d->mode=RETREAT_CHECK;d->pos=1;}
        }else{
            d->mode=d->pos+1;d->pos=d->mode==TRACK_LIST?d->last_slot:0;
            d->gear_choice=a->rig;d->message[0]=0;
        }
        break;
    case TRACK_LIST:
        d->last_slot=d->pos;turn(g,d->pos);break;
    case BATTLE_BAG:
        if(g->p.juice>0&&a->hp<a->max)turn(g,4);
        else{command(d);snprintf(d->message,sizeof d->message,g->p.juice?"Your Hype is full.":"Your bag is out of Juice.");}
        break;
    case BATTLE_GEAR:
        if(a->rig!=d->gear_choice&&(g->p.machines&(1<<d->gear_choice)))turn(g,5+d->gear_choice);
        else command(d);
        break;
    }
}
