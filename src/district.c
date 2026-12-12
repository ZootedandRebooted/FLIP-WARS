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
    *d=(District){.rail=690};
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
        p->x=p->x0;p->y=p->y0;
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
        if(p->period){
            int n=t%p->period;
            int fraction=n*2>p->period?(p->period-n)*2:n*2;
            int x=p->x0+(p->x1-p->x0)*fraction/p->period;
            int y=p->y0+(p->y1-p->y0)*fraction/p->period;
            p->facing=(n*2>p->period)^(p->x1<p->x0);
            if(!d->room&&abs(x-a->x)<29&&abs(y-a->y)<16){
                p->pose=1;continue;
            }
            p->x+=clamp(x-p->x,-3,3);p->y+=clamp(y-p->y,-2,2);
            p->pose=(t/9)%4;
        }else p->pose=(t/20)%4;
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
    return d->room==STUDIO&&d->inside.y<=449&&abs(d->inside.x-512)<178;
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
    move_player(a,m,held);
    if(blocked(d,a->x,a->y,before.x,before.y)){
        before.dir=a->dir;before.walk=0;before.collisions++;*a=before;
    }
}
const char *talk(const District *d,const Actor *a){
    if(d->room)return NULL;
    static const char *lines[]={"CATCH THE TRAIN ON THE FOUR","I HEAR THAT BASS THROUGH THE WALL",
      "THE CORNER GETS LOUD AT DUSK","MEET ME AT THE CROSSWALK","THAT STUDIO STAYS OPEN LATE",
      "YOU GOT A BEAT FOR THE CYPHER","MY VERSE STARTS AFTER THE BREAK","RUN IT BACK ONE MORE TIME"};
    for(int i=0;i<d->count+(d->count<LOCALS);i++){
        const Local *p=&d->people[i];
        if(p->visible&&abs(p->x-a->x)<51&&abs(p->y-a->y)<45)return lines[i%8];
    }
    return NULL;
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
