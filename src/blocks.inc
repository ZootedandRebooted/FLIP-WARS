// SPDX-License-Identifier: GPL-3.0-only
// Story streets extend beyond the shared online position range. A parcel
// describes the collision footprint, storefront, minimap and entrance.
const char *const district_labels[]={"SUPPLIES","LISTENING BAR","MACHINES","BARBERSHOP","THREAD HOUSE","PARK JAM"};
Parcel parcel(int n,int idx){
    static const int order[8][6]={
        {0,1,2,3,5,4},{4,2,0,1,3,5},{1,3,5,4,0,2},{5,0,4,2,1,3},
        {2,4,1,0,5,3},{3,5,0,1,2,4},{4,0,3,5,2,1},{1,2,5,4,3,0}
    };
    int col=idx%3;
    if(idx>=6)return (Parcel){512+768*col,459,416,400,6};
    int offset=(n*3+idx*5)%7;
    int kind=order[n][idx];
    return (Parcel){512+768*col+(offset-3)*39,
        (idx<3?-439:2072)+((n*2+idx*3)%5-2)*51,kind==5?456:398,kind==5?286:348,kind};
}
int sky_gate(int n){return (int[]){512,1900,880,1280,2150,1390,430,1780}[n];}
// Shortcuts are on the story map only. The two fenced towns still require
// the original bridge detour. No existing saved tile becomes impassable.
int local_bridge(int n){
    return (int[]){1280,0,2120,0,1340,1960,0,1260}[n];
}
// Centre the side street in the clear gap between neighbouring lots.
int cross_lane(int n,int side,int col){
    Parcel a=parcel(n,side*3+col),b=parcel(n,side*3+col+1);
    return (a.x+a.width/2+b.x-b.width/2)/2;
}
bool town_ground(int n,int x,int y){
    if(n<0||n>7||y<TOWN_TOP||y>TOWN_BOTTOM)return false;
    if(y>=CITY_TOP&&y<555)return x>=245&&x<=2315&&(!detour(n)||abs(x-detour(n))>70);
    if(y>=862&&y<1054&&local_bridge(n)&&abs(x-local_bridge(n))<64)return true;
    if(y>=CITY_TOP&&y<=CITY_BOTTOM)return city_ground(n,x,y);
    if(x<92||x>2468)return false;
    if(y>0&&y<CITY_TOP&&detour(n)&&abs(x-detour(n))<70)return false;
    if(y>0&&y<CITY_TOP&&(x<245||x>2315))return false;
    for(int i=0;i<9;i++){
        Parcel b=parcel(n,i);
        if(abs(x-b.x)<=b.width/2&&y<=b.y&&y>b.y-b.height)return false;
    }
    return true;
}
static int district_target(Game *g){
    Actor *a=&g->d->inside;
    if(a->dir!=UP)return -1;
    for(int i=0;i<6;i++){
        Parcel b=parcel(g->p.station,i);
        if(abs(a->x-b.x)<122&&a->y>b.y&&a->y<=b.y+106)return b.kind;
    }
    return -1;
}
static const char *district_hint(Game *g){
    Actor *a=&g->d->inside;int n=g->p.station;
    int kind=district_target(g);
    if(kind>=0)return ((const char *[]){"A  BUY OR SELL","A  LISTEN TO LOCAL CUT","A  MACHINE EXCHANGE",
        "A  BARBER","A  THREAD HOUSE","A  TALK TO THE DJ"})[kind];
    if(a->y<TOWN_TOP+125&&abs(a->x-sky_gate(n))<134)
        return (g->p.flags&(REACHED<<(n+1)))?"UP  EXPRESS TO NEXT CITY":"FINISH THE EAST LINE TO OPEN";
    if(a->y>TOWN_BOTTOM-125&&abs(a->x-sky_gate(n?n-1:0))<134)
        return n?"DOWN  EXPRESS TO LAST CITY":"DOWN  EXPRESS HOME";
    return NULL;
}
static void district_stop(Game *g){
    int kind=district_target(g),n=g->p.station;
    if(kind<0)return;
    g->spin=0;
    if(kind==5){
        static const char *tips[]={
            "You can hear who wrote the break in the count-in. The listening bar has a fresh cut for you.",
            "The fence stops at the back of the shops. You can walk around it from the north end.",
            "The little triangles on the sleeves? June put those there for the night shift.",
            "That mixer plays the tape in reverse. Start at the right and work your way back.",
            "The ferry worker sings every day at six. Someone here has her voice on tape.",
            "I get my snare sound off the backboard. The crowd fills in the rest.",
            "Soot's up by the water. Talk to him before you try the Kiln.",
            "When the broadcast ends, go back to the clubs. They've been rehearsing a new set."
        };
        speak(g,"PARK DJ",tips[n]);return;
    }
    if(kind==1){
        if(!g->muted)phrase(g->audio,phrases[tracks[venues[n].track].clip],1);
        if(g->p.listened&(1u<<n)){speak(g,"DJ","Here's the club cut again. The first copy's in your bag.");return;}
        g->p.listened|=1u<<n;g->p.bag[2]++;
        snprintf(g->spoken,sizeof g->spoken,"You're hearing %s by %s. Here's a sample for the studio. First one's on us.",tracks[venues[n].track].name,venues[n].boss);
        speak(g,"DJ",g->spoken);if(!store_game(g))tell(g,"USE START TO SAVE");return;
    }
    g->p.riding=0;
    if(kind==0)page(g,COUNTER);
    else if(kind==2){page(g,MARKET);g->row=g->p.machine;}
    else if(kind==3){page(g,CHANGE);g->sub=1;}
    else page(g,SHOP);
}
static void express(Game *g,int n,bool north){
    if(north&&!(g->p.flags&(REACHED<<(n+1)))){tell(g,"FINISH %s FIRST",passages[n].name);return;}
    if(north&&n==7){return_block(g,true);return;}
    if(!north&&!n){return_block(g,false);return;}
    arrive(g,n+(north?1:-1),sky_gate(north?n:n-1),north?TOWN_BOTTOM-90:TOWN_TOP+90);
    g->d->inside.dir=north?UP:DOWN;
}
