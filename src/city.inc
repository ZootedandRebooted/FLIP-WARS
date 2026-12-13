// SPDX-License-Identifier: GPL-3.0-only
// Draw in world coordinates with one camera across both sides of a route.
static void flyer(int x,int y,int phase){
    // Wheat-pasted flyer and speaker stacks mark a cypher from either end.
    if(x< -64||x>1088||y<0||y>880)return;
    box(x-25,y-66,50,66,INK);box(x-21,y-62,42,58,GOLD);
    box(x-16,y-58,32,14,HOT);box(x-16,y-40,32,32,INK);
    int bounce=abs(phase%24-12)/3;
    box(x-10-bounce,y-34-bounce,20+2*bounce,20+2*bounce,PLUM);
    box(x-6,y-30,12,12,MINT);
    for(int i=0;i<3;i++)box(x-11+8*i,y-55,4,7,PAPER);
}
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
#include "blocks_art.inc"
static void avenue(Game *g,int n,int x,int y){
    Venue *v=venues+n;
    Color trim=(Color[]){GOLD,0x76cffc,0xfe8670,0xed91ff,MINT,0xff9b42,0xff7061,0xffd877}[n];
    int type=v->district;
    int tick=g->tick;
    if(roaming()){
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
    }else district_art(g,n,x,y,trim);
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
        Actor local=city_walker(n,i,tick);
        int pose=local.walk;
        if(g->page==CONVERSE&&g->speaker==3*i){
            pose=0;local.dir=g->d->inside.x<local.x?LEFT:RIGHT;
        }
        SDL_Rect frame={(int[]){86,417,696,1048}[pose],14,(int[]){178,120,191,117}[pose],285};
        if((i+n)%2)frame=(SDL_Rect){(int[]){79,395,699,1026}[pose],326,(int[]){196,157,190,157}[pose],293};
        standing(locals,frame,x+local.x,y+local.y,89,local.dir==LEFT);
        fan(cast,(i*4+n)%12,xx-178,y+778,96+abs(tick%73-36)/10,g->page==CONVERSE&&g->speaker==3*i+1&&g->d->inside.x<512+768*i-178);
        fan(party,(n+2+i*3)%12,xx+196,y+773,103+abs((tick+33)%68-34)/12,g->page!=CONVERSE||g->speaker!=3*i+2||g->d->inside.x<512+768*i+196);
    }
    if(roaming())for(int i=0;i<2;i++){
        int xx=x+896+768*i;
        prop(type,xx,y+495,260);prop(8,xx-85,y+496,81);
    }
    for(int i=0;i<9;i++){
        int xx=x+290+i*246;
        if(abs(xx-x-footbridge(n,0))>152&&abs(xx-x-footbridge(n,1))>152){
            prop(i%3==1?5:8,xx,y+853,i%3==1?80:97);
        }
        if(roaming())prop((i==3||i==6)?4:type,xx,y+1684,222);
    }
    if(detour(n)){
        int bx=x+detour(n);
        for(int i=0;i<5;i++)prop(i%2?11:10,bx,y+530+78*i,123);
        plaque(bx,y+418,"DETOUR",GOLD);
    }
    if(!roaming()){
        const char *style=((const char *[]){"BOOM BAP","DRILL","JERSEY CLUB"})[n%3];
        for(int j=0;j<3;j++){
            int left=x+378+768*j;
            for(int z=0;z<8;z++){
                box(left+60*z,y+623,25,3,GOLD);box(left+60*z,y+692,25,3,GOLD);
            }
            plaque(left+210,y+665,style,GOLD);flyer(left+380,y+617,tick);
        }
    }
    prop(7,x+470,y+1326,161);plaque(x+470,y+1184,"VEE / STUDIO",MINT);
    fan(cast,(n+4)%12,x+1280,y+1260,123+abs(tick%36-18)/6,g->page==MEET&&g->d->inside.x<1280);
    prop(13,x+1280,y+1330,146);
    plaque(x+1280,y+1114,"STREET SET",GOLD);
    prop(11,x+2080,y+1321,170);
    if(!roaming()&&!(g->p.flags&(FOUND<<n)))plaque(x+2080,y+1150,"DIG HERE",GOLD);
    if(roaming())prop(n%2?14:6,x+865,y+1542,180);
    if(roaming())prop(n==5?9:n%2?12:15,x+1690,y+1560,186);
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
    if(roaming()&&ox>0&&n)avenue(g,n-1,ox-CITY_W,oy);
    avenue(g,n,ox,oy);
    if(roaming()&&ox+CITY_W<1024&&n<7)avenue(g,n+1,ox+CITY_W,oy);
    int px=ox+a->x,py=oy+a->y;
    Actor *other=&g->link.peer;
    if(roaming()&&other->y<=a->y)friend_sprite(rr,other,0,ox+other->x,oy+other->y,110);
    if(p->riding)ride(rr,px,py,127,a->dir,g->spin);
    else hero(rr,a,px,py,110);
    if(roaming()&&other->y>a->y)friend_sprite(rr,other,0,ox+other->x,oy+other->y,110);
    int w=(int)strlen(venues[n].area)*18+54;
    fill(1000-w,19,w,55,INK,238);print_at(1023-w,35,3,GOLD,"%s",venues[n].area);
    if(!roaming()){fill(17,110,379,38,INK,225);print_at(30,122,2,MINT,"R%02d   %s   %d / 8",n+1,venues[n].name,p->medals);}
    // Miniature street plan with live marker, bridges and doors.
    if(!roaming()){
        street_plan(g,n,838,94,148,166,false);
        fill(829,271,166,36,INK,230);print_at(846,282,2,MINT,"MAP THEN Y");
        return;
    }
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

// West Market and Uptown. The player can turn at either end of the avenue,
// ride down the south ramp, or step up to any of the three counters.
static int road_camera(int x){return x<512?0:x>SIDE_WIDTH-512?1024-SIDE_WIDTH:512-x;}
static void side_scene(Game *g){
    Actor *a=&g->d->inside;
    bool north=g->d->room==UPTOWN;
    int x=road_camera(a->x),y=0;
    if(a->y>551)y=551-a->y;
    else if(a->y<480)y=480-a->y;
    Color trim=north?MINT:GOLD;
    box(0,0,1024,768,north?0x1c1536:0x4a2945);
    int type=north?1:3;
    for(int i=0;i<10;i++){
        int xx=x+i*192;
        SDL_Rect src={type%2*724+i%3*182,type/2*543,187,181};
        SDL_RenderCopy(rr,squares,&src,&(SDL_Rect){xx,y-80,193,500});
    }
    if(north){
        for(int i=-1;i<3;i++)blit(rr,shade,400*i,y+85,400,49);
        for(int i=-1;i<3;i++){
            SDL_Rect dst={i*503+g->tick*2%503,y+27,504,103};
            SDL_RenderCopy(rr,fleet,motors+TRAIN,&dst);
        }
        box(0,y+122,1024,16,INK);box(0,y+123,1024,3,trim);
    }else for(int i=0;i<48;i++){
        int xx=x+40*i,yy=y+93+((i%12)*(12-i%12));
        box(xx,yy,40,3,INK);box(xx+2,yy,3,10,INK);
        box(xx,yy+9,8,10,i%2?GOLD:PAPER);lamp(rr,xx+4,yy+14,22,112);
    }
    pavement(x,y+353,SIDE_WIDTH,410,type);
    edge_stones(x,y+494,SIDE_WIDTH);edge_stones(x,y+737,SIDE_WIDTH);
    box(0,y+514,1024,223,north?0x232336:0x483744);
    for(int i=0;i<30;i++){
        int u=x+i*68;
        box(u,y+618,39,4,0xb7895b);box(u,y+628,39,3,0xb7895b);
        box(u+25,y+690+(i*33)%29,20,2,north?0x3d3b51:0x5b434a);
        box(u+4,y+545+(i*13)%55,36,2,north?0x35324a:0x553f44);
    }
    for(int j=0;j<3;j++){
        int xx=x+372+j*588;
        if(xx<-320||xx>1344)continue;
        int lot=north?(int[]){8,1,10}[j]:(int[]){9,2,8}[j];
        SDL_Rect src={lot%4*362+3,lot/4*362+2,356,355};
        blit(rr,shade,xx-155,y+373,310,41);
        SDL_RenderCopy(rr,facades,&src,&(SDL_Rect){xx-147,y+113,294,294});
        plaque(xx,y+411,north?((const char *[]){"MACHINES","NIGHT TRAIN","BARBERSHOP"})[j]:
                       ((const char *[]){"THREAD HOUSE","VINYL ROW","MACHINES"})[j],trim);
        if(j==1){
            standing(cast,artists[north?4:7],xx-109,y+423,103,false);
            if(!north)prop(11,xx+116,y+431,117);
        }
        prop(4,xx+207,y+451,178);lamp(rr,xx+207,y+318,49,94);
        int t=(g->tick+131*j)%388;
        int walk=t<176?t:t<194?176:t<370?370-t:0;
        int pos=walk*2-176;
        SDL_Rect f=walks[(j+north)%4][3+(walk/17)%3];
        SDL_Texture *tex=((SDL_Texture *[]){flex,producer,fade,bob})[(j+north)%4];
        standing(tex,f,xx+pos,y+487,80,t>=194);
        prop(north?5:8,xx-218,y+472,118);
    }
    for(int j=0;j<8;j++){
        int xx=x+120+j*240;
        prop(j%2?8:4,xx,y+861,150);
    }
    pavement(x+838,y+735,244,340,type);
    for(int i=0;i<7;i++)box(x+854+i*32,y+706,16,64,0xe3c8ab);
    for(int j=0;j<3;j++){
        int left=x+300+452*j;
        for(int z=0;z<7;z++){box(left+58*z,y+578,25,3,GOLD);box(left+58*z,y+658,25,3,GOLD);}
        flyer(left+350,y+570,g->tick);
        plaque(left+166,y+626,north?"DRILL CYPHER":"BOOM BAP",GOLD);
    }
    plaque(x+960,y+889,"DOWN / CROSSROADS",trim);
    plaque(x+133,y+500,north?"< WEST MARKET":"< UPTOWN",trim);
    plaque(x+SIDE_WIDTH-125,y+500,north?"RAIL YARD >":"CROSSROADS >",trim);
    if(g->p.riding)ride(rr,x+a->x,y+a->y,126,a->dir,g->spin);
    else indoor_actor(rr,a,x+a->x,y+a->y,110);
    fill(709,18,294,57,INK,232);print_at(740,36,3,trim,north?"UPTOWN":"WEST MARKET");
    box(723,83,265,5,INK);box(724+a->x*254/SIDE_WIDTH,80,9,11,trim);
}
