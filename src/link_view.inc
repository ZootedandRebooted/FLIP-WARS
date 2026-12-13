// SPDX-License-Identifier: GPL-3.0-only
// Draw using temporary player data. No career or custom images travel over the wire.
static void link_center(int x,int y,int size,Color color,const char *s){
    print_at(x-3*size*(int)strlen(s),y,size,color,"%s",s);
}
#include "hub_view.inc"
static void city_tag(int x,int feet,int height,int seat,bool mine){
    int y=feet-height-36;
    const char *msg=seat?"P2":"P1";
    if(x<35){x=44;msg=seat?"< P2":"< P1";}
    if(x>989){x=980;msg=seat?"P2 >":"P1 >";}
    if(y<92){y=92;msg=seat?"P2 UP":"P1 UP";}
    if(y>664){y=664;msg=seat?"P2 DN":"P1 DN";}
    int w=(int)strlen(msg)*12+18;
    box(x-w/2,y,w,27,mine?GOLD:MINT);link_center(x,y+6,2,INK,msg);
}
static void link_city(Game *g){
    Link *l=&g->link;Actor *a=&l->me,*b=&l->peer;
    g->tick=l->age;
    if(!l->area){
        street_scene(rr,a,&l->street,!g->dry);
        if(l->hub.plaza){plaza_hud(g);return;}
        fill(764,19,236,55,INK,238);print_at(791,35,3,GOLD,"CROSSROADS");
    }else{
        District copy=*g->d;District *orig=g->d;
        copy.inside=*a;copy.room=PLAZA;g->d=&copy;g->p.station=l->area-1;
        city_scene(g);g->d=orig;
    }
    int ox=512-a->x,oy=449-a->y;
    if(l->area==1&&ox>0)ox=0;
    if(l->area==8&&ox+CITY_W<1024)ox=1024-CITY_W;
    for(int i=0;i<2;i++){
        Actor *p=i?b:a;
        int x=l->area?ox+p->x:vx(a,p->x);
        int y=l->area?oy+p->y:vy(a,p->y);
        if(i&&abs(a->x-b->x)<60&&abs(a->y-b->y)<48)y-=42;
        city_tag(x,y,l->area?110:55+(p->y-448)*57/392,i?!l->seat:l->seat,!i);
    }
    fill(22,19,350,55,INK,238);
    print_at(43,35,3,MINT,"P%d   %s",l->seat+1,l->hub.name);
    if(l->jam_clock){
        int who=l->jammer;
        fill(22,139,369,48,INK,229);
        char jam[24];cut_name(jam,l->hub.players[who],l->rigs[who]);
        print_at(39,156,2,GOLD,"%s",jam);
        for(int i=0;i<9;i++){
            int h=6+abs((l->age*2+5*i)%44-22);
            box(250+i*14,179-h,10,h,MINT);
        }
    }
    if(l->votes[0]||l->votes[1]){
        fill(22,84,480,40,INK,235);
        print_at(41,97,2,GOLD,l->votes[l->seat]?"CHALLENGE SENT    A  CANCEL":"FRIEND CHALLENGES YOU    A  ACCEPT");
    }
    fill(17,713,990,42,INK,235);
    link_center(512,727,2,PAPER,l->seat?"A  MEET    B  RUN    B+Y  PLAY BEAT    HOST PICKS CITY    START  LEAVE":
                                        "A  MEET    B  RUN    B+Y  PLAY BEAT    Y  NEXT CITY    START  LEAVE");
}
static void link_arena(Game *g){
    Link *l=&g->link;Duel *d=&g->match;
    g->page=FIGHT;*d=l->duel;
    if(l->seat){
        d->side[0]=l->duel.side[1];d->side[1]=l->duel.side[0];d->actor^=1;
    }
    arena(g);
    if(l->step==LINK_LOCK||l->step==LINK_SYNC){
        card(13,573,997,183);
        print_at(48,611,3,GOLD,l->step==LINK_LOCK?"TRACK LOCKED":"CHECKING THE SCORE");
        print_at(48,678,3,PAPER,l->step==LINK_LOCK?"WAITING FOR THE OTHER PRODUCER...":"WAITING FOR THE OTHER SET TO FINISH...");
    }else if(l->step==LINK_END){
        card(13,573,997,183);
        print_at(47,600,4,GOLD,l->winner==2?"DRAW":l->winner==l->seat?"YOU WON":"THEY WON");
        print_at(550,606,3,PAPER,"HYPE   %d / %d",d->side[0].hp,d->side[1].hp);
        const char *votes[]={"CHOOSING","REMATCH","CITY WALK"};
        print_at(47,658,3,PAPER,"YOU  %s      RIVAL  %s",votes[l->votes[l->seat]],votes[l->votes[!l->seat]]);
        print_at(47,713,2,MINT,"A  REMATCH      Y  CITY WALK      B  HUB");
        print_at(758,713,2,GOLD,"%s",l->hub.ranked?"RANKED":"CASUAL");
        if(l->hub.timer){box(32,675,932,67,INK);link_center(510,697,2,HOT,l->hub.notice);}
    }
}
static void link_view(Game *g){
    Link *l=&g->link;
    Game view=*g;active=&view;
    view.p=(Career){.machine=l->rig};
    memcpy(view.p.outfit,g->online_outfit,sizeof view.p.outfit);
    style_update(&view.p);
    if(l->step<LINK_PICK||l->step==LINK_ERROR){hub_pages(&view);active=g;return;}
    view.a=&view.link.me;
    if(l->step==LINK_CITY)link_city(&view);else link_arena(&view);
    if(l->leave){
        fill(0,0,1024,768,INK,142);card(226,272,572,188);
        print_at(270,319,4,PAPER,"RETURN TO HUB?");
        print_at(270,398,3,MINT,"A  LEAVE     B  STAY");
    }
    active=g;
}
