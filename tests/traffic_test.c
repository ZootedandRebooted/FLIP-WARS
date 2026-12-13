// SPDX-License-Identifier: GPL-3.0-only
#include "district.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static unsigned long checks;
static int turns,stops,resumed,slow_starts;
static void step(District *d,Actor *a){
    District previous=*d;
    district_step(d,a);
    for(int i=0;i<CARS;i++){
        const Car *v=d->fleet+i,*p=previous.fleet+i;
        if(!v->on){
            if(p->on)assert(p->x<0||p->x>1450||((p->kind==REAR||p->kind==BACK)&&p->y<=360));
            continue;
        }
        if(p->on){
            assert(v->kind==p->kind&&v->speed==p->speed);
            assert(abs(v->x-p->x)<=6&&abs(v->y-p->y)<=4);
            assert(abs(car_width(v)-car_width(p))<=4);
            if(v->kind<FRONT){
                assert(v->y==p->y&&v->speed*(v->x-p->x)>=0);
                if(v->speed<0)assert(v->y<700);else assert(v->y>700);
            }else if(v->kind==FRONT||v->kind==CAB){
                assert(v->x<=p->x&&v->y>=p->y);
                if(v->x<=580&&p->x>580)turns++;
            }else{
                assert(v->x<=p->x&&v->y<=p->y);
                if(v->y<=420&&p->y>420)turns++;
            }
            if(!v->velocity&&p->velocity)stops++;
            if(v->velocity&&!p->velocity){resumed++;if(v->velocity<=2)slow_starts++;}
        }
        if(d->signal==WALK&&v->y>=605)assert(v->x+car_width(v)/2<=488||v->x-car_width(v)/2>=755);
        for(int j=0;j<i;j++){
            const Car *b=d->fleet+j;
            if(!b->on)continue;
            checks++;
            assert(!cars_overlap(v,b));
            // Independent check on the actual screen bounds, including the parked bay.
            assert(abs(v->x-b->x)*2>=car_width(v)+car_width(b)||
              v->y<=b->y-car_height(b)||b->y<=v->y-car_height(v));
        }
        assert(v->x+car_width(v)/2<1157||v->x-car_width(v)/2>1212||
               v->y<429||v->y-car_height(v)>480);
    }
}
int main(void){
    District d;
    assert(open_district(&d,"content/people.tbl"));
    Actor a={.x=776,.y=840};
    for(int n=0;n<108000;n++)step(&d,&a);
    assert(resumed>100&&turns>200&&d.departed>800&&slow_starts==resumed);
    printf("PASS 30 minutes in motion / %lu vehicle pair checks / %d turns / %d restarts\n",checks,turns,resumed);
    int points[][2]={{606,654},{606,778},{878,526},{1120,644},{1000,654},{774,647},{1390,778},{933,456}};
    for(unsigned i=0;i<sizeof points/sizeof *points;i++){
        a.x=points[i][0];a.y=points[i][1];
        for(int n=0;n<4800;n++)step(&d,&a);
        a.x=776;a.y=840;
        for(int n=0;n<7200;n++)step(&d,&a);
        for(int j=0;j<CARS;j++)assert(!d.fleet[j].on||d.fleet[j].age<2200);
    }
    assert(stops>0&&slow_starts==resumed);
    printf("PASS 8 long street blockages and recovery / %lu total vehicle pair checks / zero overlaps\n",checks);
    for(unsigned seed=1;seed<=8;seed++){
        assert(open_district(&d,"content/people.tbl"));
        d.traffic_seed=seed*0x9e3779b9u;
        unsigned seen=0;
        for(int n=0;n<24000;n++){
            step(&d,&a);
            seen|=1u<<d.density;
        }
        assert(seen==7&&d.changes>=14);
    }
    printf("PASS eight traffic seeds, all densities / %lu vehicle pair checks overall\n",checks);
}
