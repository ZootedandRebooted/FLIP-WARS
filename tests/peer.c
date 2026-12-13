// SPDX-License-Identifier: GPL-3.0-only
// Integration check for a pair of builds on different architectures.
// Run 'peer' as host, then 'peer NAME' as guest. Both use off-screen SDL only.
#undef NDEBUG
#include "act.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static Game g;
static Link *l=&g.link;
static SDL_Renderer *r;
static unsigned stop;
static void tick(unsigned key,unsigned held){
    assert(!game_tick(&g,key,held));
    if(l->step==LINK_ERROR||SDL_GetTicks()>stop){
        fprintf(stderr,"Failed in phase %d: %s\n",l->step,l->problem);exit(2);
    }
    SDL_Delay(8);
}
static void tap(unsigned key){tick(key,key);}
static void wait_state(enum LinkStep step){while(l->step!=step)tap(0);}
static void frame(void){game_draw(r,&g);SDL_RenderPresent(r);}
int main(int argc,char **argv){
    int guest=argc==2;
    assert(argc==1||guest);
    assert(!SDL_Init(SDL_INIT_TIMER));
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,1024,768,32,SDL_PIXELFORMAT_ARGB8888);
    assert(s);r=SDL_CreateSoftwareRenderer(s);assert(r&&open_art(r)&&game_art(r));
    Map map;Actor actor;District district;
    assert(read_map(&map,"content/street.map")&&open_district(&district,"content/people.tbl"));
    spawn(&actor,&map);assert(game_open(&g,&actor,&district,&map,NULL,"/dev/null"));
    assert(g.page==TITLE&&g.row==0);
    stop=SDL_GetTicks()+85000;
    Career original=g.p;
    tap(DOWN);tap(PLAY);
    // Two distinct test wardrobes. This isolated LAB transport never reads
    // an owner's save or producer key.
    int styles[2][PARTS]={{0,0,1,2,2,1,2,0,3,1,0,1},{1,0,3,0,1,2,1,0,2,0,0,3}};
    memcpy(g.online_outfit,styles[guest],sizeof g.online_outfit);
    if(getenv("FW_EXPECT_CUT")&&!guest)l->own_cut=(Beat){.bpm=92,.row={0x4101,0x1010,0x5555,0x1002}};
    if(guest)tap(LEFT);
    tap(PLAY);wait_state(LINK_NAME);
    const char *name=guest?"RHYTHM":"GROOVE";
    for(int i=0;name[i];i++){
        int k=name[i]-'A';
        while(l->hub.key/9!=k/9)tap(DOWN);
        while(l->hub.key%9!=k%9)tap(RIGHT);
        tap(PLAY);
    }
    tap(EXIT);wait_state(LINK_HUB);
    if(guest){
        while(hub_lookup(&l->hub,argv[1])<0)tap(0);
        while(!l->hub.nonce)tap(0);
        assert(!strcmp(l->hub.pending,argv[1])&&!l->hub.sent&&!l->hub.mode);
        tap(PLAY);
    }else{
        printf("%s\n",l->hub.name);fflush(stdout);
        while(hub_lookup(&l->hub,"RHYTHM")<0)tap(0);
        tap(DOWN);tap(PLAY);
        for(int i=0;i<HUB_MAX;i++){
            int list[HUB_MAX];int count=hub_list(&l->hub,list);assert(count);
            if(!strcmp(l->hub.people[list[l->hub.row]].name,"RHYTHM"))break;
            tap(DOWN);
        }
        tap(PLAY);assert(!strcmp(l->hub.focus,"RHYTHM"));tap(PLAY);
    }
    wait_state(LINK_PICK);frame();
    if(getenv("FW_EXPECT_CUT")){
        assert(guest?(l->peer_cut.bpm==92&&l->peer_cut.row[3]==0x1002):!l->peer_cut.bpm);
        printf("P%d PASS one-way home beat and private return\n",guest+1);
    }
    if(getenv("FW_EXPECT_LOOK")){
        assert(l->hub.partner.shared);
        assert(!memcmp(l->hub.partner.outfit,styles[!guest],sizeof g.online_outfit));
        printf("P%d PASS remote character and all 11 outfit fields in battle\n",guest+1);
    }
    while(l->step!=LINK_END){
        if(l->step==LINK_PICK||l->step==LINK_PLAY||l->step==LINK_REPORT)tap(PLAY);
        else tap(0);
    }
    printf("P%d battle %d turns, host %d guest %d, winner %d\n",guest+1,l->duel.turn,
        l->duel.side[0].hp,l->duel.side[1].hp,l->winner);
    frame();tap(LOAD);wait_state(LINK_CITY);frame();
    int x=l->me.x,other=l->peer.x;
    for(int i=0;i<19;i++)tick(0,guest?RIGHT:LEFT);
    while(l->peer.x==other)tap(0);
    assert(l->me.x!=x);frame();
    if(guest)tap(RUN|LOAD);
    while(!l->jam_clock)tap(0);
    assert(l->jammer==1);
    if(!guest){SDL_Delay(320);tap(LOAD);}
    while(!l->area)tap(0);
    assert(l->area==1);
    other=l->peer.x;x=l->me.x;
    for(int i=0;i<23;i++)tick(0,guest?RIGHT:LEFT);
    while(l->peer.x==other)tap(0);
    assert(l->me.x!=x);frame();
    // Wait for the other player to reach the turn and return. On Wi-Fi a
    // fixed frame delay can send both challenges before anyone is in range.
    while(abs(l->peer.x-(city_door(0)+(guest?-59:59)))<92)tap(0);
    for(int i=0;i<23;i++)tick(0,guest?LEFT:RIGHT);
    while(!facing_person(&l->me,l->peer.x,l->peer.y,148)||l->peer.walk)tap(0);
    assert(l->me.x==x);
    if(guest){while(!l->votes[0])tap(0);}
    tap(PLAY);wait_state(LINK_PICK);
    if(getenv("FW_EXPECT_CUT"))assert(guest?l->peer_cut.bpm==92:!l->peer_cut.bpm);
    if(getenv("FW_EXPECT_LOOK")){
        assert(l->hub.partner.shared);
        assert(!memcmp(l->hub.partner.outfit,styles[!guest],sizeof g.online_outfit));
        assert(!memcmp(g.online_outfit,styles[guest],sizeof g.online_outfit));
    }
    assert(!memcmp(&original,&g.p,sizeof original));
    printf("P%d PASS cross-platform movement, beat, city transfer, return to arena and save isolation\n",guest+1);
    fflush(stdout);
    SDL_Delay(350);link_close(l);game_free();close_art();SDL_DestroyRenderer(r);SDL_FreeSurface(s);SDL_Quit();
    return 0;
}
