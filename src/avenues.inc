// SPDX-License-Identifier: GPL-3.0-only
// Clip the texture itself at the ends of a run. Never reset the renderer's
// viewport (dialogue zoom and co-op seams can both be active).
static void surface_run(int type,int x,int y,int w,int h){
    if(x>=1024||y>=768||x+w<=0||y+h<=0)return;
    for(int j=y<0?-y/128*128:0;j<h&&y+j<768;j+=128)
        for(int i=x<0?-x/128*128:0;i<w&&x+i<1024;i+=128){
            int dw=SDL_min(w-i,128),dh=SDL_min(h-j,128);
            SDL_RenderCopy(rr,surfaces,&(SDL_Rect){type*64,0,(dw+1)/2,(dh+1)/2},
                &(SDL_Rect){x+i,y+j,dw,dh});
        }
}
static void tenement(int n,int x,int bottom,int w,int h){
    if(x>=1024||x+w<0||bottom<0||bottom-h>=768)return;
    SDL_RenderCopy(rr,masonry,&(SDL_Rect){112*(n&7),0,112,144},&(SDL_Rect){x,bottom-h,w,h});
}
static void crosswalk(int x,int y,int width){
    if(x< -175||x>1199||y< -110||y>878)return;
    for(int k=-3;k<=3;k++){
        int dy=k*width/7;
        box(x-43,y+dy-width/24,86,width/13,0xd2c8b3);
        box(x-21+3*k,y+dy,4,2,0x8e8381);
    }
}
static void lane(int x,int top,int length,int half){
    if(x+half<0||x-half>1024||top>768||top+length<0)return;
    box(x-half-6,top,2*half+12,length,0x706377);
    box(x-half-4,top,2*half+8,length,0xd0b0a0);
    surface_run(TARMAC,x-half,top,half*2,length);
    for(int j=15;j<length-55;j+=84)box(x-2,top+j,4,36,0xbba887);
    for(int j=-1;j<=1;j+=2)box(x+j*(half-5),top,2,length,0x908383);
}
static void boulevard(int x,int y,int w,int half,int west,int east){
    if(y< -120||y>890)return;
    box(x,y-half-8,w,half*2+16,0x483748);
    box(x,y-half-6,w,half*2+10,0xc6a893);
    surface_run(TARMAC,x,y-half,w,half*2);
    for(int i=0;i<w;i+=48){
        int xx=x+i;
        if(xx< -64||xx>=1024)continue;
        if((west>=0&&abs(i-west)<82)||(east>=0&&abs(i-east)<82)){
            surface_run(TARMAC,xx,y-half-8,SDL_min(48,w-i),2*half+16);
            continue;
        }
        for(int side=-1;side<2;side+=2){
            box(xx,y+side*(half-6),SDL_min(47,w-i),2,0x958994);
            box(xx,y+side*(half+3),3,3,0x615267);
        }
        if(i%96==0&&i+44<w){
            box(xx,y-4,43,3,0xe5aa50);box(xx,y+3,43,3,0xf0bb5f);
        }
        if(i%384==144){
            int dy=y+half-19;
            box(xx,dy,38,13,0x171828);
            for(int k=0;k<7;k++)box(xx+3+5*k,dy,2,13,0x575468);
        }
    }
    if(west>=0)crosswalk(x+west,y,half*2-12);
    if(east>=0)crosswalk(x+east,y,half*2-12);
}
static void garden_light(int x,int y,int size){
    if(x< -80||x>1104||y<0||y-size>768)return;
    prop(4,x,y,size);lamp(rr,x,y-size*78/100,size/3,145);
}
static void canal(int x,int y,int w,int h,int tick,Color tint_){
    surface_run(BASIN,x,y,w,h);
    for(int j=SDL_max(0,-y-16)/16*16;j<h&&j+y<768;j+=16){
        int v=y+j;if(v< -9||v>=768)continue;
        for(int k=SDL_max(0,-x-110)/110*110;k<w&&x+k<1024;k+=110){
            int u=x+k+(tick/5+(int)(chip(k,j,3)%79))%79;
            if(u< -62||u>=1024||u+33>x+w)continue;
            fill(u,v,18+((k+j)%17),3,j%48?0x75a1b7:tint_,106);
            fill(u+9,v+5,16,2,0x8fbcd2,63);
        }
    }
}
// Lamps, rails and sidings sit behind the walkable decks.
static void railway(int x,int y,int w,int tick,bool train,bool reverse){
    surface_run(BALLAST,x,y,w,192);
    for(int k=SDL_max(0,-x-30)/30*30;k<w&&k+x<1024;k+=30){
        if(x+k< -23||x+k>1024)continue;
        box(x+k,y+35,18,121,0x1b1624);box(x+k+2,y+36,14,116,0x634447);
        box(x+k+2,y+36,3,116,0x825855);
        for(int i=0;i<2;i++)box(x+k+5,y+52+i*70,7,18,0x28212e);
    }
    for(int j=0;j<2;j++){
        int t=y+57+j*70;
        box(x,t,w,13,0x14121f);box(x,t,w,7,0x6d6976);box(x,t,w,3,0xb5acaa);
        box(x,y+j*188,w,4,0x161423);
    }
    if(!train)return;
    SDL_RenderSetClipRect(rr,&(SDL_Rect){x,y,w,192});
    int period=3200,phase=(reverse?-tick:tick)*3%period;
    int start=phase+(512-x-phase)/period*period;
    for(int j=-1;j<=1;j++)for(int k=0;k<3;k++){
        int u=x+start+j*period+k*576;
        if(u< -579||u>1024)continue;
        blit(rr,shade,u,y+102,572,58);
        SDL_RenderCopy(rr,fleet,motors+TRAIN,&(SDL_Rect){u,y+12,577,132});
    }
    SDL_RenderSetClipRect(rr,NULL);
}
static void string_lights(int x,int y,int width,Color color){
    if(y< -42||y>768||x>1024||x+width<0)return;
    int size=width/16;
    for(int i=0;i<16;i++){
        int u=x+i*size,h=y+i*(15-i)/3;
        box(u,h,size+1,4,INK);
        if(i%2==0){
            box(u,h,3,9,INK);box(u-4,h+8,11,12,color);
            box(u-2,h+9,6,7,PAPER);lamp(rr,u+1,h+13,24,105);
        }
    }
}
static void court(int x,int y,int w,int h){
    surface_run(BLACKTOP,x,y,w,h);
    Color chalk=0xe2c495;
    box(x+10,y+10,w-20,h-20,0x904530);
    for(int s=0;s<2;s++){
        box(x+15,y+15+s*(h-32),w-28,3,chalk);
        box(x+14+(w-31)*s,y+15,3,h-28,chalk);
    }
    box(x+w/2-67,y+16,134,112,chalk);box(x+w/2-64,y+18,128,107,0x305c60);
    for(int i=0;i<=68;i++){
        double t=i*3.14159265/68.;
        box(x+w/2-3+(int)(65*cos(t)),y+126+(int)(37*sin(t)),6,3,chalk);
        box(x+w/2-5+(int)(159*cos(t)),y+64+(int)(147*sin(t)),10,8,chalk);
    }
    prop(9,x+w/2,y+78,154);
}
static void waterfront(Game *g,int n,int x,int y,Color trim){
    if(y+1054<0||y+846>768)return;
    int margin=roaming()?0:640;
    canal(x-margin,y+856,CITY_W+2*margin,198,g->tick,trim);
    for(int i=0;i<12;i++){
        int cx=x+96+i*219;
        if(cx< -54||cx>1080)continue;
        for(int k=0;k<10;k++){
            int off=(g->tick/8+k*7+i*23)%15;
            fill(cx-13+off,y+871+k*14,25+off*2,4,i%2?trim:0xfdaa60,132-k*11);
        }
    }
    edge_stones(x-margin,y+846,CITY_W+2*margin);edge_stones(x-margin,y+1040,CITY_W+2*margin);
    for(int i=0;i<2;i++){
        int bx=x+footbridge(n,i);
        if(bx>=-118&&bx<=1142)footway(bx,y+845,trim);
    }
    int foot=local_bridge(n);
    if(foot&&!roaming()){
        int px=x+foot;
        surface_run(n==4?BOARDWALK:METAL,px-64,y+845,128,222);
        for(int i=-1;i<=1;i+=2){
            int u=px+i*66;
            box(u-5,y+840,10,225,INK);box(u-3,y+840,5,225,trim);
            for(int j=0;j<3;j++){
                box(u-7,y+839+107*j,14,15,INK);box(u-4,y+841+107*j,8,5,PAPER);
            }
        }
    }
}
static void city_limit(Game *g,int n,int x,int y,bool south,Color trim){
    int gate=sky_gate(south&&n?n-1:n);
    bool open=south||(g->p.flags&(REACHED<<(n+1)));
    int cy=y+(south?TOWN_BOTTOM:TOWN_TOP);
    if(cy< -322||cy>1080)return;
    for(int i=-2;i<14;i++){
        int u=i*224;
        if(u+224<gate-124||u>gate+124)tenement(n+i,x+u,cy+(south?300:0),224,288);
    }
    lane(x+gate,cy-(south?0:460),460,121);
    for(int k=0;k<2;k++){
        int left=x+(k?gate+134:-512),w=k?CITY_W-gate+378:gate+378;
        int top=cy+(south?34:-14);
        box(left,top,w,9,INK);box(left,top+2,w,2,trim);
        for(int i=42;i<w;i+=123){
            if(left+i< -100||left+i>1124)continue;
            if(south)prop((i/123+n)%4,left+i,top+139,164);
            else prop(8,left+i,top+16,115);
        }
        garden_light(x+gate+(k?149:-149),cy+8,171);
    }
    if(!open)prop(10,x+gate,cy-3,128);
    waypost(x+gate+(south?-169:169),cy+(south?122:open?-12:-106),!open?"LINE CLOSED":south?(n?venues[n-1].area:"HOME"):venues[n+1].area,!open);
}
static void district_lot(Game *g,int n,int index,int x,int y,Color trim){
    Parcel b=parcel(n,index);
    int cx=x+b.x,cy=y+b.y;
    if(cx< -300||cx>1324||cy< -60||cy>1190)return;
    int l=cx-b.width/2,t=cy-b.height;
    blit(rr,shade,l-22,cy-28,b.width+44,62);
    if(b.kind==5){
        if(n==5)court(l,t,b.width,b.height);
        else{
            surface_run(TURF,l,t,b.width,b.height);
            surface_run(PAVERS,cx-78,t+38,156,b.height-38);
            surface_run(BOARDWALK,l+12,cy-104,b.width-24,104);
            prop(15,cx,t+146,169);
        }
        for(int j=-1;j<=1;j+=2){
            prop(n==5?0:(int[]){1,0,3,3,2,0,1,3}[n],cx+j*151,t+136,174);
            fan(party,(n+j+13)%12,cx+j*115,cy-19,95+abs(g->tick%28-14)/4,j>0);
        }
        fan(cast,(n+6)%12,cx,cy-42,119,false);prop(13,cx,cy-6,94);
        waypost(cx-102,t+44,district_labels[b.kind],false);
        return;
    }
    // Set the lit shop flush with the neighbouring row houses.
    int lot=((int[]){11,2,8,10,9})[b.kind];
    SDL_Rect src={lot%4*362+3,lot/4*362+2,356,355};
    tenement(n,l,cy-27,b.width,316);
    SDL_RenderCopy(rr,facades,&src,&(SDL_Rect){cx-181,cy-353,362,362});
    prop((int[]){1,0,3,3,2,0,1,3}[n],cx-167,cy-4,166);
    garden_light(cx+178,cy-6,155);
    lamp(rr,cx,cy-52,66,100+abs(g->tick%80-40));
    if(b.kind==0||b.kind==1)fan(cast,b.kind==0?1:5,cx+106,cy,91,false);
    building_label(cx,cy-145,district_labels[b.kind],0x25334a,trim);
}
static void district_art(Game *g,int n,int x,int y,Color trim){
    for(int side=0;side<2;side++){
        int cy=side?SOUTH_AVE:NORTH_AVE;
        if(side?y+QUAY>884:y+ROUTE_Y<0)continue;
        city_limit(g,n,x,y,side,trim);
        int turn[2];
        for(int col=0;col<2;col++){
            int u=896+768*col;
            turn[col]=cross_lane(n,side,col);
            // The outer legs follow the offsets of actual lots. The inner
            // legs meet the wide high street clear of its three entrances.
            if(side)lane(x+turn[col],y+QUAY,cy-QUAY,64);
            else{
                lane(x+turn[col],y+TOWN_TOP,cy-TOWN_TOP,55);
                lane(x+u,y+cy,ROUTE_Y-cy,87);
            }
        }
        int a=side?turn[0]:896,b=side?turn[1]:1664;
        boulevard(x+64,y+cy,CITY_W-128,86,a-64,b-64);
        if(side)boulevard(x+222,y+QUAY,2116,68,a-222,b-222);
        for(int col=0;col<2;col++){
            int u=side?turn[col]:896+768*col;
            if(!col)garden_light(x+u-113,y+cy-91,154);
            prop(col==0?5:8,x+u+125,y+cy+135,col==0?74:112);
        }
        if(!side&&detour(n)){
            for(int j=0;j<5;j++)prop(10,x+detour(n),y+91+95*j,112);
        }
    }
    for(int i=0;i<6;i++)district_lot(g,n,i,x,y,trim);
}
// Fill the non-walkable margins with a continuous neighbourhood instead of
// showing an ocean beside every street. Preserve both east/west entrances.
static void backdrop(Game *g,int n,int x,int y,Color trim){
    int gutter=roaming()?0:640;
    int land=x-gutter,span=CITY_W+2*gutter;
    int top=y+TOWN_TOP-512;
    int material=(int[]){0,1,1,3,2,0,1,3}[n];
    if(material==3||material==1){
        // Wet night streets and brick paving distinguish the market towns.
        int start=SDL_max(0,-top/288)*288;
        pavement(land,top+start,span,1100,material);
        fill(land,top+start,span,1100,INK,material==1?45:58);
    }else surface_run(PAVERS,land,top,span,TOWN_BOTTOM-TOWN_TOP+1024);

    if(!roaming()){
        for(int side=0;side<2;side++){
            int edge=x+(side?CITY_W-77:77);
            int start=side?edge:edge-672;
            for(int i=0;i<3;i++){
                for(int j=0;j<14;j++){
                    int bottom=y+TOWN_TOP+275*j;
                    if(bottom<0||bottom>1070)continue;
                    if(bottom-y>0&&bottom-y<1720)continue;
                    tenement(n+i+j,start+i*224,bottom,224,302);
                }
            }
            int left=side?x+2328:x-440;
            for(int k=0;k<3;k++){
                tenement(n+k,left+224*k,y+252,224,310);
                tenement(n+k+1,left+224*k,y+528,224,308);
            }
            surface_run(BOARDWALK,left,y+1060,672,415);
            fill(left,y+1060,672,415,INK,98);
            for(int k=0;k<2;k++){
                int u=side?x+2385:x+174;
                prop(n==4?2:n%2?1:0,u,y+1160+245*k,150);
            }
            int bay=side?x+CITY_W:x-395;
            surface_run(TARMAC,bay,y+728,395,110);
            for(int i=0;i<2;i++){
                int u=bay+193*i;
                box(u,y+747,3,85,0xb6a693);
                box(u,y+832,172,3,0xb6a693);
            }
        }
        district_art(g,n,x,y,trim);
    }
    if(y+ROUTE_Y> -110&&y<880)boulevard(land,y+ROUTE_Y,span,71,gutter+896,gutter+1664);
    if(y+1480>=0&&y+1054<768){
        surface_run(n==4||n==0?BOARDWALK:n==5?BLACKTOP:n==6?METAL:PAVERS,x+221,y+1054,2118,414);
        for(int k=0;k<3;k++){
            int cx=x+(int[]){470,1280,2080}[k];
            if(cx< -280||cx>1304)continue;
            surface_run(n==4||n==0?PAVERS:BOARDWALK,cx-136,y+1188,272,151);
            box(cx-136,y+1334,272,5,0x332839);
            box(cx-136,y+1334,272,2,trim);
            prop(k==1?6:k==2?14:8,cx-204,y+1328,114);
            garden_light(cx+184,y+1331,168);
        }
    }
    waterfront(g,n,x,y,trim);
    if(y+470<0||y>1080)return;
    for(int k=0;k<3;k++){
        int cx=x+512+768*k;
        if(cx< -325||cx>1350)continue;
        tenement(n,cx-244,y+444,245,342);
        tenement(n+1,cx,y+444,245,328);
        if(n==2||n==7)string_lights(cx-248,y+204,496,trim);
    }
}

// All street furniture is positioned in world space, never relative to
// the moving camera. Car bays sit beyond the playable kerb.
static void parked(int x,int y,int kind,bool west){
    int w=kind==TRUCK?170:186,h=w*motors[kind].h/motors[kind].w;
    if(x< -105||x>1129||y<0||y>920)return;
    blit(rr,shade,x-w/2,y-22,w,32);
    SDL_RenderCopyEx(rr,fleet,motors+kind,&(SDL_Rect){x-w/2,y-h,w,h},0,NULL,west?SDL_FLIP_HORIZONTAL:SDL_FLIP_NONE);
}
static void signal_pole(int x,int y,int tick){
    if(x< -74||x>1100||y<0||y>935)return;
    box(x-10,y-7,22,9,INK);box(x-4,y-144,9,141,0x211e2f);
    box(x-2,y-139,3,129,0x8e8391);
    box(x-13,y-147,28,73,INK);box(x-11,y-143,24,66,0xbc692e);box(x-9,y-142,20,62,INK);
    int phase=tick%548;
    int green=phase<240?2:phase<284?1:0;
    for(int k=0;k<3;k++){
        Color color=green==k?(Color[]){0xff4438,0xffbc34,0x43f9ad}[k]:0x382f39;
        box(x-6,y-138+20*k,14,13,color);
        if(k==green){box(x-4,y-137+20*k,7,4,PAPER);lamp(rr,x,y-133+k*20,32,107);}
    }
}
static void local_flavor(Game *g,int n,int x,int y,Color trim){
    if(y+870<0||y>900)return;
    int door=x+city_door(n);
    int tick=g->tick;
    for(int col=0;col<2;col++){
        int cx=x+896+768*col;
        if(cx< -233||cx>1257)continue;
        if(!roaming()&&(n==2||n==4||n==5||n==7)){
            // Pedestrian mews and a broad timber pier in place of a traffic lane.
            int kind=n==4?BOARDWALK:n==5?BLACKTOP:PAVERS;
            surface_run(kind,cx-89,y+NORTH_AVE+96,178,653);
            for(int side=-1;side<=1;side+=2){
                int u=cx+side*84;
                box(u,y-75,3,653,n==5?PAPER:trim);
                for(int j=0;j<6;j++)box(u-4,y-45+j*108,12,6,0x332039);
            }
            if(n==2||n==7){
                string_lights(cx-96,y+88,192,n==2?0xfd4037:0x70e8e9);
                string_lights(cx-96,y+318,192,n==2?0xfd4037:0xf164cd);
            }
        }
        if(n==0||n==1||n==6)signal_pole(cx+114,y+583,tick+n*162);
        else if(n==3||n==7)prop(5,cx+130,y+553,78);
        if(n==5||n==2)prop(8,cx+134,y+551,95);
    }
    for(int s=-1;s<2;s+=2){
        int u=door+232*s;
        if(n==0||n==1){
            prop(n==0?1:0,u,y+465,201);
            if(s>0)prop(14,u,y+502,104);
        }else if(n==2){
            prop(3,u,y+477,202);
            prop(s<0?12:8,u,y+529,131);
        }else if(n==4){
            prop(s>0?11:2,u,y+495,s>0?139:202);
        }else if(n==5){
            prop(s<0?9:6,u,y+486,147);
        }else if(n==6){
            prop(s<0?11:10,u,y+487,139);
        }else{
            prop(s<0?14:8,u,y+486,127);
            for(int k=0;k<10;k++){
                int h=22+abs((tick/2+17*k)%60-30);
                fill(u-28+6*k,y+489,4,h,k%2?trim:0x86e1f7,80);
            }
        }
    }
    if(n==2||n==3||n==7)string_lights(door-233,y+268,472,n==2?0xff775e:trim);
    if(!roaming()){
        parked(x-98,y+823,n==6?TRUCK:SEDAN,false);
        parked(x+CITY_W+106,y+823,n%2?TAXI:SUV,true);
    }
}
static void street_edge(int n,int x,int y,int tick){
    if(y+890<0||y+600>768)return;
    for(int j=0;j<21;j++){
        int u=70+121*j;
        if(u+x< -110||u+x>1134)continue;
        bool crossing=abs(u-footbridge(n,0))<160||abs(u-footbridge(n,1))<160||
            (!roaming()&&local_bridge(n)&&abs(u-local_bridge(n))<125);
        if(crossing||abs(u-detour(n))<130||u<209||u>2350)continue;
        int px=x+u;
        int kind=(int[]){6,14,8,8,11,0,11,8}[n];
        if(j%5==0)kind=(n==4||n==6)?14:5;
        if(j%4==1)garden_light(px,y+847,141);
        else if(j%2==0)prop(kind,px,y+843,kind==0?129:102);
        else if(n==4||n==6){
            for(int k=0;k<3;k++){
                box(px-21+14*k,y+813,8,36,INK);box(px-21+14*k,y+817,8,10,GOLD);
            }
        }
        if(n==1||n==6){
            int t=(tick+j*11)%112;
            fill(px-9,y+706-t/3,16+t/2,10+t/6,0xbeb3c4,99-6*t/7);
        }
    }
}
