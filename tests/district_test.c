// SPDX-License-Identifier: GPL-3.0-only
#include "menu.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
// Stay on the walkable grid for the whole trip. A menu action at each
// destination must be available without placing the actor at a test coordinate.
static void route_test(const Map *map){
    District d;Actor a;Menu menu={0};
    assert(open_district(&d,"content/people.tbl"));
    spawn(&a,map);
    const int route[][2]={{LEFT,42},{0,548},{UP,57},{LEFT,24},{RIGHT,36},{DOWN,65},{RIGHT,80}};
    for(unsigned i=0;i<sizeof route/sizeof *route;i++){
        for(int step=0;step<route[i][1];step++){
            district_step(&d,&a);
            district_walk(&d,&a,map,route[i][0]);
        }
        if(i==1)assert(d.signal==WALK);
        if(i==2)assert(decide(&menu,PLAY,&d,&a)==CHAT&&!strcmp(talk(&d,&a),"DREW"));
        if(i==3||i==6){
            assert(doorway(&d,&a)==(i==3?DELI:STUDIO));
            assert(decide(&menu,PLAY,&d,&a)==ENTER_ROOM);
        }
    }
    assert(!a.collisions);
    puts("PASS walk from spawn to crosswalk, conversation, bodega and studio");
}
int main(void){
    District d;Map m;Actor a;
    assert(open_district(&d,"content/people.tbl")&&read_map(&m,"content/street.map"));
    route_test(&m);
    assert(!open_district(&d,"content/street.map"));
    assert(open_district(&d,"content/people.tbl"));spawn(&a,&m);
    Menu menu={0};
    assert(decide(&menu,SAVE,&d,&a)==NOTHING&&decide(&menu,LOAD,&d,&a)==NOTHING);
    assert(decide(&menu,SAVE|LOAD,&d,&a)==NOTHING&&!menu.active);
    puts("PASS X and Y cannot save or load while exploring");
    assert(decide(&menu,EXIT,&d,&a)==NOTHING&&menu.active);
    decide(&menu,UP,&d,&a);assert(menu.row==QUIT);
    decide(&menu,PLAY,&d,&a);assert(menu.detail&&menu.choice==1);
    assert(decide(&menu,PLAY,&d,&a)==NOTHING&&menu.active&&!menu.detail);
    decide(&menu,DOWN,&d,&a);assert(menu.row==PRODUCER);
    for(int i=0;i<MENU_SIZE;i++){
        assert(menu.row==i);decide(&menu,PLAY,&d,&a);assert(menu.detail);
        if(i==TRACKS)assert(decide(&menu,PLAY,&d,&a)==TOGGLE);
        if(i==OPTIONS){
            decide(&menu,PLAY,&d,&a);decide(&menu,DOWN,&d,&a);decide(&menu,LEFT,&d,&a);
            assert(menu.no_weather&&menu.quiet);
        }
        decide(&menu,RUN,&d,&a);assert(!menu.detail&&menu.active);
        decide(&menu,DOWN,&d,&a);
    }
    for(int i=SLOT;i<=QUIT;i++){
        if(i==OPTIONS)continue;
        menu=(Menu){.active=true,.row=i};
        decide(&menu,PLAY,&d,&a);if(menu.choice)decide(&menu,UP,&d,&a);
        int r=decide(&menu,PLAY,&d,&a);assert(!menu.active);
        assert(r==(i==SLOT?WRITE_SLOT:i==RESTORE?READ_SLOT:i==NEW_STORY?BEGIN_STORY:LEAVE));
    }
    assert(decide(&menu,PLAY,&d,&a)==NOTHING);
    for(int i=DELI;i<=STUDIO;i++){
        a.x=i==DELI?449:1024;a.y=i==DELI?584:894;
        assert(clear_at(&m,a.x,a.y)&&doorway(&d,&a)==i);
        assert(decide(&menu,PLAY,&d,&a)==ENTER_ROOM);
        switch_room(&d,i);assert(doorway(&d,&a)<0);
        for(int t=0;t<90;t++)district_walk(&d,&a,&m,UP|RUN);
        assert(d.inside.y>=379&&d.inside.y<390&&!doorway(&d,&a));
        assert(decide(&menu,PLAY,&d,&a)==(i==STUDIO?TOGGLE:NOTHING));
        for(int t=0;t<90;t++)district_walk(&d,&a,&m,DOWN);
        assert(d.inside.y<=744&&decide(&menu,PLAY,&d,&a)==STEP_OUT);
        switch_room(&d,0);
    }
    Actor left={.x=120,.y=650},right={.x=1030,.y=889};
    assert(levels(&d,&right).studio>levels(&d,&left).studio);
    unsigned kinds=0,signals=0;int rain=0,night=0,rail=0,off=0,cycles=0;
    spawn(&a,&m);
    for(int t=0;t<28800;t++){
        district_step(&d,&a);signals|=1u<<d.signal;
        rain+=d.rain>0;night+=d.night>90;
        rail+=levels(&d,&a).train>0;off+=!d.people[4].visible;
        if(d.people[d.count].visible){cycles++;assert(d.signal==WALK);}
        for(int j=0;j<CARS;j++)if(d.fleet[j].on)kinds|=1u<<d.fleet[j].kind;
    }
    assert(signals==7&&rain&&night&&rail&&rail<28800&&off&&cycles&&d.spawned>100&&d.departed>100);
    assert((kinds&511)==511);
    memset(&d,0,sizeof d);d.fleet[0]=(Car){.x=797,.y=699,.kind=SEDAN,.on=true};
    for(int i=0;i<65;i++)district_walk(&d,&a,&m,UP);
    assert(a.y>=717&&a.collisions);
    d.fleet[0].x=431;d.fleet[0].y=650;
    Actor first={.x=286,.y=650},second={.x=600,.y=650};
    Ambience v=levels(&d,&first),z=levels(&d,&second);
    assert(v.road_r>v.road_l&&z.road_l>z.road_r);
    printf("PASS menu, two interiors, traffic collision, crossings, schedules, weather, day cycle and stereo levels\n");
}
