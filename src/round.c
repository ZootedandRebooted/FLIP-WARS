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
    g->new_medal=false;g->unsaved=false;
    g->contact=kind>=SCOUT?56+set_number(kind,p->station):kind*8+(kind==4?p->elite%4:kind==5||kind==0?0:p->station);
    g->practice=kind==6&&*meeting_state(p,g->contact)==BEATEN;
    *d=(Duel){.rng=(unsigned)g->tick+686u,.kind=kind,.id=id,.official=official,.clip=-1};
    d->side[0]=story_artist(p->name,p->machine,p->level,p->gear);
    d->side[1]=artist(name,rig,level,0);
    Producer *a=&d->side[0],*b=&d->side[1];
    for(int i=0;i<4;i++){a->moves[i]=p->kit[i];a->left[i]=tracks[p->kit[i]].limit;}
    if(p->hp>0&&p->hp<a->max)a->hp=a->shown=p->hp;
    if(kind==1||kind==3){
        b->max-=b->max/5;b->hp=b->shown=b->max;
        b->style-=b->style/6;b->creative-=b->creative/6;
    }
    if(kind>0){b->moves[0]=10+id%8;b->left[0]=tracks[b->moves[0]].limit;}
    if(kind==7){b->moves[0]=g->flip;b->left[0]=tracks[g->flip].limit;}
    if(!kind){b->max=b->hp=b->shown=20;b->style/=2;b->creative/=2;}
    d->start_xp=p->xp;d->venue=g->d->room==CLUB||g->d->room==PASSAGE||g->d->room==PLAZA?p->station:
        kind==7?(int[]){2,1,3}[g->zone]:kind==0?0:8;
    if(kind>=SCOUT||kind==4){
        int center=(id+kind)%8;
        b->moves[1]=10+center;
        b->moves[2]=kind>=ENCORE?18:4+id%6;
        b->moves[3]=kind==LAST_DUEL?19:2;
        for(int i=1;i<4;i++)b->left[i]=tracks[b->moves[i]].limit;
    }
    d->mode=g->speed==2?COMMAND:FACE_OFF;
    d->timer=d->duration=g->speed==0?104:39;
    snprintf(d->message,sizeof d->message,"%s challenges you with the %s!",name,rigs[rig].name);
    page(g,FIGHT);
}
// Commit once at the boundary between the last move and the fade. The
// battle retains its own render state while the world is ready for Continue.
static void settle(Game *g,int result){
    Duel *d=&g->match;Career *p=&g->p;
    if(d->result)return;
    d->result=result;
    if(d->kind!=7&&!g->practice)*meeting_state(p,g->contact)=result==1?BEATEN:result<0?LOST:ACCEPTED;
    if(result==1&&!g->practice){
        int prize=60+15*d->side[1].level;
        p->cash+=prize;p->rep+=d->official?12:4;
        if(p->level<100){p->xp+=battle_xp(d);p->level+=p->xp/100;p->xp%=100;}
        if(p->level>=100){p->level=100;p->xp=100;}
        p->won++;p->chapter=2;reward(g);
        snprintf(d->message,144,"You beat %s! %d XP and %d cash. Level %d.",d->side[1].name,battle_xp(d),prize,p->level);
        tour_reward(g);
        if(d->kind==4&&p->elite==4)p->champion=1;
        p->hp=story_artist(p->name,p->machine,p->level,p->gear).max;
    }else if(result<0){
        int lost=g->practice||d->kind==0?0:p->cash/2;
        p->cash-=lost;
        snprintf(d->message,144,"You lost the battle. Lost $%d. Back to your %s.",lost,p->studio?"last studio":"apartment");
        int prior=g->page;studio_return(g);g->page=prior;
    }else{
        if(!g->practice)p->hp=d->side[0].hp;
        snprintf(d->message,144,"%s",g->practice?"Practice complete. No prize or entry fee.":"You left the set.");
    }
    if(d->kind==7){g->rest_steps=10;p->steps=0;}
    g->unsaved=!store_game(g);
}
static void finish_round(Game *g,int result){
    settle(g,result);g->match.mode=COMMAND;page(g,RESULT);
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
    if(slot==4){
        int id=d->pos;
        (*amount(&g->p,id))--;
        d->actor=0;d->clip=-1;d->spent=1;d->damage=0;d->miss=d->critical=false;
        snprintf(d->announce,sizeof d->announce,"Used %s!",goods[id].name);
        snprintf(d->message,sizeof d->message,"%s",goods[id].desc);
        if(id==JUICE||id==BOTTLE){
            int before=a->hp;a->hp+=id==JUICE?20:50;if(a->hp>a->max)a->hp=a->max;
            snprintf(d->message,sizeof d->message,"Restored %d stamina.",a->hp-before);
        }else if(id==SLATE)a->stun=a->slow=a->echo=0;
        else if(id==RESET_TAPE){if(a->stun)a->stun=0;else if(a->echo)a->echo=0;else a->slow=0;}
        else if(id==BATTERIES)a->left[d->gear_choice]=tracks[a->moves[d->gear_choice]].limit;
        else if(id==BLANK){
            bool success=roll(d,100)<(g->rare?24u:80u);
            if(success)unlock(g,g->flip);
            snprintf(d->message,sizeof d->message,success?"Recorded %s!":"%s slipped away. Tape used.",tracks[g->flip].name);
        }
        timed(g,PERFORMING,34,16);return;
    }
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
    if(d->clip>=0){
        Track *t=&tracks[d->clip];
        snprintf(d->announce,sizeof d->announce,"%s plays %s!",a->name,t->name);
        if(!who&&slot==0&&g->p.single){
            Beat *cut=g->p.songs+g->p.single-1;
            play_cut(g->audio,cut,NULL,0);
            snprintf(d->announce,sizeof d->announce,"%s plays home cut %d!",a->name,g->p.single);
            timed(g,PERFORMING,14400/cut->bpm,54);
        }else{
            phrase(g->audio,phrases[t->clip],d->critical);
            timed(g,PERFORMING,7200/phrases[t->clip][0],32);
        }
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
        settle(g,a->hp?1:-1);
        timed(g,FADE_OUT,54,22);return;
    }
    if(d->second>=0){cue(g,d->second,d->pending);d->second=-1;return;}
    command(d);
    if(a->charge>=0)turn(g,a->charge);
    else if(!a->left[0]&&!a->left[1]&&!a->left[2]&&!a->left[3]){
        a->left[0]=1;snprintf(d->message,sizeof d->message,"Freestyle! One play on track one.");
    }
}
void fight_input(Game *g,unsigned k){
    Duel *d=&g->match;Producer *a=d->side,*b=a+1;
    bool next=!!(k&(PLAY|RUN));
    if((!a->hp||!b->hp)&&d->mode==PERFORMING)next=false;
    if(d->mode==FACE_OFF){
        if(next||--d->timer<=0)command(d);
        return;
    }
    if(d->mode==FADE_OUT){
        if(--d->timer<=0)finish_round(g,a->hp?1:-1);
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
        if(!a->hp||!b->hp||next||(g->speed&&--d->timer<=0))next_action(g);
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
    if(d->mode==BATTLE_BAG){
        if(k&15)d->message[0]=0;
        d->pos=step_index(d->pos,GOODS,k&(UP|DOWN));
        d->gear_choice=step_index(d->gear_choice,4,k&(LEFT|RIGHT));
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
            d->gear_choice=d->mode==BATTLE_BAG?0:a->rig;d->message[0]=0;
        }
        break;
    case TRACK_LIST:
        d->last_slot=d->pos;turn(g,d->pos);break;
    case BATTLE_BAG:{
        int id=d->pos,slot=d->gear_choice;
        bool possible=(id<=BOTTLE&&a->hp<a->max)||
            ((id==RESET_TAPE||id==SLATE)&&(a->slow||a->stun||a->echo))||
            (id==BATTERIES&&a->left[slot]<tracks[a->moves[slot]].limit)||
            (id==BLANK&&d->kind==7&&!(g->p.known&(1u<<g->flip)));
        if(possible&&*amount(&g->p,id)>0)turn(g,4);
        else snprintf(d->message,sizeof d->message,"%s",!*amount(&g->p,id)?"None left.":id==BLANK?
            (d->kind!=7?"Record in a random cypher only.":"You already own that flip."):"No effect. You keep your turn.");
        break;
    }
    case BATTLE_GEAR:
        if(a->rig!=d->gear_choice&&(g->p.machines&(1<<d->gear_choice)))turn(g,5+d->gear_choice);
        else command(d);
        break;
    }
}
