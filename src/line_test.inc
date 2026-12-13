// SPDX-License-Identifier: GPL-3.0-only
// Walk the actual collision map using controller input. Keep a clear column
// on vertical legs to avoid walking through the producers and crates.
static bool walk_to(Game *game,char target){
    Game g=*game;
    Actor *a=&g.d->inside;int n=g.p.station;
    int queue[105],parent[105],front=0,end=1,goal=-1;
    for(int i=0;i<105;i++)parent[i]=-1;
    int start=a->x/CELL_W+a->y/CELL_H*15;
    queue[0]=start;parent[start]=start;
    while(front<end){
        int cur=queue[front++];
        if(line_cell(n,cur%15,cur/15)==target){goal=cur;break;}
        for(int j=0;j<4;j++){
            int x=cur%15+(int[]){1,-1,0,0}[j],y=cur/15+(int[]){0,0,-1,1}[j];
            if(line_cell(n,x,y)=='#'||parent[x+15*y]!=-1)continue;
            queue[end++]=x+15*y;parent[x+15*y]=cur;
        }
    }
    CHECK(goal>=0);
    int steps=0;
    for(int cur=goal;cur!=start;cur=parent[cur])queue[steps++]=cur;
    for(int leg=steps;leg>=-1;leg--){
        int cur=leg==steps?start:leg<0?goal:queue[leg];
        int x=cur%15*CELL_W+(leg<0?120:190),y=cur/15*CELL_H+144;
        for(int j=0;j<100&&abs(a->x-x)>6;j++){
            TAP(a->x<x?RIGHT:LEFT);
            if(target=='F'&&g.page==MEET){*game=g;return true;}
        }
        for(int j=0;j<100&&abs(a->y-y)>6;j++){TAP(a->y<y?DOWN:UP);}
        CHECK(abs(a->x-x)<=6&&abs(a->y-y)<=6&&g.page==EXPLORE);
    }
    TAP(UP);TAP(PLAY);
    *game=g;return true;
}
static bool run_passage(Game *game,SDL_Renderer *r,const char *data,int (*cap)(SDL_Renderer*,const char*,const char*)){
    Game g=*game;int n=g.p.station;
    const Passage *v=passages+n;
    CHECK(g.d->room==PASSAGE);
    for(int i=0;i<70&&g.page==EXPLORE;i++){TAP(RIGHT);}
    CHECK(g.page==MEET&&g.from==SCOUT);
    if(!n){
        for(int i=0;i<26;i++){TAP(0);}
        TAP(RUN);CHECK(g.p.contests[0]==DECLINED);TAP(PLAY);
        CHECK(resume_game(&g)&&g.p.contests[0]==DECLINED);
        CHECK(walk_to(&g,'S')&&g.page==MEET);SHOT("opening-set");
    }
    TAP(PLAY);CHECK(g.page==FIGHT);CHECK(play_set(&g)&&g.match.result==1);
    while(g.page==LEARN){TAP(RUN);}
    CHECK(g.page==EXPLORE&&lit(&g.p,n,'S'));
    if(!n){
        int money=g.p.cash;
        CHECK(walk_to(&g,'S')&&g.page==CONVERSE&&g.p.cash==money);TAP(PLAY);
        for(int i=0;i<900;i++){TAP(RIGHT);}
        CHECK(g.d->room==PASSAGE&&g.p.station==0);
        CHECK(walk_to(&g,'M')&&g.page==CONVERSE);TAP(PLAY);
    }
    CHECK(walk_to(&g,'A')&&g.page==CONVERSE&&g.p.cuts[n]==1);
    TAP(PLAY);CHECK(resume_game(&g)&&g.d->room==PASSAGE&&g.p.cuts[n]==1);
    if(!n){SHOT("viaduct");}
    if(n==1){SHOT("switchback");}
    if(n==2){SHOT("garden");}
    CHECK(walk_to(&g,'B')&&g.page==CONVERSE&&g.p.cuts[n]==3);TAP(PLAY);
    if(n==4){SHOT("tide-locks");}
    if(n==5){SHOT("foul-line");}
    if(n==6){SHOT("foundry");}
    if(n==7){SHOT("midnight");}
    CHECK(walk_to(&g,'M')&&g.page==SPLICE);
    bool rev=n==3||n==6;int len=(int)strlen(v->pattern);
    if(!n){
        TAP(UP);CHECK(!g.pad_step&&g.pad_flash);
        TAP(RUN);CHECK(g.page==EXPLORE);TAP(PLAY);CHECK(g.page==SPLICE);
        TAP(PLAY);CHECK(g.pad_delay);
        while(g.pad_delay){TAP(0);}
    }
    for(int i=0;i<len;i++){
        if(n==3&&i==2){SHOT("mix-desk");}
        char key=v->pattern[rev?len-i-1:i];
        TAP(key=='U'?UP:key=='D'?DOWN:key=='L'?LEFT:RIGHT);
    }
    CHECK(g.p.cuts[n]==7&&g.page==CONVERSE);TAP(PLAY);
    CHECK(walk_to(&g,'F'));
    CHECK(g.page==MEET&&g.from==CLOSER);TAP(PLAY);
    CHECK(g.page==FIGHT&&play_set(&g)&&g.match.result==1);
    while(g.page==LEARN){TAP(RUN);}
    CHECK(g.page==EXPLORE&&lit(&g.p,n,'F'));
    if(n==3){
        g.menu=(Menu){0};TAP(EXIT);TAP(DOWN);TAP(DOWN);TAP(DOWN);TAP(PLAY);
        CHECK(g.page==TOUR);CHECK(g.sub==1&&g.row==n);SHOT("lost-lines");TAP(RUN);
    }
    for(int i=0;i<145&&g.d->room==PASSAGE;i++){TAP(RIGHT);}
    CHECK(g.p.station==n+1&&g.d->room==(n==7?STREET:PLAZA));
    *game=g;return true;
}
// Play the bonus sets from a completed save. The test runs in the launcher's
// isolated QA directory, and never selects the regular career slot.
static bool album_test(Game *game,SDL_Renderer *r,const char *data,int (*cap)(SDL_Renderer*,const char*,const char*)){
    Game g=*game;
    for(int n=0;n<8;n++){
        page(&g,TOUR);g.sub=1;g.row=n;TAP(PLAY);
        CHECK(g.d->room==PASSAGE&&g.p.station==n);
        int before=*amount(&g.p,BLANK);
        CHECK(walk_to(&g,'P')&&g.page==MEET);TAP(PLAY);
        CHECK(g.page==FIGHT&&g.match.kind==SIDE_ACT&&play_set(&g)&&g.match.result==1);
        while(g.page==LEARN){TAP(RUN);}
        CHECK(*amount(&g.p,BLANK)==before+2&&resume_game(&g));
        CHECK(walk_to(&g,'P')&&g.page==CONVERSE&&*amount(&g.p,BLANK)==before+2);TAP(PLAY);
        for(int tries=0;tries<6&&g.p.contests[24+n]!=BEATEN;tries++){
            page(&g,TOUR);g.row=n+1;TAP(PLAY);
            CHECK(g.d->room==PLAZA);
            for(int i=0;i<66;i++){TAP(UP);}
            TAP(PLAY);CHECK(g.d->room==CLUB);
            for(int i=0;i<80;i++){TAP(UP);}
            TAP(PLAY);CHECK(g.page==MEET&&g.from==ENCORE);TAP(PLAY);
            CHECK(g.page==FIGHT&&play_set(&g));
            if(g.page==RECOVERY){CHECK(g.p.contests[24+n]==LOST&&resume_game(&g));continue;}
            CHECK(g.match.result==1);
            while(g.page==LEARN){TAP(RUN);}
        }
        CHECK(encore_count(&g.p)==n+1);
    }
    page(&g,TOUR);g.row=9;TAP(PLAY);TAP(PLAY);CHECK(g.d->room==CLUB);
    for(int i=0;i<80;i++){TAP(UP);}
    TAP(PLAY);CHECK(g.page==MEET&&g.from==LAST_DUEL);TAP(PLAY);
    CHECK(g.page==FIGHT&&play_set(&g)&&g.match.result==1);
    CHECK(resume_game(&g)&&g.p.contests[32]==BEATEN);
    TAP(UP);TAP(PLAY);CHECK(g.page==CONVERSE);TAP(PLAY);
    page(&g,TOUR);g.sub=1;SHOT("album");
    puts("PASS B-side sets, eight encores, last duet, album reload and duplicate rewards");
    *game=g;return true;
}
static bool town_test(Game *game,SDL_Renderer *r,const char *data,int (*cap)(SDL_Renderer*,const char*,const char*)){
    Game g=*game;District d=*g.d;Actor a=*g.a;g.d=&d;g.a=&a;
    for(int n=0;n<8;n++){
        g.p.riding=1;
        arrive(&g,n,896,568);
        VERTICAL(-221);
        CHECK(store_game(&g)&&resume_game(&g)&&d.inside.y<0);
        if(!n){
            g.menu=(Menu){0};TAP(EXIT);TAP(DOWN);TAP(DOWN);TAP(DOWN);TAP(PLAY);TAP(LOAD);
            CHECK(g.page==TOWN_PLAN&&g.selected==n);SHOT("town-map");TAP(EXIT);
            HORIZONTAL(1330);SHOT("north-end");
        }
        HORIZONTAL(2280);VERTICAL(568);CHECK(d.room==PLAZA);
        // All six additional destinations must be visitable and correctly wired.
        for(int i=0;i<6;i++){
            Parcel b=parcel(n,i);
            CHECK(town_ground(n,b.x,b.y+60)&&!town_ground(n,b.x,b.y-10));
            arrive(&g,n,b.x,b.y+60);d.inside.dir=UP;
            if(b.kind==5&&n==5){SHOT("park-jam");}
            int samples=g.p.bag[2];TAP(PLAY);
            int want[]={COUNTER,CONVERSE,MARKET,CHANGE,SHOP,CONVERSE};
            CHECK(g.page==want[b.kind]);TAP(RUN);
            if(b.kind==1){
                CHECK(g.p.bag[2]==samples+1);TAP(PLAY);CHECK(g.page==CONVERSE&&g.p.bag[2]==samples+1);TAP(PLAY);
            }
        }
        arrive(&g,n,896,1410);g.p.riding=1;
        VERTICAL(2320);HORIZONTAL(1664);VERTICAL(1430);
        CHECK(store_game(&g)&&resume_game(&g)&&d.room==PLAZA);
        arrive(&g,n,sky_gate(n),TOWN_TOP+8);TAP(UP);
        if(n<7){
            CHECK(g.p.station==n+1&&d.inside.y>TOWN_BOTTOM-100);
            for(int i=0;i<14&&g.p.station!=n;i++){TAP(DOWN);}
            CHECK(g.p.station==n&&d.inside.y<TOWN_TOP+100);
        }else CHECK(d.room==STREET);
    }
    CHECK(g.p.listened==255);
    puts("PASS 8 town loops north and south, 48 destinations, live map, express exits and reload");
    return true;
}
