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
static void enter_line(Game *g,int n,bool east);
#include "route.inc"
#include "lines.inc"
#include "side_roads.inc"
static bool rival_due(Career *p){
    int n=p->station;return n>0&&n<8&&n%2==0&&!(p->rivals&(1<<n));
}
static bool gate(Career *p){return p->station<8&&!(p->resident&(1<<p->station));}
void meet(Game *g,int kind,bool approach){
    Career *p=&g->p;int n=p->station;
    if(p->champion&&kind==2)kind=ENCORE;
    if(p->champion&&kind==4){
        if(encore_count(p)<8){speak(g,p->rival,"The clubs want us back for a live record. Win all eight encore sets and meet me here.");return;}
        kind=LAST_DUEL;
    }
    if(kind>=SCOUT){line_meet(g,kind,approach);return;}
    int id=kind*8+(kind==4?p->elite%4:kind==5?0:n);
    int state=p->meetings[id];
    Venue *v=venues+n;
    const char *who=kind==1?v->local:kind==2?v->boss:kind==3?p->rival:
        kind==4?finalists[p->elite%4].name:kind==5?"GHOST SIGNAL":kind==6?lines[45+n][0]:p->rival;
    if(kind==4&&p->champion){speak(g,"THE STOOP","You won the broadcast. Everybody on the block has a credit now.");return;}
    if(state==BEATEN&&kind!=6){speak(g,who,"You already won this set. I still hear your last track on the train home.");return;}
    g->approach=approach;g->from=kind;g->contact=id;g->talker=who;
    g->speech=state==BEATEN?"You took our last set. Want a practice rematch? No cash or prizes.":
        state==LOST?"Back for another round? I saved your spot.":
        state==DECLINED?"You came back! Ready to play that beat now?":
        state==ACCEPTED?"We never finished our set. Want to pick it up?":
        state==INTRODUCED?"Still got time for that set?":
        kind==1?lines[13+n][1]:kind==2?"Win this set and I'll sign your sleeve. Let me hear your four best tracks.":
        kind==3?lines[20+n/2][1]:kind==4?lines[24+p->elite%4][1]:
        kind==5?"One take. No cuts. Win and I'll give you the missing track.":
        kind==6?lines[45+n][1]:"One more time. Show me what you learned.";
    if(!state)p->meetings[id]=INTRODUCED;
    g->spin=0;g->d->inside.walk=0;page(g,MEET);
    if(approach&&!store_game(g))tell(g,"COULD NOT SAVE INTRO");
}
static void match(Game *g){
    Career *p=&g->p;int n=p->station;
    Venue *v=venues+n;
    if(g->from>=SCOUT){line_match(g);return;}
    int lv=show_level(p,n);
    if(!g->from){challenge(g,0,0,p->rival,1,p->enemy,true);return;}
    if(g->from==6){challenge(g,6,(n+4)%12,lines[45+n][0],lv,(v->rig+2)%3,false);return;}
    if(g->from==5){challenge(g,5,9,"GHOST SIGNAL",28,2,true);return;}
    if(n==8){
        Finalist *e=finalists+(p->elite%4);
        challenge(g,4,e->portrait,e->name,e->level+lv-v->level,e->rig,true);
    }else if(rival_due(p))challenge(g,3,p->opponent,p->rival,lv-1,p->enemy,true);
    else if(gate(p))challenge(g,1,(n+5)%12,v->local,lv-1,(v->rig+1)%3,true);
    else challenge(g,2,n,v->boss,lv,v->rig,true);
}
void tour_reward(Game *g){
    Duel *d=&g->match;Career *p=&g->p;Venue *v=venues+p->station;
    if(d->kind>=SCOUT){line_reward(g);return;}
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
    if(d->room==PASSAGE)return line_hint(g);
    if(d->room>=WEST_MARKET)return side_hint(g);
    if(d->room==PLAZA)return city_prompt(g);
    if(d->room==CLUB){
        if(a->dir==DOWN&&a->y>=658)return "A  EXIT TO STREET";
        if(a->dir==UP&&gate(p)&&a->y<=531)return rival_due(p)?"A  BATTLE YOUR RIVAL":"A  CHALLENGE";
        if(a->dir==UP&&a->y<=FRONT_ROW+16)return "A  CHALLENGE STAGE";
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
            g->menu.active=false;page(g,TOUR);g->row=p->bike?(d->room==PLAZA?p->station+1:p->medals+1):0;if(d->room==PASSAGE){g->sub=1;g->row=p->station;}return true;
        }
        return false;
    }
    if(!(k&PLAY))return false;
    if((k&PLAY)&&!d->room&&g->a->dir==LEFT&&p->medals==8&&(p->flags&(REACHED<<8))&&g->a->x>=476&&g->a->x<610&&g->a->y>=875){
        p->station=8;p->flags|=REACHED<<8;enter_club(g);return true;
    }
    if(d->room<PLAZA)return false;
    if(d->room==PASSAGE)line_stop(g);
    else if(d->room>=WEST_MARKET)side_stop(g,k);
    else if(d->room==PLAZA)street_stop(g,k);
    else if(a->dir==DOWN&&a->y>=658){
        if(p->station==8)return_block(g,true);
        else arrive(g,p->station,city_door(p->station),530);
    }
    else if((k&PLAY)&&a->dir==UP&&a->y<=(gate(p)?531:FRONT_ROW+16)){
        meet(g,p->station==8?4:rival_due(p)?3:gate(p)?1:2,false);
    }
    return true;
}
void walk_plaza(Game *g,unsigned held){
    District *d=g->d;Actor *a=&d->inside;Career *p=&g->p;
    int dx=!!(held&RIGHT)-!!(held&LEFT),dy=dx?0:!!(held&DOWN)-!!(held&UP);
    int speed=p->riding?12:held&RUN?6:4;
    g->spin=p->riding&&(dx||dy)&&!!(held&RUN);
    if(!dx&&!dy){a->walk=0;return;}
    a->dir=dx?(dx>0?RIGHT:LEFT):(dy>0?DOWN:UP);
    int x=a->x+dx*speed,y=a->y+dy*speed;
    if(d->room==PASSAGE){line_step(g,x,y,speed);return;}
    if(d->room>=WEST_MARKET){side_step(g,x,y,speed);return;}
    if(d->room==CLUB){
        if(x<VENUE_LEFT||x>VENUE_RIGHT||y>705||y<(gate(p)?RESIDENT_ROW:FRONT_ROW)){
            a->walk=0;return;
        }
    }else{
        travel(g,x,y,speed);return;
    }
    a->x=x;a->y=y;a->walk=(a->walk+speed)%80;
    if(rival_due(p)&&a->y<=530&&!p->meetings[24+p->station])meet(g,3,true);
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
    case SPLICE:splice_input(g,k);return true;
    case TOWN_PLAN:
        if(k&(PLAY|RUN|LOAD)){page(g,TOUR);g->row=g->selected+1;}
        else if(k&EXIT)page(g,EXPLORE);
        return true;
    case TOUR:
        if(k&LOAD){
            int town=g->sub?g->row:g->row-1;
            if(town<0||town>=8||!(p->flags&(REACHED<<town)))tell(g,"VISIT A CITY TO SEE ITS STREET PLAN");
            else{g->selected=town;page(g,TOWN_PLAN);}
            return true;
        }
        if(k&(LEFT|RIGHT)){
            g->sub^=1;
            g->row=g->sub?(g->d->room==PASSAGE?p->station:p->medals?p->medals-1:0):p->medals+1;
            return true;
        }
        if(g->sub){
            g->row=step_index(g->row,8,k);
            if(k&(RUN|EXIT))page(g,EXPLORE);
            else if(k&PLAY){
                if(!p->bike||p->medals<=g->row)tell(g,"WIN AT %s FIRST",venues[g->row].name);
                else enter_line(g,g->row,false);
            }
            return true;
        }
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
        if(g->approach&&g->clock<24)return true;
        if(k&(LEFT|RIGHT|UP|DOWN))g->row^=1;
        if((k&RUN)||((k&PLAY)&&g->row)){
            if(*meeting_state(p,g->contact)!=BEATEN)*meeting_state(p,g->contact)=DECLINED;
            speak(g,g->talker,"All good. Come find me when you're ready.");
            if(!store_game(g))tell(g,"COULD NOT SAVE REPLY");
        }else if(k&PLAY){
            if(*meeting_state(p,g->contact)!=BEATEN)*meeting_state(p,g->contact)=ACCEPTED;
            if(!store_game(g))tell(g,"COULD NOT SAVE REPLY");
            else match(g);
        }
        return true;
    case CHAPTER:
        if(k&PLAY){if(g->row==0)g->row++;else learn_next(g);}
        return true;
    case FINALE:
        if((k&PLAY)&&++g->row>=5)learn_next(g);
        return true;
    default:return false;
    }
}
