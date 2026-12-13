// SPDX-License-Identifier: GPL-3.0-only
static void district_art(Game *g,int n,int x,int y,Color trim){
    int type=venues[n].district;
    int top=y+TOWN_TOP,bottom=y+TOWN_BOTTOM;
    if(y> -492){
        pavement(x+65,top-28,2430,1160,(type+1)%4);
        pavement(x+210,y+9,2140,480,type);
        for(int i=0;i<4;i++){
            int left=x+128+768*i;
            if(i==0)left+=141;
            if(i==3)left-=140;
            for(int j=0;j<6;j++){
                box(left-30,y+380+17*j,60,7,0xf9dfba);
            }
        }
        if(detour(n)){
            for(int j=0;j<5;j++)prop(10,x+detour(n),y+91+95*j,112);
        }
    }
    if(y+1480<768)pavement(x+65,y+1490,2430,1066,(type+2)%4);
    for(int side=0;side<2;side++){
        int cy=side?bottom:top;
        if(cy< -285||cy>1160)continue;
        int gate=sky_gate(side&&n?n-1:n);
        for(int j=0;j<16;j++){
            int xx=x+80+j*160;
            if(abs(xx-x-gate)>190)prop((n+j/3)%4,xx,cy+(side?180:1),188);
        }
        pavement(x+gate-136,cy-(side?0:228),272,233,3);
        for(int z=0;z<2;z++)prop(4,x+gate+(z?149:-149),cy+12,166);
        bool open=side||(g->p.flags&(REACHED<<(n+1)));
        if(!open)prop(10,x+gate,cy-12,125);
        plaque(x+gate,cy+(side?133:open?-37:-141),!open?"LINE CLOSED":side?(n?venues[n-1].area:"HOME"):venues[n+1].area,open?trim:HOT);
    }
    for(int j=0;j<14;j++){
        int u=x+180+168*j;
        if(u< -90||u>1120)continue;
        for(int k=0;k<3;k++){
            int row=y+((int[]){-202,1630,2337})[k];
            if(row<0||row>768)continue;
            box(u,row,85,4,trim);box(u,row+9,85,3,trim);
        }
    }
    // Two cross-town avenues and turnoffs behind the shops. The darker
    // paving, yellow lane markers and zebra crossings run in world space.
    for(int j=0;j<2;j++){
        int cy=y+(j?2337:-202);
        if(cy< -105||cy>865)continue;
        box(x+66,cy-98,2428,202,0x978283);
        box(x+66,cy-92,2428,190,0x363446);
        for(int k=0;k<19;k++){
            int left=x+81+k*128;
            box(left,cy,60,4,trim);
            box(left,cy+8,60,3,trim);
            box(left+10,cy-86,94,2,0x444457);
            box(left,cy+89,125,2,0x555167);
        }
        for(int c=0;c<2;c++){
            int left=x+831+c*768;
            for(int z=0;z<9;z++)box(left,cy-80+19*z,129,10,0xc9bdaf);
        }
    }
    for(int i=0;i<6;i++){
        Parcel b=parcel(n,i);
        int cx=x+b.x,cy=y+b.y;
        if(cx< -300||cx>1324||cy< -80||cy>1190)continue;
        int l=cx-b.width/2,t=cy-b.height;
        blit(rr,shade,l-10,cy-25,b.width+20,47);
        box(l,t,b.width,b.height,0x302641);box(l+4,t+4,b.width-8,b.height-8,0x524157);
        edge_stones(l,t,b.width);
        if(b.kind==5){
            box(l+8,t+22,b.width-16,b.height-32,n==5?0x93502f:0x26584b);
            for(int j=-1;j<=1;j++){
                prop(j?type:n==5?9:15,cx+j*147,t+145,152);
                if(j)fan(party,(n+j+13)%12,cx+j*108,cy-19,95+abs(g->tick%28-14)/4,j>0);
            }
            fan(cast,(n+6)%12,cx,cy-40,115,false);prop(13,cx,cy-8,93);
        }else{
            int lot=((int[]){11,2,8,10,9})[b.kind];
            SDL_Rect src={lot%4*362+3,lot/4*362+2,356,355};
            SDL_RenderCopy(rr,facades,&src,&(SDL_Rect){cx-168,cy-346,336,336});
            for(int j=-1;j<=1;j+=2)prop(j<0?(n+i)%4:4,cx+j*166,cy-34,154);
            lamp(rr,cx,cy-53,60,100+abs(g->tick%80-40));
            if(b.kind==0||b.kind==1)fan(cast,b.kind==0?1:5,cx+92,cy,93,false);
        }
        plaque(cx,cy-(b.kind==5?b.height:122),district_labels[b.kind],trim);
    }
    for(int i=0;i<2;i++){
        int xx=x+896+768*i;
        if(!detour(n)||abs(xx-x-detour(n))>120){
            for(int j=0;j<3;j++)box(xx-8+8*j,y+302+8*abs(j-1),6,11,trim);
            plaque(xx,y+241,"NORTH",trim);
        }
        plaque(xx,y+1590,"SOUTH",trim);
    }
}
static void street_plan(Game *g,int n,int x,int y,int w,int h,bool large){
    int span=TOWN_BOTTOM-TOWN_TOP;
    box(x-8,y-8,w+16,h+16,0x151323);
    box(x,y,w,h,0x756982);
    for(int i=0;i<2;i++){
        int yy=y+((i?2337:-202)-TOWN_TOP)*h/span;
        int xx=x+(896+768*i)*w/CITY_W;
        box(x,yy-h/40,w,h/20,0x433f58);
        box(xx-w/37,y,w/18,h,0x433f58);
        if(large)for(int j=0;j<24;j++)box(x+17*j,yy,9,2,0x9f906d);
    }
    box(x,y+(656-TOWN_TOP)*h/span-h/47,w,h/24,0x433f58);
    int canal=y+(862-TOWN_TOP)*h/span;
    box(x,canal,w,h*192/span,0x214d74);
    for(int j=0;j<2;j++)box(x+(footbridge(n,j)-90)*w/CITY_W,canal,w*180/CITY_W,h*192/span,GOLD);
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
        int px=x+(470+805*i)*w/CITY_W,py=y+(1260-TOWN_TOP)*h/span;
        if(large){box(px-20,py-15,40,31,MINT);print_at(px-6,py-7,2,INK,"%d",8+i);}
        else box(px-4,py-3,8,6,MINT);
    }
    box(x+(sky_gate(n)-134)*w/CITY_W,y-5,268*w/CITY_W,7,GOLD);
    box(x+(sky_gate(n?n-1:0)-134)*w/CITY_W,y+h-3,268*w/CITY_W,7,GOLD);
    if(g->d->room==PLAZA&&g->p.station==n){
        Actor *a=&g->d->inside;
        marker(rr,x+a->x*w/CITY_W,y+(a->y-TOWN_TOP)*h/span,a->dir);
    }
}
static void town_plan(Game *g){
    int n=g->selected;
    card(28,28,968,710);
    print_at(75,74,4,GOLD,"%s",venues[n].area);
    print_at(75,132,2,MINT,"NORTH / %s",g->p.flags&(REACHED<<(n+1))?venues[n+1].area:"FINISH EAST LINE");
    street_plan(g,n,79,179,404,438,true);
    print_at(75,654,2,MINT,"SOUTH / %s",n?venues[n-1].area:"CROSSROADS");
    for(int i=0;i<10;i++){
        int y=138+42*i;
        const char *label=i<6?district_labels[i]:i==6?venues[n].name:i==7?"STUDIO / MAIL":i==8?"STREET SET":"SAMPLE CRATES";
        print_at(540,y,3,i==6?GOLD:PAPER,"%2d  %s",i+1,label);
    }
    print_at(545,584,2,GOLD,"EAST / %s",passages[n].name);
    print_at(545,620,2,LILAC,"WEST / %s",n?passages[n-1].name:"CROSSROADS");
    print_at(545,671,2,MINT,"B  BACK     START  CLOSE");
}
