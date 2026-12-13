// SPDX-License-Identifier: GPL-3.0-only
// Draw in world coordinates with one camera across both sides of a route.
static void prop(int item,int x,int y,int size){
    if(x+size/2<0||x-size/2>=1024||y<0||y-size>=768)return;
    SDL_Rect src={item%4*312+3,item/4*315+3,305,307};
    SDL_RenderCopy(rr,objects,&src,&(SDL_Rect){x-size/2,y-size,size,size});
}
static void plaque(int x,int y,const char *s,Color c){
    int w=(int)strlen(s)*12+28;
    if(x+w<0||x-w>1024||y<0||y>805)return;
    fill(x-w/2,y-34,w,33,INK,238);box(x-w/2,y-3,w,2,c);
    print_at(x-w/2+14,y-25,2,c,"%s",s);
}
static void pavement(int x,int y,int w,int h,int type){
    const int s=192;
    SDL_Rect clip={x,y,w,h};SDL_RenderSetClipRect(rr,&clip);
    SDL_Rect src={type%2*724+214,type/2*543+232,214,143};
    for(int i=0;i<w;i+=s)for(int j=0;j<h;j+=144){
        int xx=x+i,yy=y+j;if(xx+s<0||xx>1024||yy+144<0||yy>768)continue;
        SDL_RenderCopyEx(rr,squares,&src,&(SDL_Rect){xx,yy,s,144},0,NULL,
            (SDL_RendererFlip)(((i/s)&1)|(((j/144)&1)<<1)));
    }
    SDL_RenderSetClipRect(rr,NULL);
}
static void edge_stones(int x,int y,int w){
    box(x,y,w,20,0x151730);box(x,y+3,w,10,0x746782);
    for(int i=0;i<w;i+=48){
        if(x+i< -48||x+i>1024)continue;
        box(x+i,y+2,45,3,0xd6b796);box(x+i,y+5,3,9,0x363045);
    }
}
static void footway(int x,int y,Color rail){
    box(x-108,y,216,222,INK);box(x-94,y,188,222,0x653e42);
    for(int j=0;j<12;j++){
        box(x-94,y+j*18,188,15,j%3==1?0xbc7950:0x9e654a);
        box(x-94,y+j*18,188,3,0xe49c59);
        box(x-66+j%3*28,y+9+j*18,59,2,0x805143);
    }
    for(int s=-1;s<2;s+=2){
        int xx=x+s*100;box(xx-7,y-14,14,241,INK);box(xx-4,y-14,7,241,rail);
        for(int j=0;j<4;j++){
            box(xx-10,y-16+j*72,20,22,INK);box(xx-8,y-14+j*72,16,10,rail);
            box(xx-6,y-13+j*72,12,4,PAPER);
        }
    }
}
static void avenue(Game *g,int n,int x,int y){
    Venue *v=venues+n;
    Color trim=(Color[]){GOLD,0x76cffc,0xfe8670,0xed91ff,MINT,0xff9b42,0xff7061,0xffd877}[n];
    int type=v->district;
    int tick=g->tick;
    // Rear skyline and overhead railway. The train runs in world space.
    box(x,y,CITY_W,404,0x2a203f);
    for(int i=0;i<16;i++){
        int l=x+i*160;if(l< -160||l>1024)continue;
        SDL_Rect src={type%2*724+(i%3)*190,type/2*543,186,182};
        SDL_RenderCopy(rr,squares,&src,&(SDL_Rect){l,y,161,385});
    }
    if(y+216>0){
        for(int i=-1;i<6;i++){
            int pos=x+i*428+(tick*3)%428;
            if(pos< -428||pos>1024)continue;
            SDL_RenderSetClipRect(rr,&(SDL_Rect){x,y,2560,208});
            SDL_RenderCopy(rr,fleet,motors+TRAIN,&(SDL_Rect){pos,y+60,429,99});
            SDL_RenderSetClipRect(rr,NULL);
        }
        box(x,y+152,CITY_W,27,INK);box(x,y+154,CITY_W,4,trim);
        for(int i=0;i<32;i++)box(x+i*80,y+163,74,9,0x454256);
    }
    // Three lots on the high street, and a promenade on the far bank.
    pavement(x+221,y+371,2118,487,type);
    pavement(x+221,y+1045,2118,548,(n%2)?(type+1)%4:type);
    edge_stones(x+221,y+846,2118);edge_stones(x+221,y+1040,2118);
    for(int i=0;i<2;i++){
        int bx=x+footbridge(n,i);
        if(bx>=-118&&bx<=1142)footway(bx,y+845,trim);
    }
    for(int i=0;i<2;i++){
        int left=x+(i?2336:0);
        pavement(left,y+535,224,235,type);
        edge_stones(left,y+526,224);edge_stones(left,y+767,224);
        prop(4,left+125,y+552,172);
        if(roaming()){plaque(left+97,y+472,"CITY TOUR",trim);}
        else if(i&&n>=g->p.medals){
            prop(10,left+105,y+546,147);plaque(left+108,y+410,"WIN TO OPEN",HOT);
        }else{
            plaque(left+97,y+472,i?n==7?"HOME >":"EAST >":n?"< WEST":"< HOME",trim);
        }
    }
    for(int i=0;i<3;i++){
        int xx=x+512+768*i,lot=city_lot(n,i);
        if(xx< -300||xx>1324)continue;
        bool club=lot==n;
        int w=club?389:322;
        SDL_Rect src={lot%4*362+3,lot/4*362+2,356,355};
        blit(rr,shade,xx-w/2,y+433,w,48);
        SDL_RenderCopy(rr,facades,&src,&(SDL_Rect){xx-w/2,y+475-w,w,w});
        lamp(rr,xx,y+433,61,92+abs(tick%70-35));
        plaque(xx,y+481,club?v->name:lot==8?"MACHINES":lot==9?"THREAD HOUSE":"BARBERSHOP",club?trim:PAPER);
        if(club)for(int j=-1;j<=1;j+=2){
            prop(4,xx+j*199,y+496,182);lamp(rr,xx+j*199,y+352,43,90);
        }
        for(int j=0;j<2;j++){
            int left=xx-236+j*422;
            if(!club)prop(j?8:n==5?9:n==4?11:6,left,y+492,j?101:125);
        }
        int walk=(tick*2+337*i+66*n)%676;
        int px=xx+(walk<338?walk:676-walk)-170;
        SDL_Rect frame={(int[]){86,417,696,1048}[(tick/8)%4],14,(int[]){178,120,191,117}[(tick/8)%4],285};
        if((i+n)%2)frame=(SDL_Rect){(int[]){79,395,699,1026}[(tick/8)%4],326,(int[]){196,157,190,157}[(tick/8)%4],293};
        int wid=frame.w*89/frame.h;
        int py=y+580;
        blit(rr,shade,px-wid/2,py-4,wid,9);
        SDL_RenderCopyEx(rr,locals,&frame,&(SDL_Rect){px-wid/2,py-89,wid,89},0,NULL,walk>=338?SDL_FLIP_HORIZONTAL:0);
        fan(cast,(i*4+n)%12,xx-178,y+778-abs(tick%73-36)/7,98,0);
        fan(party,(n+2+i*3)%12,xx+196,y+773-abs((tick+33)%68-34)/9,105,1);
    }
    for(int i=0;i<2;i++){
        int xx=x+896+768*i;
        prop(type,xx,y+495,260);prop(8,xx-85,y+496,81);
    }
    for(int i=0;i<9;i++){
        int xx=x+290+i*246;
        if(abs(xx-x-footbridge(n,0))>152&&abs(xx-x-footbridge(n,1))>152){
            prop(i%3==1?5:8,xx,y+853,i%3==1?80:97);
        }
        prop((i==3||i==6)?4:type,xx,y+1684,222);
    }
    if(detour(n)){
        int bx=x+detour(n);
        for(int i=0;i<5;i++)prop(i%2?11:10,bx,y+530+78*i,123);
        plaque(bx,y+418,"DETOUR",GOLD);
    }
    prop(7,x+470,y+1326,161);plaque(x+470,y+1184,"MISS VEE",MINT);
    prop(13,x+1280,y+1330,146);
    fan(cast,(n+4)%12,x+1280,y+1241-abs(tick%36-18)/3,119,0);
    plaque(x+1280,y+1114,"STREET SET",GOLD);
    prop(11,x+2080,y+1321,170);
    if(!roaming()&&!(g->p.flags&(FOUND<<n)))plaque(x+2080,y+1150,"DIG HERE",GOLD);
    prop(n%2?14:6,x+865,y+1542,180);
    prop(n==5?9:n%2?12:15,x+1690,y+1560,186);
    for(int i=0;i<4;i++){
        int xx=x+249+i*685;
        if(i>=2)xx+=40;
        prop(type,xx,y+1164,153);
    }
}
static void city_scene(Game *g){
    Actor *a=&g->d->inside;Career *p=&g->p;int n=p->station;
    int ox=512-a->x,oy=449-a->y;
    if(!n&&ox>0)ox=0;
    if(n==7&&ox+CITY_W<1024)ox=1024-CITY_W;
    // Both banks scroll together, with moving highlights on the water.
    box(0,0,1024,768,0x18344d);
    int off=(ox+g->tick/3)%96;
    for(int j=0;j<36;j++){
        int row=j*23+oy%23;
        if(row<oy+358)continue;
        for(int i=-1;i<12;i++){
            int x=i*96+off+((j*71)%44);
            box(x,row,23+i%3*8,3,j%3?0x366d8e:0x338c94);
            box(x+32,row+4,34,2,0x396c85);
        }
    }
    if(ox>0&&n)avenue(g,n-1,ox-CITY_W,oy);
    avenue(g,n,ox,oy);
    if(ox+CITY_W<1024&&n<7)avenue(g,n+1,ox+CITY_W,oy);
    int px=ox+a->x,py=oy+a->y;
    Actor *other=&g->link.peer;
    if(roaming()&&other->y<=a->y)friend_sprite(rr,other,ox+other->x,oy+other->y,110);
    if(p->riding)ride(rr,px,py,127,a->dir,g->spin);
    else hero(rr,a,px,py,110);
    if(roaming()&&other->y>a->y)friend_sprite(rr,other,ox+other->x,oy+other->y,110);
    int w=(int)strlen(venues[n].area)*18+54;
    fill(1000-w,19,w,55,INK,238);print_at(1023-w,35,3,GOLD,"%s",venues[n].area);
    if(!roaming()){fill(17,110,379,38,INK,225);print_at(30,122,2,MINT,"R%02d   %s   %d / 8",n+1,venues[n].name,p->medals);}
    // Miniature street plan with live marker, bridges and doors.
    fill(793,90,207,110,INK,211);
    for(int i=0;i<2;i++){
        box(803,111+i*56,187,14,0x756c8d);
        box(803+footbridge(n,i)*185/CITY_W,123,7,45,0xbab1d0);
    }
    for(int i=0;i<3;i++)box(835+55*i,101,12,12,city_lot(n,i)==n?GOLD:PAPER);
    if(detour(n))box(801+detour(n)*185/CITY_W,105,5,26,HOT);
    if(roaming())box(800+other->x*182/CITY_W,111+(other->y-460)*64/1020,10,10,MINT);
    marker(rr,805+a->x*182/CITY_W,116+(a->y-460)*64/1020,a->dir);
}
