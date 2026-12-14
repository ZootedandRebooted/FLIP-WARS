// SPDX-License-Identifier: GPL-3.0-only
// Draw in world coordinates with one camera across both sides of a route.
static void curb_can(int x,int feet,int h,int type){
    if(x+h<0||x-h>1024||feet<0||feet-h>768)return;
    blit(rr,waste_can[type],x-h/3,feet-h,h*2/3,h);
}
static void prop(int item,int x,int y,int size){
    if(x+size/2<0||x-size/2>=1024||y<0||y-size>=768)return;
    SDL_Rect src={item%4*312+3,item/4*315+3,305,307};
    SDL_RenderCopy(rr,objects,&src,&(SDL_Rect){x-size/2,y-size,size,size});
}
// Shop nameplates and event posters mount on the facade rather than the road.
static void building_label(int x,int y,const char *label,Color face,Color edge){
    int w=12*(int)strlen(label)+22,l=x-w/2;
    if(l+w<=0||l>=1024||y+25<=0||y>=768)return;
    box(l+2,y+3,w,24,0x231d27);box(l,y,w,24,face);
    box(l,y,w,2,edge);box(l,y+23,w,1,edge);
    box(l+4,y+10,2,2,edge);box(l+w-6,y+10,2,2,edge);
    print_at(l+11,y+5,2,PAPER,"%s",label);
}
static void sign_arrow(int x,int y,int dir,Color c){
    if(dir==LEFT||dir==RIGHT){
        int s=dir==LEFT?-1:1;box(x-8,y-1,17,3,c);
        for(int i=0;i<6;i++)box(x+s*(8-i)-1,y-i,3,2*i+1,c);
    }else{
        int s=dir==DOWN?1:-1;box(x-1,y-8,3,17,c);
        for(int i=0;i<6;i++)box(x-i,y+s*(8-i)-1,2*i+1,3,c);
    }
}
// Reflective directional blade with a white border, real arrow, and galvanized pole.
static void waypost(int x,int foot,const char *label,bool warning){
    int n=(int)strlen(label),dir=0;
    if(n>2&&label[0]=='<'&&label[1]==' '){label+=2;n-=2;dir=LEFT;}
    else if(n>2&&label[n-2]==' '&&label[n-1]=='>'){n-=2;dir=RIGHT;}
    else if(!strncmp(label,"UP / ",5)){label+=5;n-=5;dir=UP;}
    else if(!strncmp(label,"SOUTH / ",8)){label+=8;n-=8;dir=DOWN;}
    int w=12*n+(dir?47:22),l=x-w/2,y=foot-110;
    if(l+w<0||l>=1024||foot<0||y>=768)return;
    Color border=0xe4eee1,face=warning?0x57401d:0x175e43;
    fill(x-10,foot-2,22,5,INK,95);
    box(x-3,y-3,6,foot-y+2,0x424b55);box(x-2,y-3,2,foot-y+2,0x96a5ac);
    for(int k=y+35;k<foot-8;k+=12)box(x,k,1,2,0x2f3a43);
    box(l+2,y+3,w,26,0x1a2f29);box(l,y,w,26,border);box(l+2,y+2,w-4,22,face);
    box(l+5,y+12,2,2,0x92b6a1);box(l+w-7,y+12,2,2,0x92b6a1);
    if(dir)sign_arrow(dir==RIGHT?l+w-19:l+19,y+13,dir,border);
    print_at(l+((dir&&dir!=RIGHT)?35:11),y+6,2,border,"%.*s",n,label);
}
static void map_key(int x,int y,const char *label,Color face,Color edge){
    box(x,y,15,13,edge);box(x+2,y+2,11,9,face);
    print_at(x+24,y,2,PAPER,"%s",label);
}
static void route_wayfinding(const Actor *a,bool posts){
    if(!active||roaming()||!active->p.won)return;
    int left=vx(a,735),right=vx(a,1040);
    if(!posts){
        if(left<1024&&right>0)for(int j=left;j<right;j+=41){
            box(j,vy(a,565),18,3,0xb89055);box(j,vy(a,604),18,3,0xb89055);
        }
        return;
    }
    if(active->p.bike){
        waypost(vx(a,735),vy(a,542),"UP / UPTOWN",false);
        waypost(vx(a,603),vy(a,829),"< WEST MARKET",false);
        waypost(vx(a,1315),vy(a,628),"RAIL YARD >",false);
    }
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
static const Color city_colors[8]={GOLD,0x76cffc,0xfe8670,0xed91ff,MINT,0xff9b42,0xff7061,0xffd877};
static void avenue(Game *g,int n,int x,int y){
    Venue *v=venues+n;
    Color trim=city_colors[n];
    int type=v->district;
    int tick=g->tick;
    backdrop(g,n,x,y,trim);
    if(roaming()){
        railway(x,y-30,CITY_W,tick,true,false);
        // Close the north end of the co-op blocks at the shared boundary.
        for(int i=0;i<12;i++)tenement(n+i,x+i*214,y+397,214,293);
    }
    local_flavor(g,n,x,y,trim);
    for(int i=0;i<2;i++){
        int left=x+(i?2336:0);
        edge_stones(left,y+563,224);edge_stones(left,y+731,224);
        prop(4,left+188,y+552,172);
        if(roaming()){waypost(left+97,y+547,"CITY TOUR",false);}
        else if(i&&n>=g->p.medals){
            prop(10,left+105,y+546,147);waypost(left+108,y+474,"WIN TO OPEN",false);
        }else{
            waypost(left+97,y+544,i?n==7?"HOME >":"EAST >":n?"< WEST":"< HOME",false);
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
        building_label(xx,y+365,club?v->name:lot==8?"MACHINES":lot==9?"THREAD HOUSE":"BARBERSHOP",0x25334a,club?trim:0xbdb6a7);
        if(club)for(int j=-1;j<=1;j+=2){
            prop(4,xx+j*199,y+496,182);lamp(rr,xx+j*199,y+352,43,90);
        }
        for(int j=0;j<2;j++){
            int left=xx-236+j*422;
            if(!club){prop(j?8:n==5?9:n==4?11:6,left,y+484,j?101:125);
                if(j==1)curb_can(left-62,y+481,56,(n+i)%2);}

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
    street_edge(n,x,y,tick);
    if(detour(n)){
        int bx=x+detour(n);
        for(int i=0;i<5;i++)prop(i%2?11:10,bx,y+530+78*i,123);
        waypost(bx-112,y+516,"DETOUR",true);
    }
    if(!roaming()){
        // The dashed edge exactly spans the risky strip. Leave the walking
        // line and the crosswalks free of floating labels.
        for(int u=350;u<2200;u+=53){
            if(abs(u-896)<64||abs(u-1664)<64)continue;
            box(x+u,y+623,22,3,GOLD);box(x+u,y+692,22,3,GOLD);
        }
    }
    prop(7,x+470,y+1326,161);building_label(x+470,y+1170,"VEE / STUDIO",0x25334a,MINT);
    fan(cast,(n+4)%12,x+1280,y+1260,123+abs(tick%36-18)/6,g->page==MEET&&g->d->inside.x<1280);
    prop(13,x+1280,y+1330,146);
    building_label(x+1280,y+1152,"STREET SET",0x25334a,trim);
    prop(11,x+2080,y+1321,170);
    if(!roaming()&&!(g->p.flags&(FOUND<<n)))building_label(x+2080,y+1154,"SAMPLE CRATES",0x25334a,trim);
    if(roaming())prop(n%2?14:6,x+865,y+1542,180);
    if(roaming())prop(n==5?9:n%2?12:15,x+1690,y+1560,186);
    for(int i=0;i<4;i++){
        int u=249+i*685+(i>=2?40:0);
        if(abs(u-footbridge(n,0))<139||abs(u-footbridge(n,1))<139||(!roaming()&&abs(u-local_bridge(n))<130))continue;
        prop(type,x+u,y+1164,153);
    }
}
static void city_scene(Game *g){
    Actor *a=&g->d->inside;Career *p=&g->p;int n=p->station;
    Color trim=city_colors[n];
    int ox=512-a->x,oy=449-a->y;
    if(roaming()&&!n&&ox>0)ox=0;
    if(roaming()&&n==7&&ox+CITY_W<1024)ox=1024-CITY_W;
    box(0,0,1024,768,INK);
    if(roaming()&&ox>0&&n)avenue(g,n-1,ox-CITY_W,oy);
    avenue(g,n,ox,oy);
    if(roaming()&&ox+CITY_W<1024&&n<7)avenue(g,n+1,ox+CITY_W,oy);
    int px=ox+a->x,py=oy+a->y;
    Actor *other=&g->link.peer;
    if(roaming()&&other->y<=a->y)friend_sprite(rr,other,0,ox+other->x,oy+other->y,110);
    if(p->riding)ride(rr,px,py,127,a->dir,g->spin);
    else hero(rr,a,px,py,110);
    if(roaming()&&other->y>a->y)friend_sprite(rr,other,0,ox+other->x,oy+other->y,110);
    if(!roaming()){
        if(g->page==EXPLORE&&!g->menu.active){
            street_plan(g,n,931,21,72,96,false);
            int w=12*(int)strlen(venues[n].area)+129;
            fill(16,76,w,32,INK,222);
            print_at(30,85,2,trim,"%02d  %s",n+1,venues[n].area);
            print_at(w-36,85,2,GOLD,"%d/8",p->medals);
        }
        return;
    }
    // Co-op stays within the bounds understood by both clients.
    fill(870,16,138,84,INK,222);
    print_at(880,25,2,trim,"%s",venues[n].area);
    for(int i=0;i<2;i++){
        box(878,52+i*29,122,9,0x756c8d);
        box(876+footbridge(n,i)*122/CITY_W,59,5,23,PAPER);
    }
    for(int i=0;i<3;i++)box(898+37*i,45,8,7,city_lot(n,i)==n?GOLD:PAPER);
    if(detour(n))box(876+detour(n)*122/CITY_W,43,5,18,HOT);
    box(875+other->x*122/CITY_W,48+(other->y-CITY_TOP)*39/(CITY_BOTTOM-CITY_TOP),7,7,MINT);
    compass(rr,878+a->x*122/CITY_W,51+(a->y-CITY_TOP)*39/(CITY_BOTTOM-CITY_TOP),a->dir);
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
    for(int i=0;i<8;i++)tenement(north?i%2:2+i%5,x+i*240,y+379,241,326);
    if(north){
        for(int i=-1;i<3;i++)blit(rr,shade,400*i,y+85,400,49);
        for(int i=-1;i<3;i++){
            SDL_Rect dst={i*503+(x+g->tick*2%503+1006)%503,y+27,504,103};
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
    boulevard(x,y+625,SIDE_WIDTH,111,-1,-1);
    surface_run(north?PAVERS:TARMAC,x,y+754,SIDE_WIDTH,370);
    for(int i=0;i<7;i++){
        int u=x+120+i*269;
        if(abs(120+i*269-960)<208)continue;
        box(u-108,y+768,3,108,PAPER);
        if(i%4!=0)parked(u,y+882,(int[]){TAXI,SUV,SEDAN,TRUCK}[i%4],north);
    }
    for(int j=0;j<3;j++){
        int xx=x+372+j*588;
        if(xx<-320||xx>1344)continue;
        int lot=north?(int[]){8,1,10}[j]:(int[]){9,2,8}[j];
        SDL_Rect src={lot%4*362+3,lot/4*362+2,356,355};
        blit(rr,shade,xx-155,y+373,310,41);
        SDL_RenderCopy(rr,facades,&src,&(SDL_Rect){xx-147,y+113,294,294});
        building_label(xx,y+329,north?((const char *[]){"MACHINES","NIGHT TRAIN","BARBERSHOP"})[j]:
                       ((const char *[]){"THREAD HOUSE","VINYL ROW","MACHINES"})[j],0x25334a,trim);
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
        prop(north?5:8,xx-218,y+472,north?78:118);
        curb_can(xx+138,y+476,58,(j+north)%2);
    }
    for(int j=0;j<2;j++)garden_light(x+960+(j?135:-135),y+815,167);
    pavement(x+838,y+735,244,340,type);
    for(int i=0;i<7;i++)box(x+854+i*32,y+706,16,64,0xe3c8ab);
    for(int j=0;j<3;j++){
        int left=x+300+452*j;
        for(int z=0;z<7;z++){box(left+58*z,y+578,25,3,GOLD);box(left+58*z,y+658,25,3,GOLD);}
    }
    for(int i=0;i<6;i++){
        box(x+940+i*4,y+808+i*4,8,4,PAPER);
        box(x+980-i*4,y+808+i*4,8,4,PAPER);
    }
    waypost(x+133,y+(north?505:480),north?"< WEST MARKET":"< UPTOWN",false);
    waypost(x+SIDE_WIDTH-143,y+505,north?"RAIL YARD >":"CROSSROADS >",false);
    waypost(x+960,y+799,"SOUTH / CROSSROADS",false);
    if(g->p.riding)ride(rr,x+a->x,y+a->y,126,a->dir,g->spin);
    else indoor_actor(rr,a,x+a->x,y+a->y,110);
    if(g->page==EXPLORE&&!g->menu.active){
        fill(16,76,182,32,INK,223);print_at(30,85,2,trim,north?"UPTOWN":"WEST MARKET");
        fill(888,16,120,48,INK,222);
        box(895,36,106,10,0x918892);box(941,46,14,13,0x918892);
        for(int k=0;k<3;k++)box(909+34*k,24,10,9,k==1?GOLD:MINT);
        compass(rr,895+a->x*106/SIDE_WIDTH,29+(a->y-412)*29/426,a->dir);
    }
}
