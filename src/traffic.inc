// SPDX-License-Identifier: GPL-3.0-only
// Travel is in sixteenths of a pixel along a path. The two avenue paths
// curve into or out of the westbound lane. The eastbound lane stays clear.
enum { WEST_Y=654,EAST_Y=778,STOP=192,MERGE=1000,CORNER=220,STRAIGHT=390 };
static bool inbound(int kind){return kind==FRONT||kind==CAB;}
static bool outbound(int kind){return kind==REAR||kind==BACK;}
static void locate(Car *c,int distance){
    c->distance=distance;
    int s=distance/16;
    if(c->kind<FRONT){
        c->x=s;c->y=c->speed>0?EAST_Y:WEST_Y;return;
    }
    bool in=inbound(c->kind);
    int u=clamp(s-CORNER,0,170);
    c->y=s<=CORNER?334+s:554+u*(340-u)/289;
    if(in)c->x=s<=CORNER?1025-s*77/100:856-(145*u+39*u*u/170)/170;
    else c->x=s<=CORNER?1026+s*28/100:1087+133*u*u/28900;
    if(s>=STRAIGHT)c->x=in?672-(s-STRAIGHT):1220+(s-STRAIGHT);
}
int car_width(const Car *c){
    static const int widths[]={205,186,193,238,177,182,109,110,100};
    if(c->kind<FRONT)return widths[c->kind];
    int s=c->distance/16;
    if(s<=CORNER)return 5+s*40/100;
    return 93+clamp(s-CORNER,0,170)*(c->kind==BACK?109:96)/170;
}
int car_height(const Car *c){
    static const int heights[]={100,100,93,113,114,113,100,100,81};
    if(c->kind<FRONT)return heights[c->kind];
    int s=c->distance/16;
    int h=c->kind==BACK?99:c->kind==CAB?92:84;
    return s<CORNER?car_width(c)*h/93:h;
}
// Keep room around the projected sprites as well as their tires.
// Perspective makes a queue near the train much shorter on the screen.
bool cars_overlap(const Car *c,const Car *b){
    int gap=(c->y<430||b->y<430)?5:16;
    return abs(c->x-b->x)<(car_width(c)+car_width(b)+1)/2+gap&&
        c->y+5>b->y-car_height(b)&&b->y+5>c->y-car_height(c);
}
static bool occupied(const District *d,const Car *c,const Car *ignore){
    for(int j=0;j<CARS;j++){
        const Car *b=&d->fleet[j];
        if(b!=ignore&&b->on&&cars_overlap(c,b))return true;
    }
    return false;
}
static void create(District *d,int kind,int s,int speed){
    Car c={.kind=kind,.speed=speed,.on=true,.velocity=kind>=FRONT&&s<=CORNER?10:16*abs(speed)};
    locate(&c,s*16);
    if(occupied(d,&c,NULL))return;
    for(int i=0;i<CARS;i++)if(!d->fleet[i].on){
        d->fleet[i]=c;d->spawned++;return;
    }
}
static void first_clump(District *d){
    create(d,SUV,545,3);
    create(d,BIKE,793,-4);d->fleet[1].age=53;
    create(d,QUAD,1018,-4);d->fleet[2].age=49;
    create(d,MOTO,1200,-4);
    create(d,FRONT,164,4);create(d,CAB,72,4);
    create(d,REAR,137,-4);create(d,BACK,58,-4);
}
static unsigned traffic_roll(District *d,int range){
    unsigned x=d->traffic_seed;
    x^=x<<13;x^=x>>17;x^=x<<5;
    d->traffic_seed=x;
    return x%(unsigned)range;
}
static void arrivals(District *d,int phase){
    // Independent clocks for the two through lanes and the two turns. A
    // change of demand never removes a car or forces one into occupied space.
    if(d->tick>=d->next_density){
        d->density=d->changes?(d->density+1+traffic_roll(d,2))%3:traffic_roll(d,3);
        d->changes++;d->next_density=d->tick+540+traffic_roll(d,1081);
    }
    for(int i=0;i<4;i++){
        if(d->tick<d->next_arrival[i])continue;
        int delay=(int[]){284,146,68}[d->density];
        int west=0,turning=0;
        for(int z=0;z<CARS;z++){
            Car *v=&d->fleet[z];if(!v->on)continue;
            west+=inbound(v->kind)||(v->kind<FRONT&&v->speed<0);
            turning+=inbound(v->kind)&&v->distance<STRAIGHT*16;
        }
        if((i==1&&west>=5)||(i==2&&(turning>=2||west>=5))){
            d->next_arrival[i]=d->tick+40;continue;
        }
        if(i<2){
            int type=traffic_roll(d,12);
            int kind=type<9?type:type==9?TAXI:type==10?SEDAN:SUV;
            int speed=(kind>=BIKE?4:3)+traffic_roll(d,2);
            create(d,kind,i?ART_W+144:-144,i?-speed:speed);
        }else if(i==2){
            create(d,traffic_roll(d,2)?FRONT:CAB,22,4);
            delay+=85;
        }else{
            create(d,traffic_roll(d,2)?REAR:BACK,660,-4);
            delay+=95;
        }
        // Thin out new queues during pedestrian phases.
        d->next_arrival[i]=d->tick+delay+traffic_roll(d,delay)+(phase>=442&&i<2?96:0);
    }
}
static int nose(const Car *c){return c->x+(c->speed>0?1:-1)*((car_width(c)+1)/2);}
static int limit(const District *d,const Car *c,int phase){
    int space=10000;
    if(inbound(c->kind)){
        if(c->distance>STOP*16)return space;
        bool clear=phase<299;
        for(int i=0;i<CARS&&clear;i++){
            const Car *b=d->fleet+i;
            if(!b->on||b==c||outbound(b->kind))continue;
            if(inbound(b->kind)){
                if(b->distance>STOP*16&&b->x+car_width(b)/2>675)clear=false;
            }else if(b->speed<0&&nose(b)<MERGE&&b->x+car_width(b)/2>675)clear=false;
        }
        return clear?space:STOP*16-c->distance;
    }
    if(outbound(c->kind))return space;
    int front=nose(c);
    // Stop before the stripes unless there is time to clear the whole bus.
    if(d->signal!=ROAD||phase+(car_width(c)+305)/abs(c->speed)>=574){
        if(c->speed>0&&front<=483)space=483-front;
        if(c->speed<0&&front>=761)space=front-761;
    }
    if(c->speed<0&&front>=MERGE){
        for(int j=0;j<CARS;j++){
            const Car *b=d->fleet+j;
            if(!b->on||!inbound(b->kind))continue;
            int s=b->distance/16;
            if((s>=171&&(phase<299||phase>=584))||(s>=STOP&&b->distance>STOP*16)){
                if(s<STRAIGHT){space=front-MERGE;break;}
            }
        }
    }
    return space*16;
}
static bool hazard(const District *d,const Actor *a,const Car *c,int delta){
    Car next=*c;
    locate(&next,c->distance+(c->speed>0?delta:-delta));
    if(occupied(d,&next,c))return true;
    if(d->room)return false;
    return abs(next.y-a->y)<27&&abs(next.x-a->x)<car_width(&next)/2+23&&
        abs(next.x-a->x)+abs(next.y-a->y)<=abs(c->x-a->x)+abs(c->y-a->y);
}
static void traffic(District *d,const Actor *a,int phase){
    arrivals(d,phase);
    for(int i=0;i<CARS;i++){
        Car *c=&d->fleet[i];if(!c->on)continue;
        c->age++;
        int s=c->distance/16;
        int target=abs(c->speed)*16;
        if(c->kind>=FRONT&&s<STRAIGHT)target=s<CORNER?7+s/11:27+(s-CORNER)*37/170;
        if(outbound(c->kind)&&s<=STRAIGHT+24&&target>48)target=48;
        int v=clamp(target,c->velocity-3,c->velocity+2);
        int room=limit(d,c,phase);
        // Predict the stopping distance. A new obstacle may require an
        // immediate stop, even after the next car already moved this tick.
        int look=v*(v+4)/8+16;
        for(int ahead=16;ahead<=look&&ahead<=room;ahead+=48){
            if(hazard(d,a,c,ahead)){room=ahead-16;break;}
        }
        while(v>0&&v*(v+4)/8>room)v--;
        v=clamp(v,0,room);
        if(v&&hazard(d,a,c,v))v=0;
        c->velocity=v;
        if(v)locate(c,c->distance+(c->speed>0?v:-v));
        if(c->x>ART_W+155||c->x< -200||(outbound(c->kind)&&c->distance<22*16)){
            c->on=false;d->departed++;
        }
    }
}
static bool crosswalk_clear(const District *d){
    for(int j=0;j<CARS;j++){
        const Car *v=&d->fleet[j];
        if(v->on&&v->y>=605&&v->x+car_width(v)/2>488&&v->x-car_width(v)/2<755)return false;
    }
    return true;
}
