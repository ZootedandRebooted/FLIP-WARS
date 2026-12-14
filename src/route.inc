// SPDX-License-Identifier: GPL-3.0-only
// Each lot number indexes the store atlas. The eight clubs have their own
// street addresses. A river splits each town, with two ways to cross it.
int city_lot(int n,int slot){
    static const int lots[8][3]={
        {10,0,8},{1,9,8},{10,2,9},{8,9,3},
        {8,4,10},{5,10,9},{10,8,6},{9,7,8}
    };
    return lots[n][slot];
}
int city_door(int n){
    if(n>=0&&n<8)for(int i=0;i<3;i++)if(city_lot(n,i)==n)return 512+768*i;
    return 512;
}
int footbridge(int n,int i){
    static const int crossing[8][2]={{512,2048},{824,1776},{512,1600},{1200,2048},
                                     {778,2050},{600,1450},{944,1800},{512,2048}};
    return crossing[n][i];
}
int detour(int n){
    return n==1?1060:n==3?1632:0;
}
bool city_ground(int n,int x,int y){
    int fence=detour(n);
    if(fence&&abs(x-fence)<70&&y<862)return false;
    if(n<0||n>=8||x<0||x>=CITY_W||y<CITY_TOP||y>CITY_BOTTOM)return false;
    if((x<245||x>CITY_W-245)&&(y<559||y>767))return false;
    if(y>=862&&y<1054)return abs(x-footbridge(n,0))<94||abs(x-footbridge(n,1))<94;
    if(y<555)for(int j=0;j<4;j++)if(abs(x-128-768*j)<81)return false;
    if(y>1200&&y<1330){
        if(abs(x-470)<88||abs(x-2080)<90||abs(x-1280)<104)return false;
    }
    return true;
}
static int venue_here(Game *g){
    Actor *a=&g->d->inside;
    if(a->dir!=UP||a->y<CITY_TOP||a->y>558)return -1;
    for(int i=0;i<3;i++)if(abs(a->x-512-i*768)<112)return city_lot(g->p.station,i);
    return -1;
}
static void return_block(Game *g,bool finals){
    Actor *a=g->a;
    *a=(Actor){.x=finals?538:1050,.y=finals?904:493,.dir=LEFT};follow_actor(a);
    switch_room(g->d,STREET);page(g,EXPLORE);
    if(finals){g->p.station=8;g->p.flags|=REACHED<<8;}
    tell(g,finals?"HOME / A AT THE STEPS FOR THE FINALS":"CROSSROADS / BACK UNDER THE TRAIN");
}
void arrive(Game *g,int n,int x,int y){
    if(n==8){return_block(g,true);return;}
    Career *p=&g->p;p->station=n;p->flags|=REACHED<<n;
    switch_room(g->d,PLAZA);
    g->d->inside=(Actor){.x=x,.y=y,.dir=x<=16?RIGHT:x>=CITY_W-16?LEFT:UP};
    page(g,EXPLORE);tell(g,"ROUTE %02d / %s",n+1,venues[n].area);
}
#include "blocks.inc"
void advice(Game *g){
    Career *p=&g->p;
    if(!p->bike)say(g,5,EXPLORE);
    else if(p->champion)say(g,61,EXPLORE);
    else say(g,p->medals?27+p->medals:36,EXPLORE);
}
// Rendering and conversation share an exact position, including the brief
// pauses to turn around at either end of a shop front.
Actor city_walker(int n,int slot,int tick){
    int t=(tick+179*slot+73*n)%396;
    int u=t%198,dist=u<169?u*2:338;
    return (Actor){.x=512+768*slot-170+(t<198?dist:338-dist),.y=580,
                   .dir=t<198?RIGHT:LEFT,.walk=u<169?dist/16%4:0};
}
int city_neighbor(Game *g){
    Actor *a=&g->d->inside;int n=g->p.station;
    if(g->d->room!=PLAZA||n>=8||a->y<559||a->y>826)return -1;
    int id=-1,best=10000;
    for(int i=0;i<3;i++){
        int x=512+768*i;
        Actor walker=city_walker(n,i,g->tick);
        Actor people[]={walker,{.x=x-178,.y=778},{.x=x+196,.y=773}};
        for(int j=0;j<3;j++){
            int score=talk_distance(a,people[j].x,people[j].y);
            if(score>=0&&score<best){id=i*3+j;best=score;}
        }
    }
    return id;
}
static void chat_in_city(Game *g,int id){
    static const char *names[]={"BO","SIM","MARS","PAZ","DEE","JOEY","LIN","ADA","TEO","RAE","WEST","OMO"};
    static const char *tips[]={
        "Nia cut the bass on my demo. Said it was fighting the kick. Try a Water track against her MPC.",
        "We lost a chunk of the sidewalk. Take the first footbridge south, then cross back up on the next one.",
        "Your rival's been here since sound check. Asked me twice if you'd made it to Second Spin.",
        "See that fence? The band's gear went around it on the south bank. Take both footbridges.",
        "I packed a tape of the ferry horn in the last crate to the southeast. Rohan needs to hear it.",
        "Rose turned a missed free throw into a snare. You can still hear the ball roll off at the end.",
        "Soot has the only clean cut of that track. Follow the speakers across the water.",
        "Vee sent something for you. Check the blue mailbox on the southwest bank before you see Jin."
    };
    static const char *banter[]={
        "I clock out in ten. Save me a spot by the speakers, will you?",
        "My sister cut the vocals for that single in our hallway. Best echo on the block.",
        "I can hear the show from here. Half a beat late, but the rent's cheaper.",
        "We keep the first copy of every local pressing. Yours goes in the front window.",
        "I came for one record. Now I need someone to help carry these crates.",
        "Can you hear that little click on the four? That's my lighter. They kept it in.",
        "The shop put my demo on this morning. I stayed for the whole thing and missed my train.",
        "Been trying to play that hook all day. My thumbs keep getting there before the drums.",
        "If you see the DJ, tell her my mom wants her good turntable back."
    };
    int n=g->p.station;
    unsigned visit=g->p.visits[n][id]++;
    g->talker=names[(id+5*n)%12];g->speaker=id;
    g->speech=visit%2?banter[(id+4+n)%9]:
        id%3==0&&g->p.medals==n?tips[n]:
        g->p.medals>n&&id%3==1?"I saw them hand you the badge. I was the one screaming up front!":banter[(id+n)%9];
    g->d->inside.walk=0;g->spin=0;page(g,CONVERSE);
}
static const char *city_prompt(Game *g){
    Actor *a=&g->d->inside;Career *p=&g->p;int n=p->station;
    if(a->y<CITY_TOP||a->y>CITY_BOTTOM)return district_hint(g);
    int spot=venue_here(g);
    if(city_neighbor(g)>=0)return "A  TALK";
    if(spot==n)return "A  ENTER VENUE";
    if(n==4&&spot==8&&p->champion&&!p->secret)return "A  GHOST SIGNAL";
    if(spot==8)return "A  MACHINE EXCHANGE";
    if(spot==9)return "A  THREAD HOUSE";
    if(spot==10)return "A  BARBERSHOP";
    if(detour(n)&&abs(a->x-detour(n))<152&&a->y<862&&a->dir==(a->x<detour(n)?RIGHT:LEFT))return "A  DETOUR / TAKE BOTH FOOTBRIDGES";
    if(a->x<222)return n?"<  WEST BRIDGE":"<  CROSSROADS";
    if(a->x>2338)return p->medals>n?"EAST BRIDGE  >":"BRIDGE CLOSED / WIN THIS CITY";
    if(a->y>=1080&&a->y<=1380){
        if(facing_person(a,470,1260,165))return "A  STUDIO / CHECK IN OR MAIL";
        if(facing_person(a,1280,1260,150))return "A  STREET SET";
        if(facing_person(a,2080,1260,165))return "A  DIG FOR SAMPLES";
        return "PHONE WEST / JAM CENTER / CRATES EAST";
    }
    if(p->medals==n){
        if(n==4&&!(p->flags&(FOUND<<4)))return "FERRY TAPE / CRATES SOUTHEAST";
        if(n==6&&!(p->flags&CLEAN_CUT))return "SOOT / STREET SET ACROSS THE RIVER";
        if(n==7&&!(p->flags&CONTRACT))return "MISS VEE / CHECK MAIL SOUTHWEST";
    }
    if(a->y>=1054)return a->y>1380?"SOUTH TO THE SHOPS":NULL;
    if(a->y>=862)return NULL;
    if(a->y>775)return "CROSS THE WATER TO THE SOUTH BANK";
    if(p->medals>n)return n==7?"EAST TO THE FINALS  >":"EAST TO THE NEXT CITY  >";
    int dx=city_door(n)-a->x;
    return abs(dx)<112?"WALK UP TO THE CLUB":dx<0?"<  CLUB TO THE WEST":"CLUB TO THE EAST  >";
}
static void enter_club(Game *g){
    g->p.riding=0;switch_room(g->d,CLUB);g->d->inside.y=622;g->notice=0;
}
static void street_stop(Game *g,unsigned k){
    Career *p=&g->p;Actor *a=&g->d->inside;
    if(a->y<CITY_TOP||a->y>CITY_BOTTOM){district_stop(g);return;}
    int n=p->station,spot=venue_here(g);
    int who=city_neighbor(g);
    if(who>=0&&(k&PLAY)){chat_in_city(g,who);return;}
    if(facing_person(a,1280,1260,150)){
        if(k&PLAY){meet(g,6,false);}
        return;
    }
    if(!(k&PLAY))return;
    if(detour(n)&&abs(a->x-detour(n))<152&&a->y<862&&a->dir==(a->x<detour(n)?RIGHT:LEFT)){say(g,n==1?53:54,EXPLORE);return;}
    if(spot==n){
        if(p->medals==n){
            if(n==4&&!(p->flags&(FOUND<<4))){say(g,55,EXPLORE);return;}
            if(n==6&&!(p->flags&CLEAN_CUT)){say(g,57,EXPLORE);return;}
            if(n==7&&!(p->flags&CONTRACT)){say(g,59,EXPLORE);return;}
        }
        enter_club(g);return;
    }
    if(spot==8&&p->champion&&n==4){
        if(!p->secret){meet(g,5,false);return;}
        if(!p->meetings[41]){p->meetings[41]=1;speak(g,"GHOST SIGNAL","You won the last cut. I'm back to fixing samplers now.");return;}
    }
    if(spot>=8){p->riding=0;g->spin=0;}
    if(spot==8){page(g,MARKET);g->row=p->machine;return;}
    if(spot==9||spot==10){page(g,spot==10?CHANGE:SHOP);g->sub=spot==10;return;}
    if(a->y>=1080&&a->y<=1380){
        if(facing_person(a,470,1260,165)){
            if(n==7&&!(p->flags&CONTRACT)){p->flags|=CONTRACT;say(g,60,EXPLORE);}
            else page(g,CHECK_IN);
            return;
        }
        if(facing_person(a,2080,1260,165)){
            if(!(p->flags&(FOUND<<n))){
                p->flags|=FOUND<<n;p->bag[2]+=2;p->cash+=40;
                if(n==4)say(g,56,EXPLORE);
                else tell(g,"FOUND TWO SAMPLES AND 40 CASH");
            }else tell(g,"CRATES EMPTY / TRY THE NEXT CITY");
            return;
        }
    }
    // Empty pavement has no interaction.
}
static void travel(Game *g,int x,int y,int step){
    Career *p=&g->p;Actor *a=&g->d->inside;int n=p->station;
    if(y<TOWN_TOP&&abs(x-sky_gate(n))<134){express(g,n,true);return;}
    if(y>TOWN_BOTTOM&&abs(x-sky_gate(n?n-1:0))<134){express(g,n,false);return;}
    if(detour(n)&&abs(x-detour(n))<=70&&y>0&&y<862){
        tell(g,"DETOUR / CROSS THE RIVER TO GET AROUND");return;
    }
    if((x<0||x>=CITY_W)&&(y<559||y>767)){a->walk=0;return;}
    if(x<0){
        if(!n)return_block(g,false);
        else enter_line(g,n-1,true);
    }else if(x>=CITY_W){
        if(p->medals<=n){tell(g,"WIN AT %s FIRST",venues[n].name);return;}
        enter_line(g,n,false);
    }else if(town_ground(n,x,y)){
        a->x=x;a->y=y;a->walk=(a->walk+step)%80;
    }else a->walk=0;
}
