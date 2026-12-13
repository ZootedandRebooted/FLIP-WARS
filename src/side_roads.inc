// SPDX-License-Identifier: GPL-3.0-only
// Two side streets unlock with the bike. Both can also be explored on foot.
// They lead to the first city without bypassing the badge gates.
enum { MARKET_CRATE=1<<29, UPTOWN_CRATE=1<<30 };
bool side_ground(int x,int y){
    if(x<0||x>=SIDE_WIDTH||y<412||y>838)return false;
    if((x<170||x>=SIDE_WIDTH-170)&&(y<514||y>736))return false;
    if(y>736&&abs(x-960)>118)return false;
    return true;
}
static void side_entry(Game *g,int room,int x,int y,int dir){
    switch_room(g->d,room);
    g->d->inside=(Actor){.x=x,.y=y,.dir=dir};
    g->spin=0;page(g,EXPLORE);
    tell(g,room==UPTOWN?"UPTOWN / THE NIGHT TRAIN":"WEST MARKET / VINYL ROW");
}
static void street_entry(Game *g,int x,int y,int dir){
    *g->a=(Actor){.x=x,.y=y,.dir=dir};follow_actor(g->a);
    g->spin=0;switch_room(g->d,STREET);page(g,EXPLORE);
    tell(g,"CROSSROADS / BACK ON THE BLOCK");
}
bool block_exit(Game *g,unsigned held){
    Actor *a=g->a;
    if(!g->p.bike||g->d->room)return false;
    // The road narrows in perspective. Use its actual collision edge so
    // holding a direction from either lane also reaches the next map.
    bool bridge=a->x>750&&a->y<566;
    bool west_lane=a->y>=566&&a->y<=800&&a->x<620;
    if((held&UP)&&bridge&&a->x<=1160&&
       (a->y<=466||!clear_at(g->map,a->x,a->y-1))){
        side_entry(g,UPTOWN,960,817,UP);
    }else if((held&LEFT)&&((bridge&&a->x<=915)||
             (west_lane&&!clear_at(g->map,a->x-1,a->y)))){
        side_entry(g,WEST_MARKET,SIDE_WIDTH-31,638,LEFT);
    }else if((held&RIGHT)&&bridge&&a->x>=1112){
        arrive(g,0,4,ROUTE_Y);
    }else return false;
    return true;
}
static int side_spot(const Actor *a){
    if(a->dir==UP&&a->y<515)for(int i=0;i<3;i++)if(abs(a->x-372-588*i)<123)return i;
    return -1;
}
static const char *side_hint(Game *g){
    Actor *a=&g->d->inside;bool north=g->d->room==UPTOWN;
    int i=side_spot(a);
    if(i==0)return north?"A  MACHINE EXCHANGE":"A  THREAD HOUSE";
    if(north&&facing_person(a,851,423,145))return "A  ASK THE CONDUCTOR";
    if(i==1&&!north&&!facing_person(a,1076,431,145))return "FACE THE CRATES";
    if(i==1)return north?"FACE THE CONDUCTOR":"A  SEARCH THE CRATES";
    if(i==2)return north?"A  BARBERSHOP":"A  MACHINE EXCHANGE";
    if(a->y>718&&abs(a->x-960)<124)return "DOWN TO CROSSROADS";
    if(a->x<304)return north?"< WEST MARKET":"< UPTOWN";
    if(a->x>1620)return north?"RAIL YARD >":"CROSSROADS >";
    return north?"< MARKET    DOWN TO CROSSROADS    RAIL YARD >":"< UPTOWN    WALK UP TO THE SHOPS    CROSSROADS >";
}
static void side_stop(Game *g,unsigned k){
    bool north=g->d->room==UPTOWN;
    int i=side_spot(&g->d->inside);
    if(north&&(k&PLAY)&&facing_person(&g->d->inside,851,423,145))i=1;
    else if(!(k&PLAY)||i<0||(north&&i==1))return;
    if(i==1&&!north&&!facing_person(&g->d->inside,1076,431,145))return;
    if(i==1){
        unsigned bit=north?UPTOWN_CRATE:MARKET_CRATE;
        if(north){
            bool again=(g->p.flags&bit)!=0;
            if(!again){g->p.flags|=bit;g->p.bag[2]++;phrase(g->audio,phrases[2],0);}
            speak(g,"REY",again?"Last train for Rail Yard runs east.":"Taped these train chimes for you. One sample for your next set.");
            return;
        }
        if(g->p.flags&bit)tell(g,"CRATES EMPTY / TRY UPTOWN");
        else{
            g->p.flags|=bit;g->p.bag[2]++;
            tell(g,"FOUND A DUSTY SOUL RECORD.  +1 SAMPLE");
            phrase(g->audio,phrases[1],0);
        }
        return;
    }
    g->p.riding=0;g->spin=0;
    if((north&&i==0)||(!north&&i==2)){page(g,MARKET);g->row=g->p.machine;}
    else if(north){page(g,CHANGE);g->sub=1;}
    else page(g,SHOP);
}
static void side_step(Game *g,int x,int y,int step){
    Actor *a=&g->d->inside;
    bool north=g->d->room==UPTOWN;
    if(y>838&&abs(x-960)<=118){street_entry(g,1010,489,DOWN);return;}
    if(x<0){
        if(north)side_entry(g,WEST_MARKET,SIDE_WIDTH-31,622,LEFT);
        else side_entry(g,UPTOWN,960,622,LEFT);
        return;
    }
    if(x>=SIDE_WIDTH){
        if(north)arrive(g,0,4,ROUTE_Y);
        else street_entry(g,360,612,RIGHT);
        return;
    }
    if(side_ground(x,y)){a->x=x;a->y=y;a->walk=(a->walk+step)%80;}
    else a->walk=0;
}
