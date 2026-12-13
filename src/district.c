// SPDX-License-Identifier: GPL-3.0-only
#include "district.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { CYCLE=900, DAY=14400 };
static int clamp(int x,int low,int high){return x<low?low:x>high?high:x;}
static int proximity(int x,int y,int range){return clamp(100-(abs(x)+abs(y))*100/range,0,100);}
#include "traffic.inc"
bool open_district(District *d,const char *file){
    *d=(District){.rail=690,.traffic_seed=0x42bd8u};
    FILE *f=fopen(file,"r");if(!f)return false;
    char line[180];
    while(fgets(line,sizeof line,f)){
        if(d->count>=LOCALS){fclose(f);return false;}
        Local *p=&d->people[d->count++];
        if(sscanf(line,"%4d %4d %4d %4d %4d %4d %3d %3d %4d",&p->look,&p->x0,&p->y0,
           &p->x1,&p->y1,&p->period,&p->start,&p->end,&p->offset)!=9||
           p->look<0||p->look>=16||p->period<0||p->period==1||p->start<0||p->end>24||
           p->start>=p->end||p->offset<0||p->x0<0||p->y0<0||p->x1<0||p->y1<0||
           p->x0>=ART_W||p->x1>=ART_W||p->y0>=ART_H||p->y1>=ART_H){fclose(f);return false;}
        p->x=p->x0;p->y=p->y0;p->route=p->offset;
        if(p->period){
            int t=p->route%p->period,f=2*t>p->period?(p->period-t)*2:t*2;
            p->x+=(p->x1-p->x0)*f/p->period;p->y+=(p->y1-p->y0)*f/p->period;
        }
    }
    fclose(f);
    first_clump(d);
    return d->count>0&&d->count<LOCALS;
}
static void advance_people(District *d,const Actor *a,int hour){
    for(int i=0;i<d->count;i++){
        Local *p=&d->people[i];p->visible=hour>=p->start&&hour<p->end;
        if(!p->visible)continue;
        unsigned t=d->tick+p->offset;
        if(p->pause){p->pause--;p->pose=1;continue;}
        if(!p->period){
            // The court and the stoop have stationary poses. Let them
            // glance toward a passerby and keep both feet planted.
            p->pose=(int)(t%180)>158?1:0;
            if(!d->room&&abs(a->x-p->x)<82&&abs(a->y-p->y)<60)p->facing=a->x<p->x;
            continue;
        }
        int n=(p->route+1)%p->period;
        int f=n*2>p->period?(p->period-n)*2:n*2;
        int x=p->x0+(p->x1-p->x0)*f/p->period;
        int y=p->y0+(p->y1-p->y0)*f/p->period;
        // Pause the actual route clock instead of sprinting to catch up.
        if(!d->room&&abs(x-a->x)<29&&abs(y-a->y)<16&&
           abs(x-a->x)+abs(y-a->y)<abs(p->x-a->x)+abs(p->y-a->y)){
            p->pose=1;continue;
        }
        p->route++;
        if(x!=p->x)p->facing=x<p->x;
        p->stride+=abs(x-p->x)+abs(y-p->y);
        p->x=x;p->y=y;
        p->pose=p->stride/11%4;
        if(!n||n==p->period/2)p->pause=28+(t+37*i)%93;
    }
}
int train_age(const District *d){return (int)((d->tick+186)%980);}
void district_step(District *d,const Actor *a){
    d->tick++;
    int phase=d->tick%CYCLE;
    d->signal=phase<442?ROAD:phase<584||phase>=848?AMBER:WALK;
    int clock=(d->tick+18*600)%DAY;
    d->night=clock>=18*600?clamp((clock-18*600)/15,0,100):clamp((4200-clock)/14,0,100);
    d->rain=clamp(100-abs((int)(d->tick%5700)-3440)/9,0,100);
    d->rail=1340-train_age(d)*4;
    advance_people(d,a,clock/600);
    traffic(d,a,phase);
    if(phase==584)d->walk_open=crosswalk_clear(d);
    if(d->signal==WALK&&!d->walk_open)d->signal=AMBER;
    if(d->count<LOCALS){
        Local *q=&d->people[d->count];
        bool pass=d->signal==WALK&&phase<845;
        int t=clamp(phase-584,0,260);
        if((d->tick/CYCLE)%2)t=260-t;
        q->look=(d->tick/CYCLE)%2?0:4;q->visible=pass;q->pose=d->tick/10%4;
        q->x=648-t*43/260;q->y=593+t*264/260;q->facing=t<130;
    }
}
void switch_room(District *d,int room){
    d->room=room;d->inside=(Actor){.x=512,.y=670,.dir=UP};
}
int doorway(const District *d,const Actor *a){
    if(d->room)return d->inside.y>=663&&abs(d->inside.x-512)<=149?-1:0;
    if(abs(a->x-449)<79&&a->y>=552&&a->y<=615)return DELI;
    if(a->x>=958&&a->y>=860)return STUDIO;
    return 0;
}
bool at_console(const District *d){
    return d->room==STUDIO&&d->inside.dir==UP&&d->inside.y<=449&&abs(d->inside.x-512)<178;
}
static bool blocked(const District *d,int x,int y,int ox,int oy){
    for(int i=0;i<CARS;i++){
        const Car *c=&d->fleet[i];
        if(c->on&&abs(c->y-y)<18&&abs(c->x-x)<car_width(c)/2+9&&
           abs(c->x-x)+abs(c->y-y)<=abs(c->x-ox)+abs(c->y-oy))return true;
    }
    for(int i=0;i<d->count+(d->count<LOCALS);i++){
        const Local *p=&d->people[i];
        if(p->visible&&abs(p->y-y)<12&&abs(p->x-x)<21&&
           abs(p->x-x)+abs(p->y-y)<=abs(p->x-ox)+abs(p->y-oy))return true;
    }
    return false;
}
void district_walk(District *d,Actor *a,const Map *m,unsigned held){
    if(d->room){
        Actor *b=&d->inside;
        int dx=!!(held&RIGHT)-!!(held&LEFT),dy=dx?0:!!(held&DOWN)-!!(held&UP);
        if(!dx&&!dy){b->walk=0;return;}
        b->dir=dx?(dx>0?RIGHT:LEFT):(dy>0?DOWN:UP);
        int speed=held&RUN?6:4;
        int x=b->x+speed*dx,y=b->y+speed*dy;
        int margin=clamp(161-(y-380),55,165);
        if(x>=margin&&x<=1024-margin&&y>=379&&y<=744&&
           !(d->room==STUDIO&&y<451&&(x<=250||x>=810))){
            b->x=x;b->y=y;b->walk=(b->walk+speed)%80;
        }
        return;
    }
    Actor before=*a;
    // Guide a horizontal walk along the curb around the basketball. Keep
    // every step and every saved position on the original walkable map.
    if(a->y>=875&&a->y<902&&(((held&LEFT)&&a->x>=490&&a->x<507)||
       ((held&RIGHT)&&a->x<=437&&a->x>420))&&!clear_at(m,a->x+((held&LEFT)?-6:6),a->y)){
        move_player(a,m,DOWN);a->dir=(held&LEFT)?LEFT:RIGHT;
    }else move_player(a,m,held);
    if(blocked(d,a->x,a->y,before.x,before.y)){
        before.dir=a->dir;before.walk=0;before.collisions++;*a=before;
    }
}
bool facing_person(const Actor *a,int x,int y,int reach){
    int dx=x-a->x,dy=y-a->y;
    int dot=a->dir==LEFT?-dx:a->dir==RIGHT?dx:a->dir==UP?-dy:dy;
    int cross=(a->dir==LEFT||a->dir==RIGHT)?abs(dy):abs(dx);
    return dot>0&&cross<=dot+8&&dx*dx+dy*dy<=reach*reach;
}
int talk_distance(const Actor *a,int x,int y){
    int dx=x-a->x,dy=y-a->y;
    if(abs(dx)>53||abs(dy)>48||!facing_person(a,x,y,72))return -1;
    return dx*dx+dy*dy;
}
int nearby_local(const District *d,const Actor *a){
    if(d->room)return -1;
    int nearest=-1,best=100000;
    // Only people on this sidewalk can talk. Don't stop a crossing walker.
    for(int i=0;i<d->count;i++){
        const Local *p=d->people+i;
        if(!p->visible)continue;
        int score=talk_distance(a,p->x,p->y);
        if(score>=0&&score<best){nearest=i;best=score;}
    }
    return nearest;
}
const char *talk(const District *d,const Actor *a){
    int i=nearby_local(d,a);
    if(i<0)return NULL;
    static const char *names[]={"MAL","KEKE","NASHA","DREW","ELI","MO","JO","SOL","KAI","LIZ","LEE","JAY","KIM","SAM","RENE","TY"};
    return i<16?names[i]:"NEIGHBOR";
}
Ambience levels(const District *d,const Actor *a){
    Ambience out={0};
    if(d->room){out.studio=d->room==STUDIO?95:7;return out;}
    out.studio=proximity(a->x-1110,a->y-902,344);
    out.crowd=proximity(a->x-485,a->y-590,346)/2;
    int rail=clamp(d->rail+1980,680,1310)-clamp(d->rail,680,1310);
    if(rail>0)
        out.train=proximity(a->x-980,a->y-404,900)*clamp(rail,0,240)/240;
    out.rain=d->rain;
    for(int i=0;i<CARS;i++){
        const Car *c=&d->fleet[i];if(!c->on)continue;
        int pan=clamp((c->x-a->x)/4,-85,85),strength=proximity(c->x-a->x,c->y-a->y,493);
        strength=strength*(24+c->velocity)/88;
        out.road_l=clamp(out.road_l+strength*(100-pan)/135,0,100);
        out.road_r=clamp(out.road_r+strength*(100+pan)/135,0,100);
    }
    return out;
}
