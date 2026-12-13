// SPDX-License-Identifier: GPL-3.0-only
// A pin belongs to a leader, in the same order as the eight east bridges.
// The sequential count in a career is the source of truth, including old saves.
static const Color enamel[]={0xffb429,0x75d6fb,0xeb72bd,0xa68aff,0x46efce,0xff8442,0xff5265,0xd27aff};
static const unsigned emblems[8][15]={
    {0,0,0x100,0x380,0x47c4,0x6fee,0x7ffe,0x3ffc,0x3efc,0x1c38,0x1ff8,0,0x1ff8,0,0}, // crown
    {0,0x7c0,0xff0,0x1ff8,0x1108,0x1108,0x1108,0x1ff8,0x1bb8,0x1ff8,0xff0,0x820,0x1ff0,0x2008,0}, // train
    {0,0x7c0,0x1830,0x2008,0x2808,0x4384,0x4444,0x4544,0x4444,0x4384,0x2028,0x2008,0x1830,0x7c0,0}, // record
    {0,0,0xff0,0x1248,0x2244,0x7ffe,0x2424,0x1428,0xc30,0x650,0x250,0x1a0,0x180,0x100,0}, // gem
    {0,0,0x1f0,0x7fc,0xf00,0x1c38,0x380c,0x3060,0x21f0,0x7fe0,0x3f80,0,0x1ff8,0,0}, // surf
    {0,0x7c0,0x1930,0x2948,0x2948,0x4524,0x4524,0x7ffc,0x4524,0x4524,0x2948,0x2948,0x1930,0x7c0,0}, // ball
    {0x100,0x180,0x3c0,0x3e0,0x3f0,0xbe8,0x1ff8,0x1ff8,0x3efc,0x3c7c,0x383c,0x1838,0xc70,0x7e0,0}, // flame
    {0,0x3c0,0x7e0,0x7e0,0x3c0,0x17e8,0x17e8,0x13c8,0x1008,0x818,0x7e0,0x100,0x100,0xfe0,0} // microphone
};
static Color shine(Color c,int n){
    int r=(c>>16)*n/100,b=(c&255)*n/100,g=(c>>8&255)*n/100;
    return (r>255?255:r)*65536+(g>255?255:g)*256+(b>255?255:b);
}
static void badge_pin(int id,int x,int y,int u,bool owned){
    Color c=owned?enamel[id]:0x524765;
    for(int j=-13;j<=13;j++){
        int half=abs(j)>7?20-abs(j):13;
        box(x-half*u,y+(j+1)*u,(half*2+1)*u,u,INK);
        box(x-half*u,y+j*u,(half*2+1)*u,u,owned?(j<0?PAPER:0x995f38):0x736685);
        if(abs(j)>12)continue;
        half--;
        box(x-half*u,y+j*u,(half*2+1)*u,u,owned?(j<-3?0xffdf79:j>7?0xbd7028:GOLD):0x373047);
        if(abs(j)>10)continue;
        half-=2;box(x-half*u,y+j*u,(half*2+1)*u,u,INK);
        if(abs(j)>9)continue;
        half--;box(x-half*u,y+j*u,(half*2+1)*u,u,shine(c,j<-4?70:j<5?49:35));
    }
    for(int j=0;j<15;j++)for(int i=0;i<15;i++)if(emblems[id][j]&(0x4000>>i)){
        box(x+(i-7)*u,y+(j-6)*u,u,u,INK);
        box(x+(i-7)*u,y+(j-7)*u,u,u,owned?(j<4?PAPER:shine(c,126)):0x655979);
    }
    if(owned){
        box(x-7*u,y-12*u,9*u,u,PAPER);
        box(x-9*u,y-11*u,2*u,u,PAPER);
        box(x+10*u,y+6*u,2*u,2*u,c);
    }
}
static void pin_text(int x,int y,int scale,Color c,const char *s){
    print_at(x-3*scale*(int)strlen(s),y,scale,c,"%s",s);
}
static void badge_screen(Game *g){
    bool award=g->page==BADGE_WIN;
    int n=award?g->p.medals-1:g->row;
    Venue *v=&venues[n];bool earned=n<g->p.medals;
    fill(0,0,1024,768,INK,121);
    card(44,36,936,696);
    print_at(85,77,4,GOLD,award?"BADGE EARNED":"BADGE CASE");
    print_at(680,86,2,MINT,"CLUB BADGES   %d / 8",g->p.medals);
    box(84,133,856,3,0x675773);
    if(award||g->sub){
        Color c=earned?enamel[n]:LILAC;
        lamp(rr,303,355,204,earned?147:50);
        int dy=award?abs((g->clock%72)-36)/4:0;
        badge_pin(n,297,348-dy,11,earned);
        if(earned)for(int i=0;i<8;i++){
            int x=296+(int[]){-176,-134,132,183,147,120,-140,-172}[i];
            int y=342+(int[]){34,-145,-121,-44,119,154,132,-89}[i];
            int w=2+abs((g->clock+9*i)%48-24)/3;
            box(x-w,y-2,w*2,4,i%2?GOLD:PAPER);box(x-2,y-w,4,w*2,i%2?GOLD:PAPER);
        }
        print_at(508,202,2,c,"CLUB 0%d  /  %s",n+1,v->area);
        print_at(508,253,5,PAPER,"%s",v->medal);
        print_at(508,306,4,c,"BADGE");
        print_at(508,379,3,PAPER,"%s",v->name);
        print_at(508,428,2,MINT,"LEADER  /  %s",v->boss);
        if(earned)print_at(508,474,2,GOLD,"TRACK   /  %s",tracks[v->track].name);
        box(84,554,856,3,0x675773);
        if(award)print_at(94,591,3,PAPER,n==7?"ALL EIGHT WON. THE FINALS ARE OPEN!":"EAST BRIDGE OPEN. NEXT STOP / %s",venues[n+1].area);
        else print_at(94,591,3,PAPER,earned?"WON AT %s":"DEFEAT %s TO EARN THIS BADGE",earned?v->name:v->boss);
        print_at(94,666,2,MINT,award?"START / BADGES TO VIEW YOUR COLLECTION            A  NEXT":"A / B  BACK TO BADGE CASE");
        return;
    }
    for(int i=0;i<8;i++){
        int x=197+210*(i%4),y=242+192*(i/4);
        if(n==i){box(x-93,y-84,186,180,GOLD);box(x-89,y-80,178,172,0x3b2943);}
        badge_pin(i,x-2,y-13,4,i<g->p.medals);
        pin_text(x,y+57,2,i<g->p.medals?PAPER:LILAC,venues[i].medal);
    }
    box(84,554,856,3,0x675773);
    print_at(93,587,3,earned?GOLD:MINT,"%s  /  %s",v->name,v->boss);
    print_at(784,590,2,earned?GOLD:LILAC,earned?"EARNED":n==g->p.medals?"NEXT UP":"LOCKED");
    print_at(94,660,2,LILAC,"D-PAD  SELECT             A  INSPECT             B  BACK");
}
