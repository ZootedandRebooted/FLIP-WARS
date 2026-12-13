// SPDX-License-Identifier: GPL-3.0-only
#include "act.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
Venue venues[9];Finalist finalists[4];
bool load_tour(void){
    FILE *f=fopen("content/tour.tbl","r");if(!f)return false;
    for(int i=0;i<9;i++){
        Venue *v=venues+i;
        if(fscanf(f," %19[^|]|%19[^|]|%19[^|]|%19[^|]|%15[^|]|%15[^|]|%1d %2d %1d %2d %5d|%157[^\n]",
            v->area,v->name,v->boss,v->genre,v->medal,v->local,&v->district,&v->level,&v->rig,&v->track,
            &v->prize,v->story)!=12||v->district>3||v->rig>=rigcount||v->level<1||
            v->track>=track_count||v->track<0){fclose(f);return false;}
    }
    fclose(f);f=fopen("content/finals.tbl","r");if(!f)return false;
    for(int i=0;i<4;i++){
        Finalist *v=finalists+i;
        if(fscanf(f," %19[^|]|%2d %1d %2d",v->name,&v->portrait,&v->rig,&v->level)!=4||
           v->portrait<0||v->portrait>=12||v->rig>=rigcount||v->level<1){fclose(f);return false;}
    }
    fclose(f);return true;
}
#include "route.inc"
#include "side_roads.inc"
static bool rival_due(Career *p){
    int n=p->station;return n>0&&n<8&&n%2==0&&!(p->rivals&(1<<n));
}
static bool gate(Career *p){return p->station<8&&!(p->resident&(1<<p->station));}
static void match(Game *g){
    Career *p=&g->p;int n=p->station;
    Venue *v=venues+n;
    if(g->from==6){challenge(g,6,(n+4)%12,lines[45+n][0],v->level,(v->rig+2)%3,false);return;}
    if(g->from==5){challenge(g,5,9,"GHOST SIGNAL",28,2,true);return;}
    if(n==8){
        Finalist *e=finalists+(p->elite%4);
        challenge(g,4,e->portrait,e->name,e->level,e->rig,true);
    }else if(rival_due(p))challenge(g,3,p->opponent,p->rival,v->level-1,p->enemy,false);
    else if(gate(p))challenge(g,1,(n+5)%12,v->local,v->level-1,(v->rig+1)%3,false);
    else challenge(g,2,n,v->boss,p->champion?p->level:v->level,v->rig,true);
}
void tour_reward(Game *g){
    Duel *d=&g->match;Career *p=&g->p;Venue *v=venues+p->station;
    switch(d->kind){
    case 1:p->resident|=1<<p->station;break;
    case 2:
        if(p->station==p->medals&&p->station<8){
            g->new_medal=true;p->medals++;p->cash+=v->prize;unlock(g,v->track);
            snprintf(d->message,144,"%s badge! Bonus %d cash. Learned %s. East bridge open.",v->medal,v->prize,tracks[v->track].name);
        }
        break;
    case 3:p->rivals|=1<<p->station;break;
    case 4:
        if(p->elite==4)p->elite=0;
        p->elite++;
        if(p->elite==4){p->cash+=1000;snprintf(d->message,144,"Vale falls silent. You own the broadcast. Grand prize 1000 cash!");}
        else snprintf(d->message,144,"Final stage %d / 4 cleared. Get ready for %s.",p->elite,finalists[p->elite].name);
        break;
    case 6:
        if(p->station==6&&!(p->flags&CLEAN_CUT)){
            p->flags|=CLEAN_CUT;
            snprintf(d->message,144,"Soot pulled a voice out of the mix! Bring the clean cut to Jet at the Kiln.");
        }
        break;
    case 5:p->secret=1;unlock(g,18);snprintf(d->message,144,"The lost producer hands you Ghost Signal. The last cut is yours.");break;
    }
}
const char *tour_prompt(Game *g){
    District *d=g->d;Career *p=&g->p;Actor *a=&d->inside;
    if(d->room>=WEST_MARKET)return side_hint(g);
    if(d->room==PLAZA)return city_prompt(g);
    if(d->room==CLUB){
        if(a->y>=658)return "A  EXIT TO STREET";
        if(gate(p)&&a->y<=531)return rival_due(p)?"A  BATTLE YOUR RIVAL":"A  CHALLENGE";
        if(a->y<=FRONT_ROW+16)return "A  CHALLENGE STAGE";
        return rival_due(p)?"MEET YOUR RIVAL":gate(p)?"MEET THE RESIDENT":"APPROACH THE STAGE";
    }
    return NULL;
}
bool visit(Game *g,unsigned k){
    District *d=g->d;Career *p=&g->p;Actor *a=&d->inside;
    if(g->menu.active){
        if(!g->menu.detail&&g->menu.row==BADGES&&(k&PLAY)){
            g->menu.active=false;page(g,BADGE_CASE);g->row=p->medals?p->medals-1:0;return true;
        }
        if(!g->menu.detail&&g->menu.row==MAP&&(k&PLAY)){
            g->menu.active=false;page(g,TOUR);g->row=p->bike?p->medals+1:0;return true;
        }
        return false;
    }
    if(!(k&PLAY))return false;
    if(!d->room&&p->medals==8&&g->a->x>=476&&g->a->x<610&&g->a->y>=875){
        p->station=8;p->flags|=REACHED<<8;enter_club(g);return true;
    }
    if(d->room<PLAZA)return false;
    if(d->room>=WEST_MARKET)side_stop(g);
    else if(d->room==PLAZA)street_stop(g);
    else if(a->y>=658){
        if(p->station==8)return_block(g,true);
        else arrive(g,p->station,city_door(p->station),530);
    }
    else if(a->y<=(gate(p)?531:FRONT_ROW+16)){
        g->from=rival_due(p)?3:gate(p)?1:2;page(g,MEET);
    }
    return true;
}
void walk_plaza(Game *g,unsigned held){
    District *d=g->d;Actor *a=&d->inside;Career *p=&g->p;
    int dx=!!(held&RIGHT)-!!(held&LEFT),dy=dx?0:!!(held&DOWN)-!!(held&UP);
    int speed=p->riding?12:held&RUN?6:4;
    g->spin=p->riding&&!!(held&RUN);
    if(!dx&&!dy){a->walk=0;return;}
    a->dir=dx?(dx>0?RIGHT:LEFT):(dy>0?DOWN:UP);
    int x=a->x+dx*speed,y=a->y+dy*speed;
    if(d->room>=WEST_MARKET){side_step(g,x,y,speed);return;}
    if(d->room==CLUB){
        if(x<VENUE_LEFT||x>VENUE_RIGHT||y>705||y<(gate(p)?RESIDENT_ROW:FRONT_ROW)){
            a->walk=0;return;
        }
    }else{
        travel(g,x,y,speed);return;
    }
    a->x=x;a->y=y;a->walk=(a->walk+speed)%80;
}
bool tour_controls(Game *g,unsigned k){
    Career *p=&g->p;
    switch(g->page){
    case BADGE_WIN:
        if(k&PLAY)page(g,CHAPTER);
        return true;
    case BADGE_CASE:
        if(k&EXIT)page(g,EXPLORE);
        else if(g->sub){
            if(k&(PLAY|RUN))g->sub=0;
        }else if(k&RUN){g->menu.active=true;page(g,EXPLORE);}
        else if(k&PLAY)g->sub=1;
        else if(k&(UP|DOWN))g->row^=4;
        else g->row=step_index(g->row,8,k&(LEFT|RIGHT));
        return true;
    case TOUR:
        g->row=step_index(g->row,10,k);
        if(k&(RUN|EXIT)){page(g,EXPLORE);return true;}
        if(k&PLAY){
            int n=g->row-1;
            if(n<0){
                if(g->d->room>=PLAZA)return_block(g,false);
                else page(g,EXPLORE);
                return true;
            }
            if(!p->bike||p->machine<0){tell(g,"COMPLETE FIRST PRESS TO TRAVEL");return true;}
            if(n>p->medals){tell(g,"NEED %d BADGES",n);return true;}
            if(n==p->medals&&!(p->flags&(REACHED<<n))){
                tell(g,n?"CROSS THE EAST BRIDGE FIRST":"GO EAST UNDER THE TRAIN FIRST");return true;
            }
            arrive(g,n,city_door(n),ROUTE_Y);
        }
        return true;
    case MEET:
        if(k&RUN)page(g,EXPLORE);
        else if(k&PLAY)match(g);
        return true;
    case CHAPTER:
        if(k&PLAY){if(g->row==0)g->row++;else learn_next(g);}
        return true;
    case FINALE:
        if((k&PLAY)&&++g->row>=4)learn_next(g);
        return true;
    default:return false;
    }
}
