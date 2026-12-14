// SPDX-License-Identifier: GPL-3.0-only
#include "act.h"
#include "pad.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#define CHECK(x) do{if(!(x)){printf("campaign failure line %d page %d\n",__LINE__,g.page);return false;}}while(0)
// Convert every scripted direction to a left-stick deflection, including
// menu and battle commands. Each TAP represents a separate press.
static bool tap(Game *g,unsigned input){
    Pad pad={0};const Config config={6,5,7,8,14,50};
    Sint16 x=input&LEFT?-23000:input&RIGHT?23000:0;
    Sint16 y=input&UP?-23000:input&DOWN?23000:0;
    unsigned action=(input&~15u)|decode(&pad,&config,0,0,x,y);
    // Unless testing the typewriter separately, wait for the line to finish.
    if(input==PLAY&&(g->page==WORDS||g->page==MEET||g->page==INVITE||g->page==CONVERSE||g->page==CALL_OUT))g->clock=240;
    return action==input&&!game_tick(g,action,action);
}
#define TAP(x) CHECK(tap(&g,(x)))
#define SHOT(x) do {if(g.page==WORDS||g.page==MEET||g.page==CONVERSE||g.page==INVITE||g.page==CALL_OUT)g.clock=240;game_draw(r,&g);CHECK(cap(r,data,x ".bmp"));}while(0)
// Pick the most effective playable track with controller inputs only.
static bool play_set(Game *game){
    Game g=*game;
    for(int j=0;j<400&&g.page==FIGHT;j++){
        Duel *b=&g.match;
        if(!b->mode){TAP(PLAY);}
        if(b->mode==1){
            int best=-1,slot=0;
            for(int z=0;z<4;z++){
                Track *t=tracks+b->side[0].moves[z];
                int weight=damage_roll(b->side,b->side+1,t,false,92)*t->accuracy;
                if(b->side[0].left[z]&&weight>best){slot=z;best=weight;}
            }
            if((slot^b->pos)&1){TAP(RIGHT);}if((slot^b->pos)&2){TAP(DOWN);}
        }
        TAP(PLAY);
    }
    CHECK(g.page==RESULT);TAP(PLAY);
    *game=g;return true;
}
#define HORIZONTAL(target) do{int to=(target);for(int count=0;count<660&&abs(d.inside.x-to)>6;count++){TAP(d.inside.x<to?RIGHT:LEFT);} CHECK(abs(d.inside.x-to)<=6);}while(0)
#define VERTICAL(target) do{int to=(target);for(int count=0;count<330&&abs(d.inside.y-to)>6;count++){TAP(d.inside.y<to?DOWN:UP);} CHECK(abs(d.inside.y-to)<=6);}while(0)
#include "line_test.inc"
bool campaign_test(SDL_Renderer *r,Sound *s,const Map *m,const char *data,int (*cap)(SDL_Renderer*,const char*,const char*)){
    Game g={0};District d;Actor a;spawn(&a,m);
    CHECK(open_district(&d,"content/people.tbl"));
    CHECK(game_open(&g,&a,&d,m,s,data));CHECK(g.page==TITLE&&g.row==0);
    CHECK(g.quiet&&g.menu.quiet);CHECK(s&&s->title_mode&&s->playing&&s->title_frames==1920000);
    CHECK(room_scale_test(r));CHECK(wardrobe_test(r,&g));
    // Capture the wardrobe at game resolution in three representative views.
    {
        Game saved=g;
        for(int variant=1;variant<=3;variant++){
            g=saved;g.page=CHANGE;g.row=CANS;
            g.p.outfit[CANS]=variant;g.p.outfit[TONE]=variant;
            g.p.outfit[JACKET]=variant;g.p.outfit[PANTS]=variant;g.p.outfit[SHOES]=variant;
            for(int view=0;view<4;view++){
                char filename[64];snprintf(filename,sizeof filename,"polish-fit-%d-%d.bmp",variant,view);
                g.view_pose=view;game_draw(r,&g);CHECK(cap(r,data,filename));
            }
        }
        g=saved;puts("PASS polished wardrobe: three finishes and skin tones in front, side, back and stage");
    }
    TAP(0);SHOT("title");
    for(int j=0;j<360;j++){TAP(0);}
    CHECK(g.page==TITLE&&g.row==0&&d.room==STREET);
    TAP(DOWN);CHECK(g.row==1);SHOT("multiplayer");
    TAP(PLAY);CHECK(g.page==LINK_ROOM&&g.link.step==LINK_RIG&&g.link.fd==-1);
    TAP(RUN);CHECK(g.page==TITLE&&g.row==0);
    TAP(DOWN);TAP(DOWN);TAP(PLAY);CHECK(g.page==SETTINGS);TAP(RUN);
    TAP(UP);TAP(UP);TAP(PLAY);CHECK(g.page==CREDITS);TAP(RUN);
    TAP(EXIT);CHECK(g.page==STORY_MENU&&g.row==0);SHOT("story-mode");
    TAP(UP);TAP(PLAY);CHECK(g.page==TITLE&&g.row==0);
    TAP(PLAY);TAP(RUN);CHECK(g.page==TITLE&&g.row==0);
    TAP(PLAY);CHECK(g.page==STORY_MENU&&g.row==0);
    TAP(PLAY);CHECK(g.page==PROLOGUE&&d.room==STREET);
    TAP(RUN);CHECK(g.page==STORY_MENU&&g.row==0);
    TAP(PLAY);CHECK(g.page==PROLOGUE);SHOT("opening");
    printf("PASS separate Story Mode and Multiplayer, offline sampler selection, settings, credits and back\n");
    TAP(PLAY);CHECK(!d.tick);
    CHECK(!s->title_mode&&!s->playing);
    CHECK(s->score==STORY_MUSIC);
    // Keep the long, fixed-input championship replay on its route. The
    // dedicated road test below uses the normal distance and cooldown logic.
    g.distance_left=10000000;
    puts("PASS Last Train on title and automatic Corner Store at home");
    CHECK(g.page==EXPLORE&&d.room==HOME&&!g.p.name[0]&&g.p.machine==-1);SHOT("home");
    for(int j=0;j<57&&d.room==HOME;j++){TAP(DOWN);}
    CHECK(d.room==STREET);SHOT("outside");
    {
        Game before=g;District street=d;Actor curb=a;
        for(int t=0;t<14400;t++){
            district_step(&d,&a);
            for(int i=0;i<=d.count;i++)CHECK(!d.people[i].visible||d.people[i].y<862||d.people[i].x>532);
        }
        for(int i=0;i<60;i++){TAP(LEFT);}
        CHECK(g.page==EXPLORE&&a.x<=300&&entrance(&g)==HOME);
        SHOT("apartment-door");a.dir=RIGHT;TAP(PLAY);TAP(SAVE);a.dir=LEFT;CHECK(d.room==STREET);TAP(PLAY);CHECK(d.room==HOME);
        TAP(PLAY);CHECK(d.room==HOME);d.inside.dir=DOWN;TAP(PLAY);CHECK(d.room==STREET);
        for(int i=0;i<60;i++){TAP(RIGHT);}
        CHECK(a.x>=508&&g.page==EXPLORE);
        g.p.chapter=2;g.notice=0;
        a=(Actor){.x=338,.y=605,.dir=DOWN};follow_actor(&a);
        CHECK(clear_at(g.map,a.x,a.y));
        TAP(PLAY);TAP(SAVE);TAP(LOAD);CHECK(g.page==EXPLORE&&!g.notice);
        a.dir=UP;TAP(PLAY);CHECK(g.page==CONVERSE&&g.speaker==0&&g.speech);
        SHOT("neighbors");
        const char *first=g.speech;
        unsigned when=d.tick;
        TAP(RIGHT);CHECK(d.tick==when&&a.x==338);
        TAP(RUN);TAP(PLAY);CHECK(g.page==CONVERSE&&strcmp(g.speech,first));
        TAP(PLAY);CHECK(g.page==EXPLORE);
        TAP(EXIT);g.menu.row=OPTIONS;TAP(PLAY);TAP(UP);TAP(PLAY);
        CHECK(g.muted&&s->score==NO_MUSIC);
        TAP(PLAY);CHECK(!g.muted&&s->score==STORY_MUSIC);
        g=before;d=street;a=curb;
        puts("PASS facing a neighbor, dialogue changes, empty A, X/Y and music switch");
        puts("PASS apartment approach, door and return / clear all day");
    }
    for(int j=0;j<98&&g.page==EXPLORE;j++){TAP(RIGHT);}
    CHECK(g.page==APPROACH);
    for(int j=0;j<95&&g.page==APPROACH;j++){TAP(0);}
    CHECK(g.page==INVITE);SHOT("mentor");TAP(PLAY);TAP(PLAY);CHECK(g.page==ESCORT);
    for(int j=0;j<20;j++){TAP(0);}SHOT("escort");
    for(int j=0;j<120&&g.page==ESCORT;j++){TAP(0);}
    CHECK(d.room==STUDIO&&g.page==WORDS&&!g.p.name[0]);SHOT("shop");TAP(PLAY);
    CHECK(g.page==NAME);SHOT("name");TAP(PLAY);TAP(RIGHT);TAP(RIGHT);TAP(PLAY);TAP(RIGHT);TAP(RIGHT);TAP(PLAY);TAP(EXIT);SHOT("style");
    // Keep optional preview inputs out of the fixed first-battle timing.
    Game editor_state=g;District studio=d;
    TAP(DOWN);TAP(RIGHT);TAP(DOWN);TAP(DOWN);TAP(DOWN);TAP(RIGHT);
    CHECK(g.p.outfit[CAP]==1&&g.p.outfit[JACKET]==1);
    g.view_pose=0;SHOT("blue-cap");
    for(int i=0;i<4;i++){TAP(UP);}
    CHECK(g.row==HAIR);
    for(int i=0;i<4;i++){TAP(LOAD);}
    CHECK(g.view_pose==4);
    TAP(RIGHT);CHECK(g.p.outfit[HAIR]==2&&g.view_pose==0);
    for(int i=1;i<PARTS;i++)CHECK(!g.p.outfit[i]);
    TAP(DOWN);TAP(LEFT);TAP(UP);TAP(LEFT);
    CHECK(g.p.outfit[HAIR]==1&&g.p.outfit[CAP]==1&&g.p.outfit[JACKET]==1);
    TAP(RIGHT);CHECK(g.p.outfit[CAP]==3&&!g.p.outfit[JACKET]);
    if(owner_available()){
        TAP(SAVE);CHECK(g.p.outfit[HAIR]==2);TAP(RIGHT);TAP(RIGHT);CHECK(g.p.outfit[HAIR]==4&&!g.p.outfit[CAP]);
    }
    TAP(RUN);
    CHECK(!memcmp(g.p.outfit,editor_state.p.outfit,sizeof g.p.outfit));
    CHECK(!memcmp(g.p.bag,editor_state.p.bag,sizeof g.p.bag)&&g.p.opponent==editor_state.p.opponent);
    puts("PASS wardrobe / full outfit swap, preview reset, separate drafts and cancel");
    CHECK(g.page==NAME&&g.p.outfit[CAP]==0&&g.p.outfit[JACKET]==0);
    g=editor_state;d=studio;
    if(owner_available()){
        TAP(LEFT);TAP(LEFT);CHECK(g.p.outfit[0]==4);TAP(RIGHT);CHECK(g.p.outfit[0]==0);TAP(RIGHT);CHECK(g.p.outfit[0]==1);
    }
    TAP(UP);CHECK(g.row==PARTS);TAP(RIGHT);CHECK(g.p.opponent==10);TAP(LEFT);TAP(DOWN);
    CHECK(g.row==HAIR&&g.p.opponent==9);
    g=editor_state;d=studio;
    TAP(LEFT);CHECK(g.p.outfit[0]==0);
    TAP(PLAY);CHECK(g.page==DESK);SHOT("desk");
    Game at_desk=g;
    for(int i=0;i<3;i++){
        g=at_desk;
        for(int j=0;j<i;j++){TAP(RIGHT);}
        TAP(PLAY);TAP(PLAY);
        TAP(PLAY);CHECK(g.page==RIVAL);TAP(EXIT);
        CHECK(g.p.machine==i&&matrix[rigs[g.p.enemy].stat[5]][rigs[i].stat[5]]>10);
        TAP(PLAY);TAP(0);CHECK(g.page==FIGHT&&g.match.side[0].rig==i&&g.match.side[1].rig==g.p.enemy);
        CHECK(g.match.mode==FACE_OFF);TAP(PLAY);
        if(i==0){SHOT("mpc");}
        if(i==2){SHOT("ep");}
    }
    printf("PASS all three starter matchups and rival type advantage\n");
    g=at_desk;TAP(RIGHT);TAP(RIGHT);SHOT("desk-ep");TAP(PLAY);TAP(RUN);TAP(LEFT);TAP(PLAY);TAP(PLAY);
    CHECK(g.p.machine==1&&g.p.enemy==0);TAP(PLAY);
    CHECK(g.page==RIVAL);TAP(PLAY);TAP(RIGHT);TAP(PLAY);TAP(EXIT);CHECK(!strcmp(g.p.rival,"AB"));
    TAP(PLAY);CHECK(g.page==READY);
    TAP(0);CHECK(g.page==FIGHT&&g.match.mode==FACE_OFF);
    for(int i=0;i<26;i++){TAP(0);}SHOT("challenge");
    TAP(PLAY);CHECK(g.match.mode==COMMAND&&s->score==BATTLE_MUSIC);SHOT("battle");
    puts("PASS automatic Top Bill on battle commands");
    TAP(PLAY);TAP(DOWN);CHECK(g.match.mode==TRACK_LIST&&g.match.pos==2);SHOT("track-choice");
    TAP(PLAY);CHECK(g.match.mode==PERFORMING&&g.match.actor==0);
    for(int j=0;j<37;j++){TAP(0);}
    CHECK(g.match.side[1].shown>=g.match.side[1].hp);SHOT("action");
    for(int j=0;j<110;j++){TAP(0);}
    CHECK(g.match.mode==REPORT&&g.match.actor==0&&g.match.turn==1);SHOT("report");
    TAP(PLAY);CHECK(g.match.mode==PERFORMING&&g.match.actor==1);TAP(PLAY);TAP(PLAY);
    CHECK(g.match.mode==COMMAND&&g.match.turn==1);
    TAP(PLAY);CHECK(g.match.mode==TRACK_LIST&&g.match.pos==2);
    for(int n=0;n<400&&g.page==FIGHT;n++){
        if(g.match.mode==TRACK_LIST)g.match.pos=2;
        if(g.match.mode==FADE_OUT&&g.match.timer==g.match.duration-19){SHOT("knockout");}
        TAP(PLAY);
    }
    CHECK(s->length>0&&s->phrase);
    int peak=0;for(int j=0;j<s->length;j++)if(s->phrase[j]>peak)peak=s->phrase[j];
    CHECK(peak>1000);printf("PASS battle phrase peak %d\n",peak);
    printf("first result=%d level=%d hp=%d foe=%d\n",g.match.result,g.p.level,g.match.side[0].hp,g.match.side[1].hp);CHECK(g.page==RESULT&&g.match.result==1&&g.p.level==2);for(int j=0;j<68;j++){TAP(0);}SHOT("victory");
    printf("PASS rival battle and level up in %d turns\n",g.match.turn);
    TAP(PLAY);CHECK(g.page==WORDS&&g.line==5&&s->score==STORY_MUSIC);SHOT("studio-vee");
    TAP(PLAY);CHECK(g.page==EXPLORE);for(int j=0;j<50;j++){TAP(DOWN);}
    TAP(PLAY);CHECK(d.room==STREET);
    for(int j=0;j<1800&&a.y>501;j++){TAP(UP);}
    CHECK(entrance(&g)==WAX);TAP(PLAY);CHECK(d.room==WAX);
    printf("PASS studio to record store via the street\n");
    challenge(&g,1,2,"CHAMP",2,0,true);TAP(PLAY);SHOT("rear-mpc");g.match.pos=3;TAP(PLAY);
    CHECK(g.page==FIGHT&&g.match.official);
    g.match.pos=0;TAP(PLAY);g.match.pos=2;TAP(PLAY);
    CHECK(g.match.mode==4&&g.match.actor==1);
    challenge(&g,1,1,"CHAMP",2,0,true);
    TAP(PLAY);TAP(PLAY);g.match.pos=2;TAP(PLAY);
    CHECK(g.match.mode==4&&g.match.actor==0);
    challenge(&g,0,0,"RIVAL",1,0,false);TAP(PLAY);TAP(DOWN);TAP(RIGHT);TAP(PLAY);
    CHECK(g.match.mode==RETREAT_CHECK&&g.match.pos==1);TAP(RUN);CHECK(!g.match.turn);
    int drinks=g.p.juice;TAP(RIGHT);TAP(PLAY);TAP(PLAY);TAP(RUN);CHECK(!g.match.turn&&g.p.juice==drinks);
    g.match.side[0].hp=g.match.side[0].shown=7;TAP(PLAY);TAP(PLAY);
    CHECK(g.match.side[0].hp>7&&g.p.juice==drinks-1&&g.match.actor==0);g.p.juice=drinks;
    g.p.machines|=1;challenge(&g,0,0,"RIVAL",1,0,false);TAP(PLAY);TAP(DOWN);TAP(PLAY);TAP(LEFT);
    CHECK(g.match.gear_choice==0);SHOT("battle-gear");TAP(PLAY);
    CHECK(g.match.side[0].rig==0&&g.match.turn==1&&g.p.machine==1&&g.match.side[0].hp==41);
    TAP(PLAY);TAP(PLAY);CHECK(g.match.actor==1);g.p.machines=2;
    printf("PASS challenger, Hype, results, retained cursor, cancel, Juice and in-battle machine swap\n");
    switch_room(&d,HOME);d.inside.y=533;page(&g,EXPLORE);
    CHECK(store_game(&g));g.p.machine=0;CHECK(resume_game(&g)&&g.p.machine==1&&d.room==HOME);SHOT("home-rig");
    {
        Game prior=g;District room=d;Actor original=a;
        d.inside.x=438;d.inside.y=425;d.inside.dir=UP;g.p.bag[2]=1;
        TAP(PLAY);CHECK(g.page==LAB&&g.unpacked&&g.p.bag[2]==1);SHOT("home-studio");
        TAP(RUN);CHECK(g.page==EXPLORE&&g.unpacked);SHOT("table");
        TAP(PLAY);TAP(PLAY);CHECK(g.page==SEQUENCE);
        TAP(EXIT);CHECK(g.page==SEQUENCE);TAP(PLAY);
        CHECK(g.lab_cue_kind==2&&g.lab_cue_step==0&&g.lab_cue_lane==0);
        if(g.audio&&g.audio->device){CHECK(g.lab_wave[0]||g.lab_wave[1]||g.lab_wave[2]);}
        SHOT("practice-input-flash");
        TAP(LOAD);
        if(g.audio&&g.audio->device)CHECK(g.audition&&g.audio->bed[2].frames>0);
        int pattern[]={0x4141,0x1010,0x5555,0x0101,0x0040,0x0400,0x8010,0x2000};
        for(int row=0;row<8;row++){
            for(int i=0;i<16;i++){
                if((g.draft.row[row]^pattern[row])&(1<<i)){TAP(PLAY);}
                TAP(RIGHT);
            }
            TAP(DOWN);
        }
        TAP(RIGHT);g.notice=0;SHOT("beat-maker");
        if(getenv("FLIPWARS_PRACTICE_PREVIEW")){
            for(int i=0;i<24;i++){
                char name[48];snprintf(name,sizeof name,"practice-seq-%03d.bmp",i);
                game_draw(r,&g);CHECK(cap(r,data,name));SDL_Delay(65);TAP(0);
            }
        }
        if(g.audio&&g.audio->device){
            SDL_Delay(115);
            SDL_LockAudioDevice(g.audio->device);
            unsigned long long frames=g.audio->bed[2].nonzero;
            SDL_UnlockAudioDevice(g.audio->device);
            printf("studio loop nonzero=%llu\n",frames);CHECK(frames>0);
        }
        TAP(EXIT);
        CHECK(g.page==LAB&&g.p.songs[0].bpm==90&&g.p.songs[0].row[0]==pattern[0]&&!g.p.share);
        if(getenv("FLIPWARS_PRACTICE_PREVIEW")){
            TAP(LOAD);
            CHECK(g.lab_cue_kind==1);
            for(int i=0;i<24;i++){
                char name[48];snprintf(name,sizeof name,"practice-deck-%03d.bmp",i);
                game_draw(r,&g);CHECK(cap(r,data,name));SDL_Delay(65);TAP(0);
            }
        }
        TAP(DOWN);TAP(DOWN);TAP(PLAY);TAP(DOWN);SHOT("sharing");TAP(PLAY);
        CHECK(g.p.single==1&&g.p.share&&resume_game(&g)&&g.p.share);
        d.inside.dir=UP;TAP(PLAY);TAP(PLAY);TAP(PLAY);TAP(RUN);
        CHECK(g.p.share&&g.p.songs[0].row[0]==pattern[0]);TAP(PLAY);TAP(PLAY);TAP(EXIT);
        CHECK(!g.p.share&&g.p.single==1);
        TAP(DOWN);TAP(PLAY);CHECK(g.page==LESSON);SHOT("battle-practice");
        int xp=g.p.xp,lv=g.p.level;
        TAP(LOAD);CHECK(g.lab_cue_kind==1&&g.p.xp==xp&&!g.p.lessons);
        SHOT("practice-waveform");
        TAP(PLAY);CHECK(g.p.xp==xp&&!g.p.lessons);
        for(int i=0;i<4;i++){
            int choices[4],key;const char *prompt;lesson_text(&g,&prompt,choices,&key);
            for(int j=0;j<key;j++){TAP(DOWN);}
            TAP(PLAY);
        }
        CHECK(g.p.lessons==15&&g.p.level==lv+1&&g.p.xp==xp);
        while(g.page==LEARN){TAP(RUN);}
        if(g.page==EXPLORE){TAP(PLAY);}else{TAP(RUN);}
        CHECK(g.page==LAB);g.row=3;int cash=g.p.cash;TAP(PLAY);
        CHECK(!g.p.bag[2]&&g.p.cash>cash);TAP(DOWN);TAP(PLAY);CHECK(!g.unpacked&&g.page==EXPLORE);
        CHECK(resume_game(&g)&&g.p.level==lv+1&&!g.p.share&&g.p.songs[0].bpm==90);
        g=prior;d=room;a=original;CHECK(store_game(&g));
        puts("PASS home studio, loop edit, private save, opt-in, edit revocation, practice level and sell");
    }
    {
        District before=d;Game state=g;
        for(int room=DELI;room<=WAX;room++){
            switch_room(&d,room);
            for(int step=0;step<58;step++){TAP(UP|RUN);CHECK(room_floor(room,d.inside.x,d.inside.y));}
            CHECK(d.inside.y>=402&&d.inside.y<408);
            if(room==WAX){SHOT("counter-fit");}
            if(room==HOME){SHOT("desk-fit");}
            for(int step=0;step<60;step++){TAP(DOWN|RUN);CHECK(room_floor(room,d.inside.x,d.inside.y));}
            CHECK(entrance(&g)<0);
        }
        CHECK(!room_floor(HOME,90,420)&&!room_floor(HOME,887,555));
        CHECK(!room_floor(STUDIO,752,416)&&!room_floor(WAX,255,432));
        switch_room(&d,WAX);d.inside.x=219;d.inside.y=385;
        CHECK(store_game(&g)&&resume_game(&g)&&d.room==WAX);
        CHECK(room_floor(WAX,d.inside.x,d.inside.y));
        g=state;d=before;CHECK(store_game(&g));
        printf("PASS room furniture, aisle clearance, doors and earlier save placement\n");
    }
    switch_room(&d,WAX);SHOT("records");
    CHECK(!g.p.bike&&g.p.job);
    for(int n=0;n<45;n++){TAP(UP);}TAP(PLAY);CHECK(g.p.bike&&g.page==WORDS);SHOT("june");
    TAP(PLAY);TAP(PLAY);CHECK(g.page==EXPLORE);TAP(PLAY);CHECK(g.page==COUNTER);TAP(DOWN);TAP(DOWN);TAP(PLAY);CHECK(g.page==SHOP);
    SHOT("needle-drop");TAP(PLAY);CHECK(g.p.gear==1);TAP(RUN);
    {
        District temp=d;Game shop=g;
        d.inside.x=452;d.inside.y=449;d.inside.dir=LEFT;d.inside.walk=0;SHOT("aisle-fit");TAP(PLAY);CHECK(g.page==CONVERSE&&!strcmp(g.talker,"DEZ"));TAP(PLAY);
        for(int j=0;j<18;j++){TAP(LEFT);}CHECK(d.inside.x>=430);
        switch_room(&d,DELI);d.inside.x=370;d.inside.y=436;d.inside.dir=LEFT;
        TAP(PLAY);CHECK(g.page==CONVERSE&&!strcmp(g.talker,"TAM"));TAP(PLAY);
        d.inside.x=755;d.inside.y=481;d.inside.dir=UP;g.notice=0;
        SHOT("clerk");TAP(PLAY);CHECK(g.page==COUNTER);SHOT("counter");TAP(PLAY);CHECK(g.page==SUPPLIES);SHOT("bodega-menu");
        int cash=g.p.cash;TAP(PLAY);
        CHECK(g.p.juice==shop.p.juice+1&&g.p.cash==cash-items[0].price);
        g.p.cash=0;TAP(PLAY);CHECK(g.p.juice==shop.p.juice+1&&!g.p.cash);TAP(RUN);TAP(RUN);
        g.p.bag[6]=1;TAP(PLAY);CHECK(g.p.extra&&g.p.bag[6]==0&&g.page==LEARN);
        TAP(RUN);TAP(PLAY);CHECK(g.page==COUNTER);TAP(RUN);
        g=shop;d=temp;
    }
    for(int n=0;n<47;n++){TAP(DOWN);}TAP(PLAY);CHECK(d.room==STREET);
    TAP(EXIT);TAP(DOWN);TAP(DOWN);TAP(PLAY);CHECK(g.page==PACK);SHOT("bike-bag");
    TAP(PLAY);CHECK(g.p.riding);int x=a.x;TAP(LEFT);CHECK(a.x==x-12);
    TAP(LEFT|RUN);SHOT("riding");CHECK(store_game(&g));g.p.bike=0;
    CHECK(resume_game(&g)&&g.p.bike&&g.p.riding&&g.p.gear==1);
    {
        Game on_route=g;Actor street=a;District block=d;
        for(int dir=LEFT;dir<=DOWN;dir*=2){
            arrive(&g,0,1280,656);g.p.riding=1;g.notice=0;g.distance_left=500;
            TAP(dir|RUN);CHECK(g.spin&&d.inside.dir==dir);
            if(dir==LEFT){SHOT("wheelie-left");}
            if(dir==RIGHT){SHOT("wheelie-right");}
            if(dir==UP){SHOT("wheelie-up");}
            if(dir==DOWN){SHOT("wheelie-down");}
            TAP(dir);CHECK(!g.spin);TAP(RUN);CHECK(!g.spin);
        }
        puts("PASS four wheelies and release");
        for(int mode=0;mode<2;mode++){
            g=on_route;d=block;g.p.riding=mode;g.rest_steps=999;
            a=(Actor){.x=1130,.y=532,.dir=RIGHT};follow_actor(&a);
            for(int j=0;j<12;j++){TAP(RIGHT);}
            CHECK(d.room==STREET);
            for(int j=0;j<14;j++){TAP(UP);}
            CHECK(d.room==STREET);
            a=(Actor){.x=1212,.y=650,.dir=RIGHT};follow_actor(&a);
            for(int j=0;j<50&&d.room==STREET;j++){TAP(RIGHT);}
            CHECK(d.room==PLAZA&&g.p.station==0&&g.p.riding==mode);
            g=on_route;d=block;g.p.riding=mode;g.rest_steps=999;
            a=(Actor){.x=1016,.y=534,.dir=UP};follow_actor(&a);
            if(mode){SHOT("crossroads-signs");}
            for(int j=0;j<50&&d.room==STREET;j++){TAP(UP);}
            CHECK(d.room==UPTOWN&&g.p.riding==mode);
            g.rest_steps=10; // Keep the saved grace value in the normal supported range.
            for(int j=0;j<17;j++){TAP(UP);}
            CHECK(store_game(&g)&&resume_game(&g)&&d.room==UPTOWN&&g.p.riding==mode);
            if(mode){SHOT("uptown");}
            for(int j=0;j<80&&d.room==UPTOWN;j++){TAP(DOWN);}
            CHECK(d.room==STREET&&clear_at(g.map,a.x,a.y));
            // The old upper-left shortcut is gone. Follow the westbound sidewalk.
            for(int j=0;j<10;j++){TAP(LEFT);}
            CHECK(d.room==STREET);
            a=(Actor){.x=510,.y=638,.dir=LEFT};follow_actor(&a);
            for(int j=0;j<140&&d.room==STREET;j++){TAP(LEFT);}
            CHECK(d.room==WEST_MARKET&&g.p.riding==mode);
            CHECK(store_game(&g)&&resume_game(&g)&&d.room==WEST_MARKET&&g.p.riding==mode);
            HORIZONTAL(960);
            if(mode){SHOT("west-market");}
            HORIZONTAL(1076);VERTICAL(470);d.inside.dir=UP;int old=g.p.bag[2];TAP(PLAY);TAP(PLAY);
            CHECK(g.p.bag[2]==old+1);
            VERTICAL(638);
            for(int j=0;j<280&&d.room==WEST_MARKET;j++){TAP(LEFT);}
            CHECK(d.room==UPTOWN);
            for(int j=0;j<510&&d.room==UPTOWN;j++){TAP(RIGHT);}
            CHECK(d.room==PLAZA&&g.p.station==0&&g.p.riding==mode);
            for(int j=0;j<6&&d.room==PLAZA;j++){TAP(LEFT);}
            CHECK(d.room==STREET&&clear_at(g.map,a.x,a.y));
        }
        for(int y=WEST_Y0;y<=WEST_Y1;y++){
            g=on_route;d=block;
            int x=y<566?1010:620;
            while(x>0&&!clear_at(g.map,x,y))x--;
            if(!x)continue;
            while(clear_at(g.map,x-1,y))x--;
            a=(Actor){.x=x,.y=y,.dir=LEFT};
            CHECK(block_exit(&g,LEFT)&&d.room==WEST_MARKET);
            if(y==708){
                for(int j=0;j<12&&d.room==WEST_MARKET;j++){TAP(RIGHT);}
                CHECK(d.room==STREET&&clear_at(g.map,a.x,a.y)&&a.y<625);
            }
        }
        puts("PASS marked Crossroads exits on foot and bike; tracks-side curb stays local");
        puts("PASS westbound road edges and protected sidewalk return");
        for(int n=0;n<8;n++){
            g=on_route;d=block;a=street;
            arrive(&g,n,334,737);d.inside.dir=DOWN;
            CHECK(city_ground(n,334,737)&&city_neighbor(&g)==1);
            TAP(PLAY);CHECK(g.page==CONVERSE&&g.talker&&g.speech);
            int t=g.tick;TAP(LEFT);CHECK(g.tick==t);
            TAP(RUN);d.inside.dir=UP;TAP(PLAY);CHECK(g.page==EXPLORE);
            Actor walker=city_walker(n,0,g.tick+1);
            d.inside.x=walker.x;d.inside.y=615;
            TAP(PLAY);CHECK(g.page==CONVERSE&&g.speaker==0);
            if(!n){SHOT("city-talk");}
            TAP(PLAY);CHECK(g.page==EXPLORE);
        }
        puts("PASS local tips and facing checks in all eight cities");
        g=on_route;d=block;a=street;
        g.p.cash=241;g.p.riding=0;g.speed=1;
        arrive(&g,0,470,1150);d.inside.dir=DOWN;TAP(PLAY);CHECK(g.page==CHECK_IN);TAP(PLAY);
        CHECK(g.p.studio==2);
        d.inside.x=1280;d.inside.dir=UP;TAP(PLAY);CHECK(g.page==EXPLORE);
        d.inside.dir=DOWN;TAP(PLAY);CHECK(g.page==MEET);
        CHECK(!game_tick(&g,PLAY,PLAY)&&g.page==MEET&&letters(&g)>=192);
        for(int i=0;i<30;i++)CHECK(!game_tick(&g,0,PLAY)&&g.page==MEET);
        SHOT("offer");TAP(RIGHT);TAP(PLAY);CHECK(g.page==CONVERSE&&g.p.meetings[48]==DECLINED);
        TAP(PLAY);CHECK(g.page==EXPLORE);TAP(PLAY);CHECK(g.page==MEET&&strstr(g.speech,"came back"));
        TAP(PLAY);CHECK(g.page==FIGHT&&!g.unsaved);
        int xp=g.p.xp,rep=g.p.rep;unsigned tracks_before=g.p.known;
        g.match.side[0].hp=g.match.side[0].shown=0;g.match.mode=REPORT;
        TAP(PLAY);CHECK(g.match.mode==FADE_OUT&&!g.unsaved&&g.p.cash==121);
        CHECK(resume_game(&g)&&g.p.studio==2&&d.room==PLAZA&&d.inside.x==470);
        CHECK(g.p.xp==xp&&g.p.rep==rep&&g.p.known==tracks_before&&g.p.cash==121&&g.p.meetings[48]==LOST);
        CHECK(resume_game(&g)&&g.p.cash==121);
        d.inside.x=1280;d.inside.dir=DOWN;TAP(PLAY);CHECK(g.page==MEET&&strstr(g.speech,"another round"));
        TAP(PLAY);g.match.side[1].hp=g.match.side[1].shown=0;g.match.mode=REPORT;TAP(PLAY);
        CHECK(g.match.mode==FADE_OUT&&g.p.cash>121&&!g.unsaved);int prize=g.p.cash;
        CHECK(resume_game(&g)&&g.p.cash==prize&&g.p.meetings[48]==BEATEN);
        d.inside.dir=DOWN;TAP(PLAY);CHECK(g.page==MEET&&strstr(g.speech,"practice"));
        TAP(PLAY);CHECK(g.practice);g.match.side[1].hp=g.match.side[1].shown=0;g.match.mode=REPORT;TAP(PLAY);
        CHECK(g.p.cash==prize&&resume_game(&g)&&g.p.cash==prize);
        puts("PASS talk, decline, talk, loss, reload during fade, retry, win, return, practice with no repeat prize");
        switch_room(&d,DELI);d.inside.x=790;d.inside.y=471;
        TAP(PLAY);TAP(PLAY);TAP(RIGHT);int cans=g.p.juice;TAP(PLAY);CHECK(g.p.juice==cans+2&&g.p.cash==prize-50);
        TAP(RUN);TAP(DOWN);TAP(PLAY);TAP(RIGHT);TAP(PLAY);
        CHECK(g.p.juice==cans&&g.p.cash==prize-26);TAP(RUN);TAP(RUN);
        *amount(&g.p,PASS)=1;page(&g,POUCH);g.row=4;TAP(PLAY);CHECK(g.p.pass==50);
        arrive(&g,0,400,656);g.distance_left=0;g.rest_steps=0;g.p.riding=0;
        for(int i=0;i<400;i++){TAP(RIGHT);}CHECK(g.p.pass==0&&g.page==EXPLORE);
        for(int i=0;i<400;i++){d.inside.y=723;TAP(LEFT);}CHECK(g.page==EXPLORE);
        g.flip=23;g.rare=1;
        challenge(&g,7,3,"SOLAR",2,0,false);TAP(PLAY);
        g.match.mode=BATTLE_BAG;g.match.pos=RESET_TAPE;
        *amount(&g.p,RESET_TAPE)=1;TAP(PLAY);CHECK(!g.match.turn&&*amount(&g.p,RESET_TAPE)==1);
        g.match.side[0].echo=2;TAP(PLAY);CHECK(g.match.turn==1&&!g.match.side[0].echo&&!*amount(&g.p,RESET_TAPE));
        TAP(PLAY);TAP(PLAY);CHECK(g.match.actor==1);
        for(int test=0;test<2;test++){
            challenge(&g,7,3,"SOLAR",2,0,false);
            g.match.mode=BATTLE_BAG;g.match.message[0]=0;g.match.pos=BLANK;
            g.match.rng=test?42:13;
            while(1){Duel copy=g.match;roll(&copy,3);if((roll(&copy,100)<24)==test)break;g.match.rng++;}
            SHOT("record-flip");TAP(PLAY);CHECK(g.match.turn==1&&*amount(&g.p,BLANK)==1-test);
            CHECK(!!(g.p.known&(1u<<23))==test);
        }
        challenge(&g,7,3,"SOLAR",2,0,false);
        g.match.mode=BATTLE_BAG;g.match.pos=BATTERIES;
        *amount(&g.p,BATTERIES)=1;g.match.side[0].left[2]=0;TAP(RIGHT);TAP(RIGHT);TAP(PLAY);
        CHECK(g.match.side[0].left[2]==tracks[g.p.kit[2]].limit&&!*amount(&g.p,BATTERIES));
        *amount(&g.p,TOKEN)=1;page(&g,POUCH);g.row=5;TAP(PLAY);CHECK(g.page==RECOVERY&&g.p.station==0&&d.inside.x==470&&!*amount(&g.p,TOKEN));
        puts("PASS bulk buy and sell, 50 quiet steps, safe sidewalk, reset tape, batteries, bus token and rare flip recording");
        g=on_route;a=street;d=block;CHECK(store_game(&g));
        for(int mode=0;mode<2;mode++){
            arrive(&g,0,500,ROUTE_Y);g.p.riding=mode;g.rest_steps=0;
            g.distance_left=0;g.encounter_seed=14;g.p.steps=0;g.notice=0;
            TAP(PLAY);CHECK(g.page==EXPLORE&&!g.notice);
            for(int k=0;k<60;k++){TAP(0);}
            CHECK(g.distance_left==0);
            for(int j=0;j<230&&g.page==EXPLORE;j++){TAP(RIGHT);}
            CHECK(g.page==CALL_OUT&&g.rest_steps>0);
            for(int j=0;j<25;j++){TAP(0);}
            if(!mode){TAP(PLAY);CHECK(g.page==FIGHT);TAP(PLAY);g.match.pos=3;TAP(PLAY);TAP(LEFT);TAP(PLAY);CHECK(g.page==RESULT);TAP(PLAY);CHECK(g.page==EXPLORE);continue;}
            SHOT("street-duel");TAP(PLAY);CHECK(g.page==FIGHT&&g.match.kind==7);
            CHECK(g.match.side[0].max>artist(g.p.name,g.p.machine,g.p.level,g.p.gear).max);
            int medals=g.p.medals,cash=g.p.cash;
            g.match.side[0].hp=g.match.side[0].shown=0;g.match.mode=REPORT;g.match.timer=g.match.duration=1;
            TAP(0);CHECK(g.match.mode==FADE_OUT);for(int j=1;j<g.match.duration;j++){TAP(RUN);}
            TAP(PLAY);CHECK(g.page==RESULT&&g.match.result<0);TAP(RUN);CHECK(g.page==RESULT);SHOT("loss");TAP(PLAY);
            CHECK(g.page==RECOVERY&&d.room==HOME&&!g.p.riding&&g.p.bike&&g.p.hp==story_artist(g.p.name,g.p.machine,g.p.level,g.p.gear).max);
            CHECK(g.p.medals==medals&&g.p.cash==cash-cash/2);
            for(int j=0;j<35;j++){TAP(0);}
            SHOT("restored");TAP(PLAY);CHECK(g.page==EXPLORE);
        }
        g=on_route;a=street;d=block;
        puts("PASS on-foot and bike encounters, empty A, pass, Story bonus and knockout recovery");
        puts("PASS west and north, both directions on foot and bike, reload and first city");
    }
    TAP(EXIT);TAP(DOWN);TAP(DOWN);TAP(PLAY);TAP(PLAY);CHECK(!g.p.riding);
    unlock(&g,4);learn_next(&g);CHECK(g.page==LEARN);
    TAP(LEFT);CHECK(g.page==LEARN&&!g.row);TAP(RIGHT);CHECK(!g.row);
    TAP(DOWN);CHECK(g.row==1);TAP(UP);CHECK(!g.row);
    TAP(RUN);CHECK(g.p.kit[0]==0);
    g.selected=4;page(&g,LEARN);TAP(PLAY);CHECK(g.p.kit[0]==4);
    page(&g,LIBRARY);g.row=5;TAP(LOAD);CHECK(g.page==EXPLORE&&(g.p.flags&1));
    page(&g,CHANGE);TAP(RIGHT);TAP(RIGHT);TAP(DOWN);TAP(DOWN);TAP(DOWN);TAP(RIGHT);
    CHECK(g.p.outfit[0]==2&&g.p.outfit[3]==1);SHOT("clothes");TAP(PLAY);
    {
        Game prev=g;District original=d;
        CHECK(fitting_options(&g.p,JACKET)==2&&fitting_options(&g.p,PACK_COLOR)==1);
        page(&g,PACK);TAP(DOWN);TAP(PLAY);CHECK(g.page==CHANGE);
        TAP(UP);TAP(RIGHT);CHECK(g.notice&&!g.p.outfit[PACK_COLOR]);
        TAP(DOWN);TAP(LEFT);TAP(RUN);CHECK(g.page==PACK&&g.row==1&&g.p.outfit[HAIR]==2);
        page(&g,PROFILE);TAP(PLAY);TAP(DOWN);TAP(RIGHT);TAP(RUN);
        CHECK(g.page==PROFILE&&!g.p.outfit[CAP]);
        g.p.cash=105;d.room=DELI;page(&g,SHOP);TAP(DOWN);TAP(DOWN);TAP(PLAY);
        CHECK(g.p.cash==45&&g.p.bag[5]);TAP(PLAY);CHECK(g.p.cash==45);
        TAP(DOWN);TAP(PLAY);CHECK(!g.p.cash&&g.p.bag[7]);
        TAP(PLAY);CHECK(g.p.bag[7]==1&&g.p.cash==0);TAP(RUN);d=original;
        page(&g,CHANGE);
        for(int j=1;j<PARTS;j++){
            TAP(DOWN);CHECK(fitting_options(&g.p,j)==4);
            int n=(int[]){2,1,3,1,1,1,3,0,2,3,1,3}[j];
            for(int z=0;z<4&&g.p.outfit[j]!=n;z++){TAP(RIGHT);}
            CHECK(g.p.outfit[j]==n);
        }
        CHECK(g.view_pose==2);SHOT("fitted-back");TAP(LOAD);SHOT("fitted-stage");
        TAP(LOAD);SHOT("fitted-bike");TAP(LOAD);SHOT("fitted-front");TAP(PLAY);
        int outfit[PARTS];memcpy(outfit,g.p.outfit,sizeof outfit);
        CHECK(store_game(&g));memset(g.p.outfit,0,sizeof outfit);
        // Start from the title with no active career. Keep Story and the
        // temporary level-10 producer independent, including on reconnect.
        {
            Game story=g;
            Actor local=a;District block=d;
            g.a=&local;g.d=&block;g.audio=NULL;
            page(&g,TITLE);TAP(DOWN);TAP(PLAY);
            CHECK(g.page==LINK_ROOM&&g.online_saved&&!memcmp(g.online_outfit,outfit,sizeof outfit));
            SHOT("online-look");
            g.link.step=LINK_ERROR;TAP(PLAY);
            CHECK(g.link.step==LINK_RIG&&!memcmp(g.online_outfit,outfit,sizeof outfit));
            CHECK(online_look_test(r,&g));
            CHECK(!memcmp(&story.p,&g.p,sizeof g.p));
            g=story;
            puts("PASS online saved look, both seats, all six plaza positions and sampler reset");
        }
        CHECK(resume_game(&g)&&!memcmp(outfit,g.p.outfit,sizeof outfit)&&g.p.bag[5]&&g.p.bag[7]);
        g=prev;d=original;CHECK(store_game(&g));
        puts("PASS clothing purchase, locked backpack, cancellation, 5 views, equip and outfit reload");
    }
    printf("PASS delivery, shop upgrade, ride, wheelie, save, dismount, equip and wardrobe\n");
    printf("PASS title, character, names, apartment, studio, starter, counterpick and career save\n");
    g.speed=2;g.audio=NULL;
    TAP(EXIT);TAP(DOWN);TAP(PLAY);CHECK(g.page==TOUR);
    SHOT("circuit");TAP(UP);TAP(UP);TAP(PLAY);CHECK(g.page==TOUR);TAP(DOWN);TAP(DOWN);
    TAP(PLAY);CHECK(g.page==TOUR);TAP(RUN);
    // Begin the eight-city walkthrough at the signed edge. The curb approach
    // itself was driven on foot and bike earlier in this replay.
    int east_edge=1212;while(clear_at(g.map,east_edge+1,650))east_edge++;
    a=(Actor){.x=east_edge,.y=650,.dir=RIGHT};follow_actor(&a);TAP(RIGHT);
    CHECK(d.room==PLAZA&&!g.p.station);
    for(int j=0;j<126;j++){TAP(RIGHT);}
    CHECK(d.inside.x==508);SHOT("route");
    for(int j=0;j<124;j++){TAP(DOWN);}
    CHECK(d.inside.y>1054);SHOT("bank");TAP(PLAY);CHECK(g.page==CHECK_IN);TAP(DOWN);TAP(PLAY);CHECK(g.page==WORDS&&g.line==36);TAP(PLAY);
    for(int j=0;j<193;j++){TAP(RIGHT);}
    d.inside.dir=DOWN;TAP(PLAY);CHECK(g.page==MEET&&g.from==6);TAP(RUN);CHECK(g.page==CONVERSE);TAP(PLAY);
    for(int j=0;j<192;j++){TAP(RIGHT);}
    d.inside.dir=DOWN;int samples=g.p.bag[2];TAP(PLAY);TAP(PLAY);CHECK(g.p.bag[2]==samples+2);
    for(int j=0;j<124;j++){TAP(UP);}
    for(int j=0;j<144;j++){TAP(RIGHT);}
    CHECK(!g.p.station&&d.inside.x>=2555);
    for(int j=0;j<342;j++){TAP(LEFT);}
    g.notice=0;
    printf("PASS first route, locked crossing, mentor, sample cache and street set\n");
    int attempts=0;
    for(int venue=0;venue<=8;venue++){
        CHECK(g.page==EXPLORE&&g.p.station==venue);
        if(venue<8){
            CHECK(d.room==PLAZA);
            if(venue==3){
                HORIZONTAL(footbridge(venue,0));VERTICAL(1150);
                HORIZONTAL(footbridge(venue,1));VERTICAL(ROUTE_Y);
            }
            HORIZONTAL(city_door(venue));
            CHECK(abs(d.inside.x-city_door(venue))<12);
            if(!venue){SHOT("rail-yard");}
            if(venue==2){SHOT("lantern");}
            if(venue==4){SHOT("quay");}
            if(venue==5){SHOT("park");}
            if(venue==7){SHOT("neon");}
            if(venue==4||venue==6||venue==7){
                VERTICAL(505);TAP(PLAY);CHECK(g.page==WORDS);TAP(PLAY);
                VERTICAL(ROUTE_Y);HORIZONTAL(footbridge(venue,venue==7?0:1));VERTICAL(1150);
                HORIZONTAL(venue==4?2080:venue==6?1280:470);
                if(venue==6)d.inside.dir=DOWN;
                d.inside.dir=DOWN;TAP(PLAY);
                if(venue==6){
                    CHECK(g.page==MEET);TAP(PLAY);CHECK(g.page==FIGHT);
                    CHECK(play_set(&g));CHECK(g.page==WORDS&&(g.p.flags&CLEAN_CUT));
                }else CHECK(g.page==WORDS);
                TAP(PLAY);while(g.page==LEARN){TAP(RUN);}
                CHECK(g.page==EXPLORE);
                HORIZONTAL(footbridge(venue,venue==7?0:1));VERTICAL(ROUTE_Y);
                HORIZONTAL(city_door(venue));
            }
            for(int i=0;i<70;i++){TAP(UP);}
        }else CHECK(d.room==STREET);
        TAP(PLAY);CHECK(d.room==CLUB);
        if(!venue){SHOT("crowd");}
        if(venue==1){SHOT("low-line-fit");}
        if(venue==2){SHOT("second-spin-fit");}
        if(venue==3){SHOT("afterimage-fit");}
        if(venue==4){SHOT("wave-deck-fit");}
        if(venue==6){SHOT("kiln-fit");}
        if(venue==7){SHOT("grand-arc-fit");}
        if(venue==5){SHOT("court");}
        if(venue==8){SHOT("porch");}
        for(int set=0;set<32&&(venue<8?g.p.medals==venue:!g.p.champion);set++){
            for(int i=0;i<80;i++){TAP(UP);}
            CHECK(d.inside.y>=FRONT_ROW);
            if(venue<8&&!(g.p.resident&(1<<venue)))CHECK(d.inside.y>=RESIDENT_ROW);
            if(!venue&&!set){SHOT("resident-fit");}
            if(venue==5&&d.inside.y<=FRONT_ROW+16){SHOT("stage-fit");}
            if(g.page!=MEET){TAP(PLAY);}CHECK(g.page==MEET);TAP(PLAY);CHECK(g.page==FIGHT);
            if(g.match.kind==1||g.match.kind==3){
                Producer *act=&g.match.side[1];
                Producer full=artist(act->name,act->rig,act->level,0);
                CHECK(act->max<full.max&&act->style<full.style&&act->creative<full.creative);
            }
            if(g.match.kind==2){
                if(venue==0){SHOT("nia");}
                if(venue==1){SHOT("finn");}
                if(venue==2){SHOT("mira");}
                if(venue==4){SHOT("rohan");}
                if(venue==5){SHOT("rose");}
                if(venue==7){SHOT("jin");}
            }
            if(g.match.kind==4&&g.p.elite==3){SHOT("vale");}
            attempts++;
            CHECK(play_set(&g));
            if(g.page==BADGE_WIN){
                CHECK(g.match.kind==2&&g.match.result==1&&venue<8&&g.p.medals==venue+1);
                if(!venue){SHOT("badge-royal");}
                if(venue==7){SHOT("badge-velvet");}
                TAP(PLAY);CHECK(g.page==CHAPTER);
            }else CHECK(g.match.kind!=2||g.match.result!=1);
            if(g.page==CHAPTER){TAP(PLAY);if(!venue){SHOT("call");}TAP(PLAY);}
            if(g.page==FINALE){SHOT("champion");for(int i=0;i<5;i++){TAP(PLAY);}}
            while(g.page==LEARN){
                if(!venue){SHOT("compare");}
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
        if(venue<8){
            for(int i=0;i<126;i++){TAP(DOWN);}
            TAP(PLAY);CHECK(d.room==PLAZA);
            for(int i=0;i<32;i++){TAP(DOWN);}
            if(!(venue%2)){
                TAP(EXIT);TAP(DOWN);TAP(DOWN);TAP(PLAY);CHECK(g.page==PACK);
                TAP(PLAY);CHECK(g.p.riding);
            }
            if(venue==1){
                HORIZONTAL(footbridge(venue,0));VERTICAL(1150);
                HORIZONTAL(footbridge(venue,1));VERTICAL(ROUTE_Y);
            }
            for(int j=0;j<650&&d.room==PLAZA;j++){TAP(RIGHT);}
            CHECK(run_passage(&g,r,data,cap));
            CHECK(g.p.station==venue+1);
            if(!venue){SHOT("east");CHECK(g.p.riding&&store_game(&g)&&resume_game(&g)&&g.p.riding);}
        }else{TAP(EXIT);TAP(DOWN);TAP(DOWN);TAP(DOWN);TAP(PLAY);CHECK(g.page==TOUR);}
    }
    CHECK(g.p.elite==4&&g.p.medals==8&&g.p.resident==255);
    for(int i=0;i<8;i++)CHECK(g.p.cuts[i]==7&&g.p.contests[i]==BEATEN&&g.p.contests[i+8]==BEATEN);
    CHECK(town_test(&g,r,data,cap));
    {
        Game origin=g;District copy=d;Actor hero=a;
        CHECK(album_test(&g,r,data,cap));
        g=origin;d=copy;a=hero;
        CHECK(store_game(&g));
    }
    puts("PASS eight Lost Lines, 16 samples, 8 mixes, 16 required sets, repeat protection and route saves");
    {
        Game saved=g;
        TAP(EXIT);CHECK(g.page==EXPLORE);g.menu=(Menu){0};TAP(EXIT);
        for(int i=0;i<BADGES;i++){TAP(DOWN);}
        TAP(PLAY);CHECK(g.page==BADGE_CASE&&g.row==7);SHOT("badges");
        TAP(DOWN);CHECK(g.row==3);TAP(PLAY);CHECK(g.sub);SHOT("badge-info");
        TAP(RUN);TAP(RUN);CHECK(g.menu.active&&g.menu.row==BADGES);
        TAP(PLAY);TAP(EXIT);CHECK(!g.menu.active&&g.page==EXPLORE);
        g.p.station=0;g.match.kind=2;g.new_medal=false;
        int cash=g.p.cash;tour_reward(&g);CHECK(g.p.medals==8&&g.p.cash==cash&&!g.new_medal);
        g=saved;
        puts("PASS eight leader badges, case, details, rematch protection and return to menu");
    }
    CHECK((g.p.flags&CONTRACT)&&(g.p.flags&CLEAN_CUT)&&(g.p.flags&(FOUND<<4)));
    printf("PASS eight connected cities, two detours, ferry reel, Soot, contract and return home\n");
    for(int i=0;i<4;i++){TAP(UP);}
    TAP(PLAY);CHECK(d.room==PLAZA&&g.p.station==4);
    for(int i=0;i<192;i++){TAP(LEFT);}for(int i=0;i<40;i++){TAP(UP);}
    TAP(PLAY);CHECK(g.page==MEET&&g.from==5);
    TAP(PLAY);CHECK(g.page==FIGHT&&g.match.kind==5);
    CHECK(resume_game(&g)&&g.p.champion&&g.p.medals==8&&g.p.station==4);
    CHECK(g.p.medals==8);
    printf("PASS champion save and hidden producer encounter\n");
    int money=g.p.cash,rank=g.p.level,tier=g.p.gear;
    arrive(&g,0,2048,480);
    TAP(PLAY);CHECK(g.page==MARKET);TAP(LEFT);SHOT("exchange");TAP(PLAY);
    CHECK(g.p.machine==0&&g.p.cash==money-rigs[0].price&&g.p.gear==tier&&g.p.level==rank);
    CHECK(store_game(&g)&&resume_game(&g));d.inside.dir=DOWN;TAP(PLAY);CHECK(g.page==EXPLORE);d.inside.dir=UP;TAP(PLAY);TAP(RIGHT);TAP(PLAY);
    CHECK(g.p.machine==1&&g.p.cash==money-rigs[0].price);
    g.p.station=2;TAP(PLAY);CHECK(g.page==SHOP);SHOT("threads");TAP(PLAY);TAP(RUN);CHECK(g.p.bag[5]);
    d.inside.x=512;TAP(PLAY);CHECK(g.page==CHANGE&&g.sub);SHOT("barber");TAP(LEFT);TAP(PLAY);CHECK(g.p.outfit[0]==1);
    CHECK(g.page==EXPLORE&&!g.sub);
    arrive(&g,5,1280,480);TAP(PLAY);CHECK(g.page==CHANGE&&g.sub);TAP(RUN);
    CHECK(g.page==EXPLORE&&!g.sub);
    printf("PASS shop crew, trade, insufficient cash and two barbershop locations\n");
    printf("PASS exchange, ownership reload, free re-equip, clothing and barber\n");
    TAP(EXIT);TAP(UP);TAP(UP);CHECK(g.menu.row==NEW_STORY);SHOT("new-menu");
    TAP(PLAY);CHECK(g.menu.detail&&g.menu.choice==1);TAP(PLAY);CHECK(g.p.champion&&g.menu.active);
    TAP(PLAY);TAP(LEFT);TAP(PLAY);CHECK(g.page==PROLOGUE&&g.p.champion);
    TAP(RUN);CHECK(g.page==EXPLORE&&g.p.champion);
    TAP(EXIT);CHECK(g.menu.row==NEW_STORY);
    TAP(PLAY);TAP(LEFT);TAP(PLAY);CHECK(g.page==PROLOGUE);TAP(PLAY);
    CHECK(g.page==EXPLORE&&d.room==HOME&&!g.menu.active&&!g.p.name[0]);
    CHECK(g.p.level==1&&g.p.machine==-1&&!g.p.bike&&!g.p.medals&&!g.p.won&&!g.p.champion);
    TAP(EXIT);for(int j=0;j<BADGES;j++){TAP(DOWN);}TAP(PLAY);
    CHECK(g.page==BADGE_CASE&&!g.row&&!g.p.medals);SHOT("badges-empty");
    TAP(PLAY);CHECK(g.sub&&!g.p.medals);TAP(EXIT);CHECK(g.page==EXPLORE&&!g.menu.active);
    CHECK(g.page==EXPLORE&&d.room==HOME&&g.p.level==1);
    CHECK(resume_game(&g)&&g.p.champion&&g.p.medals==8);
    spawn(&a,m);CHECK(open_district(&d,"content/people.tbl"));
    CHECK(game_open(&g,&a,&d,m,NULL,data)&&g.saved);
    CHECK(g.page==TITLE&&g.row==0&&d.room==STREET&&!g.p.name[0]);
    TAP(0);SHOT("title-saved");TAP(PLAY);CHECK(g.page==STORY_MENU&&g.row==0);TAP(PLAY);CHECK(g.page==PROLOGUE);SHOT("opening-saved");
    TAP(RUN);CHECK(g.page==STORY_MENU&&g.row==0);
    TAP(DOWN);TAP(PLAY);CHECK(g.p.champion&&g.p.medals==8);
    printf("PASS Story Mode defaults to Start New Game, waits, opens Vee, cancels and continues saved champion\n");
    printf("PASS scripted left stick through walking, menus, bike, battle commands and travel\n");
    printf("PASS Start / New Game, cancel, clean journey, apartment and old save preserved\n");
    printf("PASS 8 residents, 8 champions, 3 rival returns, 4 finals and ending / %d bouts\n",attempts);
    return true;
}
