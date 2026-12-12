// SPDX-License-Identifier: GPL-3.0-only
#include "act.h"
#include <stdio.h>
#include <string.h>
#define CHECK(x) do{if(!(x)){printf("campaign failure line %d page %d\n",__LINE__,g.page);return false;}}while(0)
#define TAP(x) CHECK(!game_tick(&g,x,x))
#define SHOT(x) do {game_draw(r,&g);CHECK(cap(r,data,x ".bmp"));}while(0)
bool campaign_test(SDL_Renderer *r,Sound *s,const Map *m,const char *data,int (*cap)(SDL_Renderer*,const char*,const char*)){
    Game g={0};District d;Actor a;spawn(&a,m);
    CHECK(open_district(&d,"content/people.tbl"));
    CHECK(game_open(&g,&a,&d,m,s,data,false));g.row=0;
    TAP(0);SHOT("title");TAP(PLAY);if(g.page==REPLACE){TAP(PLAY);}
    CHECK(g.page==NAME);TAP(PLAY);TAP(RIGHT);TAP(RIGHT);TAP(PLAY);TAP(RIGHT);TAP(RIGHT);TAP(PLAY);TAP(EXIT);SHOT("style");
    if(owner_available()){TAP(SAVE);CHECK(g.p.outfit[0]==4);SHOT("local-look");TAP(RIGHT);TAP(LEFT);CHECK(g.p.outfit[0]==0);}
    TAP(PLAY);
    CHECK(g.page==RIVAL);TAP(PLAY);TAP(RIGHT);TAP(PLAY);TAP(EXIT);CHECK(!strcmp(g.p.rival,"AB"));
    TAP(PLAY);TAP(PLAY);TAP(PLAY);CHECK(d.room==HOME&&g.page==EXPLORE);
    SHOT("home");
    for(int j=0;j<35;j++){TAP(DOWN);}
    TAP(PLAY);CHECK(d.room==STREET);
    for(int j=0;j<10;j++){TAP(DOWN);}
    for(int j=0;j<47;j++){TAP(RIGHT);}
    CHECK(entrance(&g)==STUDIO);TAP(PLAY);TAP(PLAY);CHECK(g.page==DESK);SHOT("desk");
    Game at_desk=g;
    for(int i=0;i<3;i++){
        g=at_desk;
        for(int j=0;j<i;j++){TAP(RIGHT);}
        TAP(PLAY);TAP(PLAY);
        CHECK(g.p.machine==i&&matrix[rigs[g.p.enemy].stat[5]][rigs[i].stat[5]]>10);
        TAP(PLAY);TAP(0);CHECK(g.page==FIGHT&&g.match.side[0].rig==i&&g.match.side[1].rig==g.p.enemy);
        if(i==0){SHOT("mpc");}
        if(i==2){SHOT("ep");}
    }
    printf("PASS all three starter matchups and rival type advantage\n");
    g=at_desk;TAP(RIGHT);TAP(RIGHT);SHOT("desk-ep");TAP(PLAY);TAP(RUN);TAP(LEFT);TAP(PLAY);TAP(PLAY);
    CHECK(g.p.machine==1&&g.p.enemy==0);
    TAP(PLAY);CHECK(g.page==READY);
    TAP(0);CHECK(g.page==FIGHT);SHOT("battle");TAP(PLAY);SHOT("track-choice");
    for(int n=0;n<100&&g.page==FIGHT;n++){
        if(g.match.mode==1)g.match.pos=2;
        TAP(PLAY);
    }
    CHECK(s->length>0&&s->phrase);
    int peak=0;for(int j=0;j<s->length;j++)if(s->phrase[j]>peak)peak=s->phrase[j];
    CHECK(peak>1000);printf("PASS battle phrase peak %d\n",peak);
    CHECK(g.page==RESULT&&g.match.result==1&&g.p.level==2);SHOT("victory");
    printf("PASS rival battle and level up in %d turns\n",g.match.turn);
    challenge(&g,1,2,"CHAMP",2,0,true);g.match.pos=3;TAP(PLAY);
    CHECK(g.page==FIGHT&&g.match.official);
    g.match.pos=0;TAP(PLAY);g.match.pos=2;TAP(PLAY);
    CHECK(g.match.mode==4&&g.match.actor==1);
    challenge(&g,1,1,"CHAMP",2,0,true);
    TAP(PLAY);g.match.pos=2;TAP(PLAY);
    CHECK(g.match.mode==4&&g.match.actor==0);
    switch_room(&d,HOME);d.inside.y=533;page(&g,EXPLORE);
    CHECK(store_game(&g));g.p.machine=0;CHECK(resume_game(&g)&&g.p.machine==1&&d.room==HOME);SHOT("home-rig");
    switch_room(&d,WAX);SHOT("records");
    CHECK(!g.p.bike&&g.p.job);
    for(int n=0;n<45;n++){TAP(UP);}TAP(PLAY);CHECK(g.p.bike&&g.page==WORDS);
    TAP(PLAY);TAP(PLAY);CHECK(g.page==EXPLORE);TAP(PLAY);CHECK(g.page==SHOP);
    TAP(PLAY);CHECK(g.p.gear==1);TAP(RUN);
    for(int n=0;n<47;n++){TAP(DOWN);}TAP(PLAY);CHECK(d.room==STREET);
    TAP(EXIT);TAP(DOWN);TAP(DOWN);TAP(PLAY);CHECK(g.page==PACK);SHOT("bike-bag");
    TAP(PLAY);CHECK(g.p.riding);int x=a.x;TAP(LEFT);CHECK(a.x==x-12);
    TAP(LEFT|RUN);SHOT("riding");CHECK(store_game(&g));g.p.bike=0;
    CHECK(resume_game(&g)&&g.p.bike&&g.p.riding&&g.p.gear==1);
    TAP(EXIT);TAP(DOWN);TAP(DOWN);TAP(PLAY);TAP(PLAY);CHECK(!g.p.riding);
    unlock(&g,4);learn_next(&g);CHECK(g.page==LEARN);
    TAP(RUN);CHECK(g.p.kit[0]==0);
    g.selected=4;page(&g,LEARN);TAP(PLAY);CHECK(g.p.kit[0]==4);
    page(&g,LIBRARY);g.row=5;TAP(LOAD);CHECK(g.page==EXPLORE&&(g.p.flags&1));
    page(&g,CHANGE);TAP(RIGHT);TAP(RIGHT);TAP(DOWN);TAP(DOWN);TAP(DOWN);TAP(RIGHT);
    CHECK(g.p.outfit[0]==2&&g.p.outfit[3]==1);SHOT("clothes");TAP(PLAY);
    printf("PASS delivery, shop upgrade, ride, wheelie, save, dismount, equip and wardrobe\n");
    printf("PASS title, character, names, apartment, studio, starter, counterpick and career save\n");
    g.speed=2;g.audio=NULL;
    TAP(EXIT);TAP(DOWN);TAP(PLAY);CHECK(g.page==TOUR);
    SHOT("circuit");TAP(UP);TAP(UP);TAP(PLAY);CHECK(g.page==TOUR);TAP(DOWN);TAP(DOWN);
    int attempts=0;
    for(int venue=0;venue<=8;venue++){
        CHECK(g.page==TOUR&&g.row==venue+1);TAP(PLAY);CHECK(d.room==PLAZA);
        for(int i=0;i<70;i++){TAP(UP);}
        TAP(PLAY);CHECK(d.room==CLUB);
        if(!venue){SHOT("crowd");}
        if(venue==5){SHOT("court");}
        if(venue==8){SHOT("porch");}
        for(int set=0;set<32&&(venue<8?g.p.medals==venue:!g.p.champion);set++){
            for(int i=0;i<80;i++){TAP(UP);}
            TAP(PLAY);CHECK(g.page==MEET);TAP(PLAY);CHECK(g.page==FIGHT);
            attempts++;
            for(int j=0;j<150&&g.page==FIGHT;j++){
                Duel *b=&g.match;
                if(!b->mode){TAP(PLAY);}
                if(b->mode==1){
                    int best=-1,slot=0;
                    for(int z=0;z<4;z++){
                        Track *t=tracks+b->side[0].moves[z];
                        int weight=damage_roll(b->side,b->side+1,t,false,92)*t->accuracy;
                        if(b->side[0].left[z]&&weight>best){slot=z;best=weight;}
                    }
                    if(slot&1){TAP(RIGHT);}if(slot&2){TAP(DOWN);}
                }
                TAP(PLAY);
            }
            CHECK(g.page==RESULT);TAP(PLAY);
            if(g.page==FINALE){SHOT("champion");for(int i=0;i<4;i++){TAP(PLAY);}}
            while(g.page==LEARN){
                int replace=-1;
                for(int j=0;j<4;j++){
                    Track *t=tracks+g.p.kit[j],*u=tracks+g.selected;
                    if(t->type==u->type&&u->power>t->power&&u->effect!=6&&t->power)replace=j;
                }
                if(replace<0){TAP(RUN);}else{for(int j=0;j<replace;j++){TAP(DOWN);}TAP(PLAY);}
            }
            CHECK(g.page==EXPLORE);
        }
        printf("tour %d medals=%d wins=%d level=%d finals=%d\n",venue,g.p.medals,g.p.won,g.p.level,g.p.elite);
        CHECK(venue==8?g.p.champion:g.p.medals==venue+1);
        CHECK(store_game(&g)&&resume_game(&g));
        TAP(EXIT);TAP(DOWN);TAP(DOWN);TAP(DOWN);TAP(PLAY);CHECK(g.page==TOUR);
    }
    CHECK(g.p.elite==4&&g.p.medals==8&&g.p.resident==255);
    for(int i=0;i<4;i++){TAP(UP);}
    TAP(PLAY);CHECK(d.room==PLAZA&&g.p.station==4);
    for(int i=0;i<65;i++){TAP(LEFT);}
    TAP(PLAY);CHECK(g.page==MEET&&g.from==5);
    TAP(PLAY);CHECK(g.page==FIGHT&&g.match.kind==5);
    CHECK(resume_game(&g)&&g.p.champion&&g.p.medals==8&&g.p.station==8);
    printf("PASS champion save and hidden producer encounter\n");
    int money=g.p.cash,rank=g.p.level,tier=g.p.gear;
    switch_room(&d,PLAZA);g.p.station=0;d.inside.x=800;d.inside.y=480;
    TAP(PLAY);CHECK(g.page==MARKET);TAP(LEFT);SHOT("exchange");TAP(PLAY);
    CHECK(g.p.machine==0&&g.p.cash==money-rigs[0].price&&g.p.gear==tier&&g.p.level==rank);
    CHECK(store_game(&g)&&resume_game(&g));TAP(PLAY);TAP(RIGHT);TAP(PLAY);
    CHECK(g.p.machine==1&&g.p.cash==money-rigs[0].price);
    g.p.station=2;TAP(PLAY);CHECK(g.page==SHOP);TAP(PLAY);TAP(RUN);CHECK(g.p.bag[5]);
    d.inside.x=176;TAP(PLAY);CHECK(g.page==CHANGE);TAP(LEFT);TAP(PLAY);CHECK(g.p.outfit[0]==1);
    printf("PASS exchange, ownership reload, free re-equip, clothing and barber\n");
    printf("PASS 8 residents, 8 champions, 3 rival returns, 4 finals and ending / %d bouts\n",attempts);
    return true;
}
