// SPDX-License-Identifier: GPL-3.0-only
static void fan(SDL_Texture *sheet,int n,int x,int y,int size,int flip){
    SDL_Rect src=sheet==party?dancers[n]:artists[n];
    standing(sheet,src,x,y,size,flip);
}
static void arrow_mark(int x,int y,Color c){
    for(int j=-9;j<=9;j++)box(x,y+j,11-abs(j),1,c);
}
static void hype(Game *g,Producer *a,int x,int y,bool player){
    Duel *d=&g->match;
    Color color=a->shown*4<=a->max?HOT:a->shown*2<=a->max?GOLD:0x79eb98;
    Color accent=type_ink(rigs[a->rig].stat[5]);
    card(x,y,460,player?168:148);
    int xp=a->level>=100?100:d->start_xp,level=a->level;
    if(player&&g->page==RESULT&&d->result==1&&!g->practice){
        int advance=(g->clock<65?g->clock:65)*battle_xp(d)/65;
        int gained=(xp+advance)/100;
        level=a->level+gained>100?100:a->level+gained;
        xp=level==100?100:(xp+advance)%100;
    }
    print_at(x+26,y+21,3,PAPER,"%s",a->name);
    print_at(x+348,y+25,2,GOLD,"LV %d",level);
    box(x+26,y+57,8,14,accent);
    print_at(x+45,y+57,2,accent,"%s / %s",rigs[a->rig].name,rigs[a->rig].type);
    print_at(x+26,y+87,2,PAPER,"STAMINA");
    box(x+122,y+83,313,21,INK);
    box(x+125,y+86,307,15,0x575071);
    int size=307*a->shown/a->max;
    if(size){box(x+125,y+86,size,15,color);box(x+125,y+86,size,3,PAPER);}
    for(int i=1;i<4;i++)box(x+125+77*i,y+96,2,5,INK);
    print_at(x+26,y+115,2,GOLD,"%s",a->stun?"STUN":a->echo?"ECHO":a->boost?"BOOST":a->slow?"SLOW":a->charge>=0?"BUILD":"");
    char count[24];snprintf(count,sizeof count,"%d / %d",a->shown,a->max);
    print_at(x+433-12*(int)strlen(count),y+115,2,PAPER,"%s",count);
    if(player&&g->link.step>=LINK_PICK&&g->link.step<=LINK_END){
        print_at(x+26,y+137,2,MINT,"TURN %02d / 16       START  LEAVE",d->turn);
    }else if(player){
        print_at(x+26,y+137,2,MINT,"XP");box(x+88,y+140,347,7,INK);
        if(xp)box(x+88,y+140,347*xp/100,7,MINT);
    }
}
static void command_panel(Game *g){
    Duel *d=&g->match;Producer *a=d->side,*b=a+1;
    bool moves=d->mode==TRACK_LIST;
    card(13,573,393,183);card(414,573,596,183);
    if(!moves){
        print_at(38,598,2,MINT,"TURN %02d    %s",d->turn+1,d->kind==0||g->practice?"PRACTICE":d->official?"OFFICIAL SET":"BEAT BATTLE");
        if(d->message[0])para(38,633,2,28,PAPER,d->message);
        else{
            print_at(38,632,3,PAPER,"WHAT WILL");
            print_at(38,666,3,GOLD,"%s",a->name);
            print_at(38,700,3,PAPER,"PLAY?");
        }
    }else{
        Track *t=&tracks[a->moves[d->pos]];
        int factor=matrix[t->type][rigs[b->rig].stat[5]];
        char buf[64];
        print_at(35,594,2,type_ink(t->type),"%s / %s / PRI %d",types[t->type],track_class(t),t->priority);
        print_at(35,620,2,PAPER,"POWER %d   ACC %d%%",t->power,t->accuracy);
        print_at(35,646,2,PAPER,"PLAYS %d/%d   CRIT %d%%",a->left[d->pos],t->limit,t->crit);
        print_at(35,672,2,GOLD,"%s",effect_line(t,buf));
        if(!a->left[d->pos])print_at(35,710,2,HOT,"NO PLAYS LEFT");
        else if(t->power)print_at(35,710,2,MINT,"HIT %d-%d / %s",
            damage_roll(a,b,t,false,85),damage_roll(a,b,t,false,100),
            !factor?"IMMUNE":factor>10?"STRONG":factor<10?"RESISTED":"NORMAL");
        else print_at(35,710,2,MINT,"SELF / NO DAMAGE");
    }
    for(int i=0;i<4;i++){
        bool on=d->pos==i;
        int x=434+(i%2)*278,y=595+i/2*71;
        const char *s=moves?tracks[a->moves[i]].name:((const char *[]){"TRACKS","INVENTORY","GEAR","RUN"})[i];
        char title[24];
        if(moves&&g->link.step>=LINK_PICK&&g->link.step<=LINK_END){
            cut_name(title,a->name,i);s=title;
        }else if(moves&&i==0&&g->p.single){
            snprintf(title,sizeof title,"HOME CUT %d",g->p.single);s=title;
        }
        box(x,y,274,66,on?GOLD:0x312941);
        if(on)arrow_mark(x+12+(g->tick/18%2)*2,y+32,INK);
        int scale=strlen(s)>13?2:3;
        print_at(x+32,y+(moves?12:23),scale,on?INK:PAPER,"%s",s);
        if(moves){
            Track *t=&tracks[a->moves[i]];
            print_at(x+32,y+41,2,on?INK:type_ink(t->type),"%s",types[t->type]);
            print_at(x+174,y+41,2,on?INK:a->left[i]?PAPER:HOT,"%d/%d",a->left[i],t->limit);
        }
    }
}
static void battle_menu(Game *g){
    Duel *d=&g->match;Producer *a=d->side;
    if(d->mode==COMMAND||d->mode==TRACK_LIST){command_panel(g);return;}
    card(13,573,997,183);
    if(g->page==FIGHT&&d->mode==BATTLE_GEAR){
        int id=d->gear_choice;
        Producer stats=story_artist(a->name,id,g->p.level,g->p.gear);
        machine(45,595,138,id,g->tick/7);
        print_at(213,603,3,GOLD,"%s / %s",rigs[id].name,rigs[id].type);
        print_at(213,648,2,PAPER,"STYLE %d   PRESENCE %d   CREATIVITY %d",stats.style,stats.presence,stats.creative);
        print_at(213,677,2,PAPER,"AURA %d   COMPOSURE %d   TEMPO %d",stats.max,stats.calm,stats.tempo);
        print_at(213,715,2,MINT,id==a->rig?"EQUIPPED    LEFT / RIGHT  BROWSE    B  BACK":"A  SWITCH FOR THIS SET    COSTS ONE TURN    B  BACK");
    }else if(d->mode==BATTLE_BAG){
        int id=d->pos,slot=d->gear_choice;
        print_at(48,600,3,GOLD,"< %s >    X%d",goods[id].name,*amount(&g->p,id));
        print_at(817,606,2,LILAC,"%d / %d",id+1,GOODS);
        if(d->message[0])para(48,645,3,49,HOT,d->message);
        else if(id==BATTERIES)print_at(48,649,3,MINT,"< %s >  %d / %d",tracks[a->moves[slot]].name,a->left[slot],tracks[a->moves[slot]].limit);
        else if(id==BLANK&&d->kind==7)print_at(48,649,3,MINT,"RECORD %s  /  %d%%",tracks[g->flip].name,g->rare?24:80);
        else para(48,642,3,49,PAPER,goods[id].desc);
        print_at(48,714,2,MINT,"UP / DOWN  ITEM    LEFT / RIGHT  TRACK    A  USE    B  BACK");
    }else if(d->mode==RETREAT_CHECK){
        print_at(48,606,3,PAPER,"LEAVE THIS BATTLE?");
        select_bar(48,676,232,"YES",!d->pos);select_bar(300,676,232,"NO",d->pos);
    }else{
        const char *tag=d->mode==FACE_OFF?"CHALLENGER":d->mode==PERFORMING?"NOW PLAYING":d->mode==FADE_OUT?"KNOCKOUT":d->critical?"CRITICAL HIT":d->miss?"MISS":"THE CROWD";
        if(d->mode==REPORT&&!d->critical&&!d->miss)tag=d->damage?"STAMINA DROP":"ON STAGE";
        print_at(47,600,2,GOLD,"%s",tag);
        para(47,637,3,50,PAPER,d->mode==PERFORMING?d->announce:d->message);
        if(d->mode!=FADE_OUT)print_at(833,713,2,MINT,(d->mode==PERFORMING||g->link.step==LINK_REPORT)?"A  SKIP":"A  NEXT");
        if(d->mode==REPORT&&g->tick%48<30)arrow_mark(955,719,MINT);
    }
}
// The far deck, flight case, side monitors and floor shadow move as one.
static void far_booth(int cx,int rig,int beat,bool live,Color strip){
    int x=cx-146;
    blit(rr,shade,x-28,367,348,31);
    for(int j=0;j<22;j++){
        int edge=42-2*j;
        box(x+edge,240+3*j,292-edge*2,3,j?0x211c30:0x827087);
        if(j)box(x+edge+6,240+3*j,280-edge*2,3,j<3?0x53455b:0x3e364d);
    }
    box(x,305,292,78,INK);box(x+3,309,286,67,0x4b4057);
    box(x+7,313,278,60,0x1a1628);
    box(x+3,305,286,4,strip);box(x+7,377,278,3,0x7c6270);
    for(int i=0;i<2;i++){
        int center=x+35+i*222;
        box(center-26,312,52,62,0x343046);
        box(center-23,315,46,56,0x100e1d);
        for(int j=-19;j<=19;j++){
            int w=(int)sqrt(361-j*j);
            box(center-w,345+j,w*2+1,1,abs(j)>16?0x796171:0x4d435e);
            if(w>3)box(center-w+3,345+j,2*w-5,1,0x231f32);
        }
        patch((Fit){center,345,144,false},-7,-7,14,14,4,live?GOLD:0x927178);
        for(int z=0;z<2;z++)box(center-21+z*39,317,3,3,0xb2a4b0);
        box(x+4+i*274,373,10,11,0xaca0a6);
        box(x+4+i*274,382,10,4,INK);
    }
    box(x+66,319,160,47,0x42354c);box(x+69,322,154,41,0x100e1d);
    for(int i=0;i<18;i++){
        int amp=live?2+abs((beat*2+i*7)%12-6):1+abs((i+beat)%8-4);
        for(int j=0;j<amp;j++)box(x+75+i*8,355-4*j,6,3,j>=6?HOT:j>=3?strip:0x46b8b6);
    }
    blit(rr,shade,cx-94,286,188,24);
    rear_machine(cx-82,301,164,rig,beat);
}
static void arena(Game *g){
    Duel *d=&g->match;Producer *a=d->side,*b=a+1;
    bool live=d->mode==PERFORMING&&g->page==FIGHT;
    bool strike=live&&!d->miss&&d->damage>0&&d->timer<=d->duration*2/3;
    int wave=live?abs((d->timer%16)-8):0;
    int impact=strike?(d->critical?4:2)*wave:0;
    int beat=g->tick/6;
    int slide=d->mode==FACE_OFF&&g->clock<21?(21-g->clock)*(21-g->clock):0;
    int fall=d->mode==FADE_OUT?((d->duration-d->timer)*300/d->duration):g->page==RESULT?320:0;
    if(d->kind&&d->venue)scenery(d->venue,614);
    else blit(rr,stage,0,0,1024,614);
    int bpm=set_bpm(d->venue,d->kind,d->id,b->name);
    int phase=(g->clock%3600)*bpm/60;
    int pulse=abs(phase%60-30);
    Color glow_color=lights[d->venue];
    if(d->kind!=2&&d->kind!=4)glow_color=lights[(d->id+d->venue+2)%9];
    // Pin the booth to a lit riser. Light spills down the back wall in
    // low-contrast bands, leaving the performers and stats unobstructed.
    for(int j=0;j<2;j++){
        for(int k=0;k<32;k++){
            int x=(j?990:46)+(j?-1:1)*k*(4+pulse/12);
            fill(x-k*3,k*10,18+k*6,10,glow_color,42-k);
        }
        int x=604+slide+j*301;
        for(int i=0;i<10;i++)box(x,201+12*i,7,8,i<phase/8%11?glow_color:0x564360);
    }
    blit(rr,shade,568+slide,369,384,47);
    box(593+slide,377,328,17,INK);box(597+slide,381,320,4,glow_color);
    for(int i=0;i<8;i++)fill(610+slide+38*i,395,23,4,glow_color,95);
    fill(531,20,468,50,INK,222);box(531,20,6,50,glow_color);
    print_at(556,37,2,glow_color,"%s   /   %d BPM",d->kind==4?"FINAL BROADCAST":
        d->kind==ENCORE?"LIVE ENCORE":d->kind==LAST_DUEL?"LAST DUET":
        d->kind>=SCOUT?passages[d->venue].name:venues[d->venue].genre,bpm);
    for(int j=0;j<8;j++){
        int h=5+abs((phase/2+11*j)%40-20);
        box(918+j*8,59-h,5,h,glow_color);
    }
    // Anchor crowd shoes to the stage. Pulse their shoulders, never the floor.
    for(int i=0;i<14;i++){
        int x=i*78+12;
        if(x>570&&x<947)continue;
        int pulse=abs((phase+3*i)%60-30)/4;
        int height=90+(i*19%22)+pulse+(live&&!d->miss?impact/3:0);
        fan(i%3?party:cast,(i*7+d->id+d->venue*3)%12,x,383,height,i%2);
    }
    lamp(rr,55,271,64+impact,138);lamp(rr,969,267,64+impact,138);
    int shake=(g->tick%6<3?1:-1)*impact/2;
    int cx=757+slide;
    int enemy_x=cx+(!d->actor?shake:0);
    bool online=g->link.step>=LINK_PICK&&g->link.step<=LINK_END;
    int portrait=d->kind?d->id%12:g->p.opponent;
    int drop=!b->hp?fall:0;
    // Continue the figure behind the entire console, including during entrances.
    SDL_RenderSetClipRect(rr,&(SDL_Rect){cx-127,0,254,274});
    if(online)guest_actor(rr,0,enemy_x,378+drop,285+(d->actor?wave:0),DOWN,0);
    else person(rr,cast,artists[portrait],enemy_x,378+drop,285+(d->actor?wave:0),false);
    SDL_RenderSetClipRect(rr,NULL);
    far_booth(cx,b->rig,live&&d->actor?beat:phase/9,live&&d->actor,glow_color);
    int kick=live&&!d->actor&&d->timer%18<11;
    int shift=slide+(d->actor?shake:0);
    int sink=!a->hp?fall:0;
    SDL_RenderSetClipRect(rr,&(SDL_Rect){0,0,1024,575});
    // The player's waist and the pad deck both end behind the foreground rail.
    for(int i=0;i<19;i++){
        int edge=37-2*i;
        box(126-slide+edge,478+4*i,361-edge*2,4,i==0?0x82718b:0x393047);
    }
    blit(rr,shade,221-slide,529,220,27);
    machine(248-slide,397,155,a->rig,live&&!d->actor?beat:2);
    stage_player(-17-shift,193+sink,376,kick);
    box(-slide,549,488,26,INK);box(-slide,552,488,4,MINT);
    box(-slide,558,486,4,0x45415a);
    for(int i=0;i<12;i++)box(12+i*40-slide,565,24,4,0x3e334c);
    SDL_RenderSetClipRect(rr,NULL);
    if(live&&d->clip>=0){
        int origin=d->actor?732:333,target=d->actor?333:732;
        Track *t=&tracks[d->clip];
        Color ink=d->critical?GOLD:type_ink(t->type);
        if(t->power&&d->side[d->actor].charge<0){
            for(int i=0;i<15;i++){
                int u=(i*4+(d->duration-d->timer)*105/d->duration)-42;
                if(u<0||u>70)continue;
                int x=origin+(target-origin)*u/70,y=(d->actor?309:491)+(d->actor?180:-180)*u/70;
                int amp=5+abs((u+t->visual*13)%27-14)*2;
                box(x,y-amp,6,amp*2,ink);
            }
        }else{
            for(int i=0;i<8;i++)box(origin-49+i*14,(d->actor?300:472)-(i*19+g->tick*3)%83,8,13,MINT);
        }
        if(strike&&d->critical&&d->timer>d->duration/2)fill(0,0,1024,572,GOLD,50);
    }
    hype(g,b,23,17,false);hype(g,a,540,393,true);
    if(g->page==RESULT){
        char title[48];
        if(d->result==1&&g->p.level>a->level)snprintf(title,sizeof title,"LEVEL UP / LV %d",g->p.level);
        else snprintf(title,sizeof title,"%s",d->result==1?"SET WON":d->result==2?"RUN":"KNOCKOUT");
        card(13,573,997,183);
        print_at(47,600,3,GOLD,"%s",title);para(47,642,3,50,PAPER,d->message);
        if(g->unsaved)print_at(49,714,2,HOT,"SAVE FAILED / A  RETRY");
        else print_at(833,714,2,MINT,"A  NEXT");
        return;
    }
    battle_menu(g);
}
