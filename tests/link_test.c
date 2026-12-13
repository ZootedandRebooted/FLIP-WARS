// SPDX-License-Identifier: GPL-3.0-only
// Two real client transports, with real button events. No career or owner files.
#include "act.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/stat.h>

static Game game[2];
static SDL_Renderer *r;
static SDL_Surface *surface;
static void shot(int i,const char *name){
    if(!getenv("FW_SHOTS"))return;
    char path[1024];snprintf(path,sizeof path,"%s/%s.bmp",getenv("FW_SHOTS"),name);
    game_draw(r,&game[i]);SDL_RenderPresent(r);
    assert(SDL_SaveBMP(surface,path)==0);
}
static void press(int i,unsigned k){
    Game *g=&game[i];
    assert(!game_tick(g,k,k));
    if(g->link.step==LINK_ERROR){
        fprintf(stderr,"P%d error: %s\n",i+1,g->link.problem);exit(3);
    }
}
static void both(void){press(0,0);press(1,0);SDL_Delay(5);}
static void wait_for(int who,enum LinkStep need){
    Uint32 start=SDL_GetTicks();
    while(game[who].link.step!=need){
        if(SDL_GetTicks()-start>110000){
            fprintf(stderr,"P%d stalled at %d waiting for %d\n",who+1,game[who].link.step,need);exit(4);
        }
        both();
    }
}
static void enter(int i){press(i,DOWN);press(i,PLAY);assert(game[i].page==LINK_ROOM);}
static void check_look(int i,const OnlineLook *look){
    const char *test=getenv("FW_EXPECT_LOOK");
    if(test)assert(look->shared==(atoi(test)!=0));
    if(look->shared)assert(!memcmp(look->outfit,game[!i].online_outfit,sizeof look->outfit));
}
static void register_player(int i,const char *name){
    press(i,PLAY);wait_for(i,LINK_NAME);
    const char *letters="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
    for(int j=0;name[j];j++){
        int pos=(int)(strchr(letters,name[j])-letters);
        while(game[i].link.hub.key/9!=pos/9)press(i,DOWN);
        while(game[i].link.hub.key%9!=pos%9)press(i,RIGHT);
        press(i,PLAY);
    }
    assert(!strcmp(name,game[i].link.hub.name));
    if(!i)shot(i,"name");
    press(i,EXIT);wait_for(i,LINK_HUB);
}
static void goto_row(int i,int row){
    for(int j=0;j<6&&game[i].link.hub.main!=row;j++)press(i,DOWN);
    assert(game[i].link.hub.main==row);
    press(i,PLAY);
}
#define UNTIL(cond) do { Uint32 until=SDL_GetTicks()+12000;while(!(cond)){both();assert(SDL_GetTicks()<until);} }while(0)
static void motion(void){
    Link *a=&game[0].link,*b=&game[1].link;
    int x=a->me.x,y=b->me.x;
    assert(a->me.x!=b->me.x);
    for(int t=0;t<16;t++){press(0,LEFT);press(1,RIGHT|RUN);SDL_Delay(10);}
    assert(a->me.x<x&&b->me.x>y);
    Uint32 stop=SDL_GetTicks()+8000;
    do{
        both();assert(SDL_GetTicks()<stop);
    }while(a->peer.x!=b->me.x||b->peer.x!=a->me.x||a->peer.walk||b->peer.walk);
    press(0,PLAY);both();assert(!a->votes[0]);
    for(int t=0;t<16;t++){press(0,RIGHT);press(1,LEFT|RUN);SDL_Delay(10);}
    UNTIL(a->peer.x==b->me.x&&b->peer.x==a->me.x);
}
int main(void){
    assert(!SDL_Init(SDL_INIT_TIMER|SDL_INIT_VIDEO|SDL_INIT_AUDIO));
    Sound audio;assert(open_sound(&audio,50,"content/check.beat"));
    SDL_PauseAudioDevice(audio.device,1);
    surface=SDL_CreateRGBSurfaceWithFormat(0,1024,768,32,SDL_PIXELFORMAT_ARGB8888);
    r=SDL_CreateSoftwareRenderer(surface);assert(r&&open_art(r)&&game_art(r));
    Map m;District d[2];Actor actors[2];Career saved[2];
    assert(read_map(&m,"content/street.map"));
    for(int j=0;j<2;j++){
        assert(open_district(&d[j],"content/people.tbl"));
        spawn(&actors[j],&m);
        assert(game_open(&game[j],&actors[j],&d[j],&m,j?NULL:&audio,"/dev/null"));
        enter(j);
        assert(!game[j].online_saved&&game[j].online_outfit[HAIR]==1);
        press(j,RUN);
        char folder[64],path[96];
        snprintf(folder,sizeof folder,"/tmp/flipwars-look-%ld-%d",(long)getpid(),j);
        assert(!mkdir(folder,0700));game[j].dir=folder;
        // A saved zero (Puffs) and a saved one (Twists) must both override
        // the old player-number defaults. Exercise a changed Story slot too.
        game[j].p.machine=1;game[j].p.outfit[HAIR]=3;
        assert(store_game(&game[j]));enter(j);
        assert(game[j].online_saved&&game[j].online_outfit[HAIR]==3);
        press(j,RUN);
        game[j].p.outfit[HAIR]=j;
        game[j].p.outfit[JACKET]=j?1:2;
        game[j].p.outfit[CANS]=j?3:1;
        game[j].p.songs[0]=(Beat){.row={0x8881,0x1010,0x5555,0x6000},.bpm=98+j};
        game[j].p.single=1;game[j].p.share=!j;
        assert(store_game(&game[j]));
        memset(game[j].p.outfit,0,sizeof game[j].p.outfit);
        game[j].p.cash=517+j;game[j].p.medals=3+j;
        saved[j]=game[j].p;
        assert(game[j].page==TITLE&&game[j].row==0);
        if(!j){
            shot(0,"title");press(0,PLAY);shot(0,"story");
            press(0,RUN);press(0,DOWN);shot(0,"multiplayer");press(0,UP);
        }
        enter(j);
        assert(game[j].online_saved&&game[j].online_outfit[HAIR]==j);
        assert(game[j].online_outfit[JACKET]==(j?1:2));
        snprintf(path,sizeof path,"%s/story.fw",folder);
        game[j].dir="/dev/null"; // LAB only, no real accounts.
        assert(!unlink(path)&&!rmdir(folder));
    }
    Link *a=&game[0].link,*b=&game[1].link;
    shot(0,"sampler");
    register_player(0,"NOVA");
    press(1,RIGHT);register_player(1,"ECHO");
    Social *u=&a->hub,*v=&b->hub;
    UNTIL(u->online==1&&v->online==1);
    shot(0,"hub");
    press(0,LEFT);UNTIL(u->private_invites);
    press(0,LEFT);UNTIL(!u->private_invites);
    goto_row(0,1);shot(0,"producers");press(0,PLAY);shot(0,"contact");
    press(0,UP);press(0,PLAY);UNTIL(v->nonce&&u->nonce);
    assert(v->mode==2&&!v->sent);shot(1,"invite");press(1,PLAY);
    UNTIL(!u->nonce&&!v->nonce&&u->people[0].pal&&v->people[0].pal);
    press(0,RUN);goto_row(0,2);shot(0,"friends");press(0,RUN);
    goto_row(0,4);wait_for(0,LINK_CITY);goto_row(1,4);wait_for(1,LINK_CITY);
    UNTIL(hub_near(a)>=0&&hub_near(b)>=0);
    assert(u->plaza&&v->plaza&&!a->peer_cut.bpm&&!b->peer_cut.bpm);
    // Identity and appearance travel in separate frames over the internet.
    if(getenv("FW_EXPECT_LOOK")&&atoi(getenv("FW_EXPECT_LOOK"))){
        UNTIL(u->visitors[v->slot].look.shared&&v->visitors[u->slot].look.shared);
    }
    check_look(0,&u->visitors[v->slot].look);
    check_look(1,&v->visitors[u->slot].look);
    shot(1,"plaza-guest");
    press(1,RUN|LOAD);UNTIL(a->jam_clock);shot(0,"plaza");
    int orig=u->visitors[1].actor.x;
    for(int i=0;i<8;i++){press(1,RIGHT);press(0,0);SDL_Delay(14);}
    UNTIL(u->visitors[1].actor.x>orig);
    press(0,PLAY);assert(u->page==HUB_PERSON);press(0,RUN);
    press(0,EXIT);press(1,EXIT);wait_for(0,LINK_HUB);wait_for(1,LINK_HUB);
    puts("PASS live producer cards, privacy, accepted friendship, shared plaza, movement, jam and meet");
    goto_row(0,0);UNTIL(u->status==SEEKING);shot(0,"search");
    press(0,RUN);UNTIL(u->status==READY_NOW);
    goto_row(0,0);UNTIL(u->status==SEEKING);goto_row(1,0);
    wait_for(0,LINK_PICK);wait_for(1,LINK_PICK);shot(0,"battle");shot(1,"guest");
    assert(a->own_cut.bpm==98&&!b->own_cut.bpm&&!a->peer_cut.bpm);
    if(getenv("FW_EXPECT_CUT")){
        assert(b->peer_cut.bpm==98&&!memcmp(a->own_cut.row,b->peer_cut.row,sizeof a->own_cut.row));
        puts("PASS opted-in beat delivered to opponent, private beat withheld");
    }
    assert(u->ranked&&v->ranked&&!strcmp(a->duel.side[1].name,"ECHO"));
    check_look(0,&u->partner);check_look(1,&v->partner);
    puts(u->partner.shared?"PASS both outfits shared in plaza and battle":"PASS compatible legacy session");
    for(int j=0;j<2;j++){
        Producer *p=&a->duel.side[j];
        Producer standard=artist(p->name,p->rig,10,0);
        assert(p->level==10&&p->max==standard.max&&p->style==standard.style&&p->creative==standard.creative);
    }
    puts("PASS both online producers use level 10 without solo bonuses");
    puts("PASS matchmaking, canceled search, names and both perspectives");
    for(int i=0;i<16;i++){
        assert(a->duel.turn==b->duel.turn&&a->duel.turn==i+1);
        press(0,PLAY);
        for(int p=0;p<12;p++)both();
        assert(a->step==LINK_LOCK&&b->step==LINK_PICK);
        press(1,PLAY);
        wait_for(0,LINK_PLAY);wait_for(1,LINK_PLAY);
        if(!i){assert(audio.phrase&&audio.length>0);for(int t=0;t<33;t++)both();shot(0,"perform");}
        Uint32 start=SDL_GetTicks();
        do{
            for(int p=0;p<2;p++){
                enum LinkStep s=game[p].link.step;
                press(p,s==LINK_PLAY||s==LINK_REPORT?PLAY:0);
            }
            SDL_Delay(4);assert(SDL_GetTicks()-start<12000);
        }while((a->step!=LINK_PICK&&a->step!=LINK_END)||a->step!=b->step);
        assert(a->duel.rng==b->duel.rng);
        for(int j=0;j<2;j++)assert(a->duel.side[j].hp==b->duel.side[j].hp);
        if(a->step==LINK_END)break;
    }
    assert(a->step==LINK_END&&a->winner==b->winner);
    printf("PASS battle in %d turns, both agree on %d / %d\n",a->duel.turn,a->duel.side[0].hp,a->duel.side[1].hp);
    shot(0,"results");
    press(0,LOAD);for(int i=0;i<16;i++)both();assert(b->step==LINK_END);
    press(1,LOAD);wait_for(0,LINK_CITY);wait_for(1,LINK_CITY);for(int i=0;i<90;i++)both();
    shot(0,"crossroads");motion();
    shot(1,"crossroads-guest");
    audio.pos=audio.length;
    press(1,RUN|LOAD);
    for(int i=0;i<1800&&!a->jam_clock;i++)both();
    assert(a->jam_clock&&a->jammer==1);
    int peak=0;
    assert(!audio.pos&&audio.length>0);
    for(int i=0;i<audio.length;i++)if(abs(audio.phrase[i])>peak)peak=abs(audio.phrase[i]);
    assert(peak>500);
    printf("PASS remote sampler generated %d audio frames, peak %d\n",audio.length,peak);
    shot(0,"beat");
    for(int area=1;area<=8;area++){
        SDL_Delay(310);press(1,LOAD);both();assert(a->area==area-1);
        press(0,LOAD);
        Uint32 start=SDL_GetTicks();
        while(a->area!=area||b->area!=area){both();assert(SDL_GetTicks()-start<10000);}
        motion();game_draw(r,&game[0]);game_draw(r,&game[1]);
        if(area==1)shot(0,"city");
        if(area==6)shot(1,"court");
    }
    puts("PASS mutual city vote, both players moving in Crossroads and eight cities");
    check_look(0,&u->partner);check_look(1,&v->partner);
    press(0,PLAY);for(int i=0;i<30;i++)both();
    press(1,PLAY);wait_for(0,LINK_PICK);wait_for(1,LINK_PICK);
    press(1,PLAY);press(0,EXIT);assert(a->leave);press(0,RUN);assert(!a->leave);
    press(0,EXIT);press(0,PLAY);
    wait_for(0,LINK_HUB);wait_for(1,LINK_HUB);
    if(a->winner!=2)UNTIL(u->rank_count&&v->rank_count);
    goto_row(0,5);shot(0,"ranks");press(0,RUN);
    goto_row(0,3);press(0,DOWN);press(0,PLAY);
    UNTIL(u->status==OPEN_WALK&&v->people[0].state==OPEN_WALK);
    goto_row(1,3);shot(1,"lobbies");press(1,UP);press(1,PLAY);
    wait_for(0,LINK_CITY);wait_for(1,LINK_CITY);
    assert(!a->peer_cut.bpm&&!b->peer_cut.bpm);
    motion();
    press(0,PLAY);UNTIL(b->votes[0]==1);SDL_Delay(305);press(0,PLAY);UNTIL(!b->votes[0]);
    press(1,EXIT);press(1,PLAY);wait_for(0,LINK_HUB);wait_for(1,LINK_HUB);
    SDL_Delay(3050);
    goto_row(0,2);press(0,PLAY);press(0,PLAY);
    UNTIL(v->nonce&&u->nonce);assert(v->mode==0);shot(1,"challenge");press(1,PLAY);
    wait_for(0,LINK_PICK);wait_for(1,LINK_PICK);
    assert(!u->ranked&&!v->ranked);
    check_look(0,&u->partner);check_look(1,&v->partner);
    link_close(a);UNTIL(b->step==LINK_HUB&&v->online==0);
    assert(!v->partner.shared);
    goto_row(1,2);shot(1,"offline");press(1,RUN);press(1,RUN);
    assert(game[1].page==TITLE&&game[1].row==0);
    for(int j=0;j<2;j++){
        assert(game[j].online_outfit[HAIR]==j&&game[j].online_outfit[JACKET]==(j?1:2));
        assert(!memcmp(&game[j].p,&saved[j],sizeof(Career)));
        assert(game[j].link.fd==-1&&game[j].link.pid==0);
    }
    puts("PASS ranked board, public walk, direct challenge, offline friend, clean exit and career isolation");
    close_sound(&audio);game_free();close_art();SDL_DestroyRenderer(r);SDL_FreeSurface(surface);SDL_Quit();
    return 0;
}
