// SPDX-License-Identifier: GPL-3.0-only
#include "avenues.inc"
static void street_plan(Game *g,int n,int x,int y,int w,int h,bool large){
    const int span=TOWN_BOTTOM-TOWN_TOP;
    int pad=large?8:5;
    fill(x-pad,y-pad,w+pad*2,h+pad*2,0x120e22,235);
    box(x,y,w,h,0x4c475e);
    for(int side=0;side<2;side++){
        int cy=y+((side?SOUTH_AVE:NORTH_AVE)-TOWN_TOP)*h/span;
        int top=side?y+(QUAY-TOWN_TOP)*h/span:y;
        for(int i=0;i<2;i++){
            int xx=x+cross_lane(n,side,i)*w/CITY_W;
            int half=large?8:2;
            box(xx-half,top,half*2,cy-top,0x8b8590);
            if(!side)box(x+(896+768*i)*w/CITY_W-half,cy,half*2,y+(ROUTE_Y-TOWN_TOP)*h/span-cy,0x8b8590);
        }
        box(x,cy-h/49,w,2*(h/49),0x8b8590);
    }
    box(x,y+(QUAY-TOWN_TOP)*h/span-h/57,w,2*(h/57),0x8b8590);
    box(x,y+(ROUTE_Y-TOWN_TOP)*h/span-h/47,w,h/24,0xaaa196);
    if(large&&!roaming()){
        int cy=y+((623+695)/2-TOWN_TOP)*h/span;
        for(int i=350;i<2200;i+=90)box(x+i*w/CITY_W,cy-1,SDL_max(3,34*w/CITY_W),3,0xd8a759);
    }
    int canal=y+(862-TOWN_TOP)*h/span;
    box(x,canal,w,h*192/span,0x196494);
    for(int j=0;j<3;j++){
        int b=j<2?footbridge(n,j):local_bridge(n),half=j<2?94:64;
        if(b)box(x+(b-half)*w/CITY_W,canal,2*half*w/CITY_W,h*192/span,PAPER);
    }
    for(int i=0;i<9;i++){
        Parcel b=parcel(n,i);
        int xx=x+(b.x-b.width/2)*w/CITY_W,yy=y+(b.y-b.height-TOWN_TOP)*h/span;
        int ww=b.width*w/CITY_W,hh=b.height*h/span;
        int type=i<6?b.kind:city_lot(n,i-6)==n?6:city_lot(n,i-6)==8?2:city_lot(n,i-6)==9?4:3;
        box(xx,yy,ww,hh,type==6?GOLD:type==5?MINT:0x231d36);
        if(large)print_at(xx+ww/2-8,yy+hh/2-9,3,type>=5?INK:PAPER,"%d",type+1);
    }
    if(detour(n))box(x+(detour(n)-70)*w/CITY_W,y-TOWN_TOP*h/span,140*w/CITY_W,862*h/span,HOT);
    for(int i=0;i<3;i++){
        int px=x+((int[]){470,1280,2080})[i]*w/CITY_W,py=y+(1260-TOWN_TOP)*h/span;
        if(large){box(px-20,py-15,40,31,MINT);print_at(px-(i==2?11:6),py-7,2,INK,"%d",8+i);}
        else box(px-2,py-2,5,4,MINT);
    }
    int tip=large?6:3;
    box(x+(sky_gate(n)-134)*w/CITY_W,y-tip/2,268*w/CITY_W,tip,g->p.flags&(REACHED<<(n+1))?0x5de09c:HOT);
    box(x+(sky_gate(n?n-1:0)-134)*w/CITY_W,y+h-tip/2,268*w/CITY_W,tip,0x5de09c);
    if(g->d->room==PLAZA&&g->p.station==n){
        Actor *a=&g->d->inside;
        int px=x+a->x*w/CITY_W,py=y+(a->y-TOWN_TOP)*h/span;
        if(large)marker(rr,px,py,a->dir);
        else compass(rr,px,py,a->dir);
    }
}
static void town_plan(Game *g){
    int n=g->selected;
    card(28,28,968,710);
    print_at(75,74,4,GOLD,"%s",venues[n].area);
    print_at(75,132,2,MINT,"NORTH / %s",g->p.flags&(REACHED<<(n+1))?venues[n+1].area:"FINISH EAST LINE");
    street_plan(g,n,79,179,404,438,true);
    print_at(75,647,2,MINT,"SOUTH / %s",n?venues[n-1].area:"CROSSROADS");
    map_key(75,683,"DIRECTIONS",0x175e43,0xe4eee1);
    for(int i=0;i<10;i++){
        int y=138+42*i;
        const char *label=i<6?district_labels[i]:i==6?venues[n].name:i==7?"STUDIO / MAIL":i==8?"STREET SET":"SAMPLE CRATES";
        print_at(540,y,3,i==6?GOLD:PAPER,"%2d  %s",i+1,label);
    }
    print_at(545,584,2,GOLD,"EAST / %s",passages[n].name);
    print_at(545,620,2,LILAC,"WEST / %s",n?passages[n-1].name:"CROSSROADS");
    print_at(545,671,2,MINT,"B  BACK     START  CLOSE");
}
