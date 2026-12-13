// SPDX-License-Identifier: GPL-3.0-only
#ifndef FW_DISTRICT_H
#define FW_DISTRICT_H
#include "world.h"
enum { STREET, DELI, STUDIO };
enum { ROAD, AMBER, WALK };
enum { SUV,TAXI,SEDAN,BUS,TRUCK,MEDIC,BIKE,QUAD,MOTO,TRAIN,FRONT,CAB,REAR,BACK };
enum { CARS=16, LOCALS=28 };
typedef struct { int x,y,kind,speed,age; bool on; int distance,velocity; } Car;
typedef struct {
    int look,x0,y0,x1,y1,period,start,end,offset;
    int x,y,pose,facing;
    unsigned route,stride,visits;
    int pause;
    bool visible;
} Local;
typedef struct {
    unsigned tick,spawned,departed;
    unsigned traffic_seed,next_density,next_arrival[4],changes;
    int density;
    int room,signal,rail,night,rain,count,board;
    bool walk_open;
    Actor inside;
    Car fleet[CARS];
    Local people[LOCALS];
} District;
typedef struct { int studio,train,road_l,road_r,rain,crowd; } Ambience;
bool open_district(District *d,const char *file);
void district_step(District *d,const Actor *a);
void district_walk(District *d,Actor *a,const Map *m,unsigned held);
void switch_room(District *d,int room);
int doorway(const District *d,const Actor *a);
bool at_console(const District *d);
bool facing_person(const Actor *a,int x,int y,int reach);
int talk_distance(const Actor *a,int x,int y);
int nearby_local(const District *d,const Actor *a);
const char *talk(const District *d,const Actor *a);
int car_width(const Car *c);
int car_height(const Car *c);
bool cars_overlap(const Car *c,const Car *b);
int train_age(const District *d);
Ambience levels(const District *d,const Actor *a);
#endif
