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
    if(a->y>558)return -1;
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
void advice(Game *g){
    Career *p=&g->p;
    if(!p->bike)say(g,5,EXPLORE);
    else if(p->champion)say(g,61,EXPLORE);
    else say(g,p->medals?27+p->medals:36,EXPLORE);
}
static const char *city_prompt(Game *g){
    Actor *a=&g->d->inside;Career *p=&g->p;int n=p->station;
    int spot=venue_here(g);
    if(spot==n)return "A  ENTER VENUE";
    if(n==4&&spot==8&&p->champion)return "A  GHOST SIGNAL";
    if(spot==8)return "A  MACHINE EXCHANGE";
    if(spot==9)return "A  THREAD HOUSE";
    if(spot==10)return "A  BARBERSHOP";
    if(detour(n)&&abs(a->x-detour(n))<152&&a->y<862)return "A  DETOUR / TAKE BOTH FOOTBRIDGES";
    if(a->x<222)return n?"<  WEST BRIDGE":"<  CROSSROADS";
    if(a->x>2338)return p->medals>n?"EAST BRIDGE  >":"BRIDGE CLOSED / WIN THIS CITY";
    if(a->y>=1080){
        if(abs(a->x-470)<160)return "A  MISS VEE / MAIL";
        if(abs(a->x-1280)<176)return "A  STREET SET";
        if(abs(a->x-2080)<172)return "A  DIG FOR SAMPLES";
        return "PHONE WEST / JAM CENTER / CRATES EAST";
    }
    if(p->medals==n){
        if(n==4&&!(p->flags&(FOUND<<4)))return "FERRY TAPE / CRATES SOUTHEAST";
        if(n==6&&!(p->flags&CLEAN_CUT))return "SOOT / STREET SET ACROSS THE RIVER";
        if(n==7&&!(p->flags&CONTRACT))return "MISS VEE / CHECK MAIL SOUTHWEST";
    }
    if(a->y>775)return "CROSS THE WATER TO THE SOUTH BANK";
    if(p->medals>n)return n==7?"EAST TO THE FINALS  >":"EAST TO THE NEXT CITY  >";
    int dx=city_door(n)-a->x;
    return abs(dx)<112?"WALK UP TO THE CLUB":dx<0?"<  CLUB TO THE WEST":"CLUB TO THE EAST  >";
}
static void enter_club(Game *g){
    g->p.riding=0;switch_room(g->d,CLUB);g->d->inside.y=622;g->notice=0;
}
static void street_stop(Game *g){
    Career *p=&g->p;Actor *a=&g->d->inside;
    int n=p->station,spot=venue_here(g);
    if(detour(n)&&abs(a->x-detour(n))<152&&a->y<862){say(g,n==1?53:54,EXPLORE);return;}
    if(spot==n){
        if(p->medals==n){
            if(n==4&&!(p->flags&(FOUND<<4))){say(g,55,EXPLORE);return;}
            if(n==6&&!(p->flags&CLEAN_CUT)){say(g,57,EXPLORE);return;}
            if(n==7&&!(p->flags&CONTRACT)){say(g,59,EXPLORE);return;}
        }
        enter_club(g);return;
    }
    if(spot==8&&p->champion&&n==4){g->from=5;page(g,MEET);return;}
    if(spot==8){page(g,MARKET);g->row=p->machine;return;}
    if(spot==9||spot==10){page(g,spot==10?CHANGE:SHOP);g->sub=spot==10;return;}
    if(a->y>=1080){
        if(abs(a->x-470)<160){
            if(n==7&&!(p->flags&CONTRACT)){p->flags|=CONTRACT;say(g,60,EXPLORE);}
            else advice(g);
            return;
        }
        if(abs(a->x-1280)<176){g->from=6;page(g,MEET);return;}
        if(abs(a->x-2080)<172){
            if(!(p->flags&(FOUND<<n))){
                p->flags|=FOUND<<n;p->bag[2]+=2;p->cash+=40;
                if(n==4)say(g,56,EXPLORE);
                else tell(g,"FOUND TWO SAMPLES AND 40 CASH");
            }else tell(g,"CRATES EMPTY / TRY THE NEXT CITY");
            return;
        }
    }
    say(g,37+n,EXPLORE);
}
static void travel(Game *g,int x,int y,int step){
    Career *p=&g->p;Actor *a=&g->d->inside;int n=p->station;
    if(detour(n)&&abs(x-detour(n))<=70&&y<862){
        tell(g,"DETOUR / CROSS THE RIVER TO GET AROUND");return;
    }
    if(x<0){
        if(!n)return_block(g,false);
        else arrive(g,n-1,CITY_W-4,y);
    }else if(x>=CITY_W){
        if(p->medals<=n){tell(g,"WIN AT %s FIRST",venues[n].name);return;}
        arrive(g,n+1,4,y);
    }else if(city_ground(n,x,y)){
        a->x=x;a->y=y;a->walk=(a->walk+step)%80;
    }else a->walk=0;
}
