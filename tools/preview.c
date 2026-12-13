// SPDX-License-Identifier: GPL-3.0-only
// Render four short scenes with the game renderer, from temporary state.
// Reuse the game's type and frame functions without touching any save folder.
#include "art.c"
#include <assert.h>

static void reel_border(int frame,int scene){
    const char *places[]={"CROSSROADS","RAIL YARD","CROWN ROOM","BEAT BATTLE"};
    box(0,0,1024,768,INK);
    for(int i=0;i<16;i++){
        box(0,i*9,1024,9,0x151124+i*0x010102);
        box(0,759-i*9,1024,9,0x151124+i*0x010102);
    }
    for(int i=0;i<2;i++){
        int offset=i*14;
        for(int j=0;j<9;j++){
            int pos=46+j*18+offset*55;
            int h=12+abs((frame*2+j*17+i*25)%71-35)*2;
            box(pos,75-h/2,12,h,j%3?MINT:GOLD);
        }
    }
    for(int i=1;i>=0;i--){
        print_at(250+7*i,36+9*i,10,i?HOT:PAPER,"FLIP");
        print_at(545+7*i,36+9*i,10,i?HOT:GOLD,"WARS");
    }
    box(0,143,1024,6,GOLD);box(0,150,1024,5,HOT);
    box(0,612,1024,6,MINT);
    int x=512-(int)strlen(places[scene])*21;
    print_at(x,639,7,PAPER,"%s",places[scene]);
    for(int i=0;i<4;i++)box(282+118*i,720,100,9,scene==i?GOLD:0x584469);
}
static void rows(SDL_Surface *s,int y,int n){
    assert(fwrite((Uint8*)s->pixels+s->pitch*y,s->pitch,n,stdout)==(size_t)n);
}
int main(void){
    assert(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER));
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,1024,768,32,SDL_PIXELFORMAT_ARGB8888);
    assert(s&&s->pitch==4096);
    SDL_Renderer *r=SDL_CreateSoftwareRenderer(s);
    assert(r&&open_art(r)&&game_art(r));
    Map m;District d;Actor a;Game g;
    assert(read_map(&m,"content/street.map")&&open_district(&d,"content/people.tbl"));
    spawn(&a,&m);
    assert(game_open(&g,&a,&d,&m,NULL,"/dev/null"));
    page(&g,EXPLORE);
    strcpy(g.p.name,"ACE");g.p.level=2;g.p.hp=37;g.p.chapter=2;g.p.won=1;
    g.p.bike=1;g.p.machine=0;g.p.machines=1;g.p.outfit[0]=1;
    a.x=508;a.y=906;a.dir=RIGHT;follow_actor(&a);
    for(int scene=0;scene<4;scene++){
        if(scene==1){arrive(&g,0,32,ROUTE_Y);g.p.riding=1;g.notice=0;}
        if(scene==2){arrive(&g,0,city_door(0),496);assert(visit(&g,PLAY)&&d.room==CLUB);}
        if(scene==3)challenge(&g,0,0,"KILO",2,2,false);
        for(int t=0;t<120;t++){
            unsigned pressed=0,held=0;
            if(!scene)held=RIGHT|RUN;
            if(scene==1)held=RIGHT|(t>=18&&t<97?RUN:0);
            if(scene==2&&t>=15&&t<48)held=UP;
            if(scene==3&&(t==22||t==34||t==54))pressed=PLAY;
            assert(!game_tick(&g,pressed,held));
            if(t%2)continue;
            reel_border(60*scene+t/2,scene);
            SDL_RenderPresent(r);rows(s,0,156);
            // Save the footer before drawing the full 4:3 gameplay frame.
            static Uint8 footer[156*4096];
            memcpy(footer,(Uint8*)s->pixels+612*s->pitch,sizeof footer);
            game_draw(r,&g);SDL_RenderPresent(r);rows(s,0,768);
            assert(fwrite(footer,1,sizeof footer,stdout)==sizeof footer);
        }
    }
    game_free();close_art();SDL_DestroyRenderer(r);SDL_FreeSurface(s);SDL_Quit();
    return 0;
}
