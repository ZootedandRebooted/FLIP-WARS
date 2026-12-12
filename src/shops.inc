// SPDX-License-Identifier: GPL-3.0-only
// The shop camera uses the same staff and counters as the walkable rooms.
enum {LEN,JUNE,SOL,KIT};
static void clerk(int who,int x,int counter,int h,int tick){
    int pose=(int[]){0,5,15,2}[who];
    int lift=(tick/21+who)%4;
    SDL_RenderSetClipRect(rr,&(SDL_Rect){0,0,1024,counter});
    if(who==LEN){
        int w=h*184/300;
        SDL_RenderCopyEx(rr,locals,&(SDL_Rect){72,636,184,300},
            &(SDL_Rect){x-w/2,counter-h*61/100-(lift==1?2:0),w,h},0,NULL,SDL_FLIP_HORIZONTAL);
    }else fan(who==SOL?party:cast,pose,x,counter+h*36/100-(lift==1?2:0),h,0);
    SDL_RenderSetClipRect(rr,NULL);
}
static void shopper(int room,const Actor *c,int tick){
    bool wax=room==WAX;
    int h=wax?132:122,w=wax?55:62;
    SDL_Rect src=wax?(SDL_Rect){417,13,120,285}:(SDL_Rect){398,636,151,300};
    blit(rr,shade,c->x-36,c->y-6,72,12);
    SDL_RenderCopyEx(rr,locals,&src,&(SDL_Rect){c->x-w/2,c->y-h-((tick/28)%3==0?2:0),w,h},
        0,NULL,wax?SDL_FLIP_HORIZONTAL:SDL_FLIP_NONE);
}
static void room_people(const District *d){
    const Actor *b=&d->inside,*c=customer(d->room);
    if(d->room==WAX)clerk(JUNE,502,231,169,d->tick);
    else if(d->room==DELI)clerk(LEN,824,228,170,d->tick);
    else if(d->room==STUDIO){
        // Vee stands beside the desk, clear of the doorway and mixing chair.
        blit(rr,shade,724,347,78,12);
        SDL_RenderCopyEx(rr,locals,&(SDL_Rect){395,326,157,293},&(SDL_Rect){721,201,83,155},0,NULL,SDL_FLIP_HORIZONTAL);
    }
    if(c&&b->y>=c->y)shopper(d->room,c,d->tick);
    hero(rr,b,b->x,b->y,d->room==WAX||d->room==HOME?140:105+(b->y-380)/6);
    if(c&&b->y<c->y)shopper(d->room,c,d->tick);
}
// Barber pole with a moving helix.
static void pole(int x,int y,int tick){
    box(x-6,y-12,56,200,INK);
    for(int j=0;j<44;j++)for(int i=0;i<11;i++){
        Color c=((Color[]){HOT,PAPER,0x387aff,PAPER})[((i+j+tick/4)/5)%4];
        box(x+4*i,y+4*j,4,4,c);
    }
    fill(x,y,9,176,INK,90);fill(x+28,y,6,176,PAPER,120);
    for(int j=0;j<2;j++){
        int a=y-14+j*190;
        box(x-9,a,62,14,INK);box(x-6,a+3,56,7,GOLD);
    }
}
static void cut_view(Game *g){
    // Display the actual outfit immediately as the player tries each cut.
    SDL_RenderCopy(rr,rooms,&(SDL_Rect){0,768,1024,768},NULL);
    // Chrome-edged mirror, skyline, vanity lamps and a red leather chair.
    box(211,5,604,350,INK);box(219,12,588,329,0x925132);
    box(226,18,574,310,0x462537);box(252,29,522,227,GOLD);
    SDL_RenderCopy(rr,apartment,&(SDL_Rect){197,27,301,210},&(SDL_Rect){258,35,510,215});
    fill(258,35,510,215,0x30143e,114);
    for(int j=0;j<2;j++)for(int i=0;i<6;i++){
        int x=239+j*548,y=44+i*39;
        box(x-9,y-9,18,18,INK);box(x-7,y-7,14,14,GOLD);
        box(x-5,y-5,10,10,PAPER);lamp(rr,x,y,26,111);
    }
    for(int j=0;j<6;j++){
        int x=252+88*j;
        box(x,279,81,48,INK);box(x+4,283,73,40,0x98452f);
        box(x+5,285,71,20,0x76312c);box(x+33,294,18,6,GOLD);
    }
    // Bottles sit on the ledge.
    for(int j=0;j<5;j++){
        int x=418+j*22,y=212+j%3*10;
        box(x+3,y-8,10,11,INK);box(x-2,y,20,260-y,INK);
        box(x+1,y+2,14,254-y,tint[j%4]);box(x+1,y+10,14,8,PLUM);
    }
    box(221,259,585,13,INK);box(224,262,579,5,0xffb65c);
    blit(rr,shade,543,381,200,26);
    box(549,363,159,22,INK);box(556,366,145,11,0xc3a3a0);
    box(604,323,44,46,INK);box(610,330,32,35,0xaea0ad);
    box(544,205,166,128,INK);box(551,212,152,114,0x781536);
    box(556,217,142,65,0xac223b);
    for(int j=0;j<2;j++){
        int x=524+j*161;
        box(x,267,46,44,INK);box(x+4,272,38,32,HOT);box(x+5,288,36,16,0x881633);
    }
    card(24,19,280,68);print_at(50,42,3,GOLD,"BARBERSHOP");
    pole(84,182,g->tick);pole(892,182,g->tick);
    blit(rr,shade,258,398,143,20);fan(party,14,330,410,269,0);
    Actor b={.dir=DOWN};
    hero(rr,&b,618,411,290);
    card(28,423,968,326);
    print_at(60,453,3,MINT,"DRE");print_at(154,456,2,PAPER,"TAKE A LOOK IN THE MIRROR. WHAT ARE WE DOING TODAY?");
    for(int j=0;j<12;j++){
        int y=495+j%6*32,x=58+463*(j/6);
        bool on=g->row==j;
        if(on)box(x,y-6,436,28,GOLD);
        print_at(x+11,y,2,on?INK:PAPER,"%s",labels[j]);
        print_at(x+250,y,2,on?INK:MINT,"%s",part(&g->p,j));
    }
    if(g->notice)print_at(62,707,2,GOLD,"%s",g->toast);
    else print_at(62,707,2,LILAC,"LEFT / RIGHT  CHANGE      A  DONE      B  LEAVE");
}
static void counter_view(Game *g,int who){
    int tick=g->tick;
    if(who==LEN){
        SDL_RenderCopy(rr,rooms,&(SDL_Rect){395,49,629,472},NULL);
        clerk(LEN,698,291,277,tick);
    }else if(who==JUNE){
        SDL_RenderCopy(rr,records,&(SDL_Rect){281,68,896,672},NULL);
        clerk(JUNE,490,296,273,tick);
    }else if(who==SOL){
        // The shop window, clothing rails and a wooden sales counter.
        for(int j=0;j<2;j++)SDL_RenderCopyEx(rr,apartment,&(SDL_Rect){844,136,520,507},
            &(SDL_Rect){512*j,0,512,499},0,NULL,j?SDL_FLIP_NONE:SDL_FLIP_HORIZONTAL);
        SDL_RenderCopy(rr,showroom,&(SDL_Rect){291,408,862,232},&(SDL_Rect){40,301,944,254});
        clerk(SOL,512,302,300,tick);
        // Folded shirts and a pair of high tops on the front table.
        for(int j=0;j<3;j++){
            int x=221+j*5,y=348-j*17;
            box(x-4,y-4,137,25,INK);box(x,y,129,17,(Color[]){HOT,MINT,GOLD}[j]);
            box(x+6,y,117,4,PAPER);box(x+88,y+6,20,7,PLUM);
        }
        box(659,280,114,90,INK);box(662,283,108,84,GOLD);
        SDL_RenderCopy(rr,apartment,&(SDL_Rect){303,638,76,65},&(SDL_Rect){665,286,102,78});
    }else{
        blit(rr,showroom,0,0,1024,768);
        clerk(KIT,512,286,298,tick);
        for(int j=0;j<3;j++)machine(288+j*179,290,77,j,tick/7+j);
    }
}
static const char *pitch(Game *g,int id,int who){
    const char *tips[]={
        "I keep a cold one for the late set.",
        "I'll tune your pads while you dig.",
        "Hear that door chime? It's on side B.",
        "Build a booth in your own room.",
        "Dad wrote his best trick on page six.",
        "I made this for the lights at Full Court.",
        "Len's been after this pressing for years.",
        "That bag fits a whole set of records."
    };
    if(who==KIT)return g->p.machine==id?"That's the one you're playing now.":
        (g->p.machines&(1<<id))?"Your rig's still here. No charge to switch.":"Try this one on your next set.";
    if(id==1&&g->p.gear==5)return "Your machine's as sharp as it gets.";
    if(id==6&&g->p.extra)return "Len called. He loves that record.";
    if(id==0&&who==SOL)return "Long line at the club. Take one for the wait.";
    if(id==5&&who==LEN)return "Sol just dropped these off.";
    if(id==2&&who==SOL)return "We sampled the sewing machine.";
    return tips[id];
}
static void shop_view(Game *g){
    if(g->page==CHANGE){cut_view(g);return;}
    int who=g->page==MARKET?KIT:g->d->room==WAX?JUNE:g->d->room==DELI?LEN:SOL;
    Career *p=&g->p;
    const char *names[]={"LEN","JUNE","SOL","KIT"};
    const char *stores[]={"BODEGA","NEEDLE DROP","THREAD HOUSE","MACHINE EXCHANGE"};
    bool rigs_for_sale=who==KIT;
    int row=g->row,first=row<4?0:row-3;
    int id=rigs_for_sale?row:stock[who][row];
    counter_view(g,who);
    int w=48+18*(int)strlen(stores[who]);
    card(22,19,w,68);print_at(46,43,3,GOLD,"%s",stores[who]);
    card(742,19,259,68);print_at(767,43,3,MINT,"CASH %d",p->cash);
    card(22,378,980,372);
    print_at(54,410,3,MINT,"%s",names[who]);
    para(171,411,3,44,PAPER,pitch(g,id,who));
    box(56,479,912,3,0x58456c);
    for(int j=first;j<first+4&&(!rigs_for_sale||j<rigcount);j++){
        int n=rigs_for_sale?j:stock[who][j],y=495+46*(j-first);
        bool on=j==row;
        select_bar(53,y,480,rigs_for_sale?rigs[n].name:items[n].name,on);
        Color c=on?INK:GOLD;
        if(rigs_for_sale&&(p->machines&(1<<n)))print_at(444,y+14,2,c,p->machine==n?"IN USE":"OWNED");
        else if(!rigs_for_sale&&n==1&&p->gear==5)print_at(444,y+14,2,c,"MAX");
        else print_at(444,y+14,2,c,"%d",rigs_for_sale?rigs[n].price:n==1?costs[p->gear+1]:items[n].price);
    }
    if(rigs_for_sale){
        machine(551,501,154,row,g->tick/6);
        print_at(736,507,3,GOLD,"%s",rigs[id].type);
        para(736,550,2,19,PAPER,rigs[id].hint);
    }else{
        print_at(573,515,2,MINT,"%s",items[id].name);
        para(573,557,3,22,PAPER,items[id].desc);
    }
    if(!g->notice)print_at(61,702,2,LILAC,"A  %s        B  LEAVE",rigs_for_sale?((p->machines&(1<<row))?"EQUIP":"BUY AND EQUIP"):"BUY");
    if(g->notice)print_at(61,702,2,GOLD,"%s",g->toast);
}
