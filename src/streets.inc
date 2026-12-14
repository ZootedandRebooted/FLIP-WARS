// SPDX-License-Identifier: GPL-3.0-only
// Static masonry, rail ballast, timber and road grit are drawn once. These
// are small pixel tiles, so a town takes no full-screen render targets.
static SDL_Texture *masonry,*surfaces;
enum { TARMAC, BALLAST, BOARDWALK, BASIN, BLACKTOP, PAVERS, METAL, TURF };
static unsigned chip(int x,int y,int seed){
    unsigned v=(unsigned)x*317u+(unsigned)y*6689u+(unsigned)seed*977u;
    v=(v^(v>>7))*0x45d9f3bu;
    return v^(v>>16);
}
static void row_house(int n){
    const Color brick[]={0x9b5040,0x65495a,0x9e413b,0x473b71,0x376675,0xa45739,0x763636,0x523861};
    const Color awning[]={0xb92c2c,0x417098,0x188479,0x8c4798,0x2284a4,0xcd582e,0x9b2d32,0x3e60af};
    const Color accent[]={0xffac4d,0x76cdff,0xf59945,0xf47dde,0x58efe2,0xff9b44,0xff6637,0xffbe68};
    int l=n*112;
    Color wall=brick[n],glint=accent[n];
    rect(l,24,112,120,0x20192c);
    rect(l+2,26,108,116,wall-0x121212);
    for(int k=0;k<37;k++)for(int t=0;t<13;t++){
        int u=l+2+t*8+(k&1)*4;
        unsigned v=chip(k,t,n);
        rect(u,29+k*3,7,2,wall+(v%4)*0x040303);
        if((v&15)==0)rect(u,29+k*3,6,1,wall+0x241611);
    }
    // Parapet, flashing and roof furniture.
    for(int k=0;k<2;k++){
        int u=l+12+72*k;
        rect(u,14+k*6,12,13,INK);rect(u+2,15+k*6,7,12,wall);
        rect(u-1,13+k*6,14,2,0x98737a);
    }
    if(n%3==0){
        rect(l+38,9,23,18,INK);rect(l+39,8,21,13,0x69414a);
        for(int i=0;i<5;i++)rect(l+41+4*i,9,2,11,0x915445);
        for(int i=0;i<6;i++)rect(l+47-i*2,2+i,5+4*i,1,0x31283a);
        rect(l+39,13,21,1,INK);rect(l+39,18,21,1,INK);
        rect(l+43,24,13,3,0x594259);
    }else{
        rect(l+59,6,2,20,INK);
        for(int i=0;i<3;i++)rect(l+52-i*2,9+4*i,16+4*i,1,0x463349);
    }
    rect(l,25,112,6,INK);rect(l+1,25,110,2,0xb89387);
    for(int k=0;k<14;k++)rect(l+2+8*k,28,5,2,0x755b67);
    rect(l,31,112,3,0x392132);
    for(int j=0;j<2;j++)for(int i=0;i<4;i++){
        int u=l+9+26*i,t=39+j*30;
        bool on=(chip(i,j,n)%5)<3;
        rect(u-2,t-2,18,26,0x482537);rect(u,t,15,23,INK);
        rect(u+2,t+2,11,18,on?0xd7783c:0x39354b);
        for(int k=0;k<2;k++){
            rect(u+2+6*k,t+4,5,6,on?0xffb354:0x575374);
            rect(u+2+6*k,t+13,5,7,on?0xffda74:0x43405f);
            if(on)rect(u+2+6*k,t+17,4,3,0xfff3a5);
        }
        rect(u+2,t+10,11,2,INK);rect(u-2,t+22,19,3,0x2d1c2c);
        rect(u-2,t+22,19,1,0xc79471);
        if((i+2*j+n)%5==0){
            rect(u,t+17,13,7,0x2d283c);rect(u+1,t+18,11,5,0xc2b6ae);
            for(int k=0;k<3;k++)rect(u+3,t+19+k,7,1,0x524858);
        }
    }
    int ex=l+((n%2)?4:55);
    for(int j=0;j<2;j++){
        int y=52+j*30;
        rect(ex,y,52,2,0x161423);rect(ex,y+11,52,3,0x191426);
        for(int t=0;t<13;t++)rect(ex+t*4,y,1,11,INK);
        if(!j)for(int k=0;k<28;k++){
            rect(ex+9+k,y+39-k,5,2,INK);
            rect(ex+9+k,y+29-k,2,1,0x291e31);
            if(k%4==0)rect(ex+10+k,y+30-k,1,10,INK);
        }
    }
    rect(l+3,101,106,39,INK);rect(l+6,112,100,24,0x433047);
    for(int i=0;i<7;i++){
        int u=l+8+14*i;
        rect(u,115,12,19,0x291f31);
        rect(u+1,116,10,15,n==3||n==7?0x684678:0xa8603d);
        rect(u+1,118,10,2,glint);
        for(int k=0;k<3;k++)rect(u+1+3*k,122+chip(k,i,n)%4,2,6,0x39283c);
        rect(u,131,12,1,glint);
    }
    for(int j=0;j<6;j++)rect(l+5-j,100+j*2,102+j*2,2,awning[n]+j*0x060503);
    rect(l,111,112,3,INK);
    for(int k=0;k<14;k++)rect(l+k*8+1,110,7,3,k%2?awning[n]:glint);
    rect(l+2,137,108,2,0x967581);rect(l+1,141,110,2,0x5a475f);
}
static bool street_tiles(SDL_Renderer *r){
    if(!begin(8*112,144))return false;
    for(int i=0;i<8;i++)row_house(i);
    masonry=finish(r);
    if(!masonry||!begin(64*8,64))return false;
    const Color floor[]={0x343346,0x322a37,0x855647,0x183554,0x43354c,0x8d7a7e,0x524954,0x205445};
    for(int i=0;i<8;i++){
        int l=i*64;
        for(int y=0;y<64;y++)for(int x=0;x<64;x++){
            unsigned v=chip(x,y,i);
            int value=v%10;
            if(i==BOARDWALK||i==METAL){
                value+=(int)(chip(y/8,x/32,i)%12);
                if(!(y%8)||!((x+(y/8)*16)%64))value=-19;
                if(y%8==1)value=28;
                if(y%8==6&&x%32==3)value=-35;
            }else if(i==PAVERS){
                if(!(x%16)||!(y%16))value=-20;
                else if(y%16==1)value=19;
            }else if(i==BASIN)value+=chip(x/8,y,9)%8;
            else if(i==BALLAST||i==TURF)value+=(int)(v%24)-12;
            else if(v%41==1)value+=14;
            rect(l+x,y,1,1,floor[i]+value*0x010101);
        }
    }
    surfaces=finish(r);
    if(!surfaces)return false;
    SDL_SetTextureBlendMode(masonry,SDL_BLENDMODE_BLEND);
    SDL_SetTextureScaleMode(masonry,SDL_ScaleModeNearest);
    SDL_SetTextureScaleMode(surfaces,SDL_ScaleModeNearest);
    return true;
}
