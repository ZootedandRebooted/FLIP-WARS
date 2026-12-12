// SPDX-License-Identifier: GPL-3.0-only
#include "district.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
int main(void){
    District d;Map m;Actor a;
    assert(open_district(&d,"content/people.tbl")&&read_map(&m,"content/street.map"));
    spawn(&a,&m);
    int groups=0,passing=0,walk=0,off=0;
    for(int t=0;t<108000;t++){
        district_step(&d,&a);
        unsigned kinds=0;
        for(int j=0;j<CARS;j++)if(d.fleet[j].on){
            const Car *v=&d.fleet[j];
            assert(v->kind>=SUV&&v->kind<=BACK&&v->age<=2200);
            if(v->x>200&&v->x<1306)kinds|=1u<<v->kind;
        }
        if((kinds&(1<<BIKE))&&(kinds&(1<<QUAD)))groups++;
        Actor far={.x=328,.y=905},near={.x=980,.y=454};
        Ambience b=levels(&d,&near),c=levels(&d,&far);
        assert(b.train>=c.train);
        if(b.train>c.train)passing++;else off++;
        if(d.signal==WALK){
            walk++;
            if(d.tick%900==600){
                Actor cross={.x=679,.y=790};
                for(int j=0;j<28;j++)district_walk(&d,&cross,&m,UP|RUN);
                assert(cross.y<732);
            }
        }
    }
    assert(d.departed>800&&d.spawned>d.departed&&groups&&passing&&off&&walk>10000);
    printf("PASS 30 simulated minutes: %u arrivals, %u departures, %d group frames, %d rail frames, %d crossing ticks\n",
        d.spawned,d.departed,groups,passing,walk);
}
