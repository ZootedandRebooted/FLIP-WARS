// SPDX-License-Identifier: GPL-3.0-only
static void fan(SDL_Texture *sheet,int n,int x,int y,int size,int flip){
    int l=(n%4)*313,t=(n/4)*313;
    if(sheet==party){t=(int[]){1,325,632,944}[n/4];}
    int h=sheet==party?(int[]){320,300,305,309}[n/4]:310;
    SDL_Rect src={l+2,t,309,h},dest={x-size/2,y-size,size,size};
    SDL_RenderCopyEx(rr,sheet,&src,&dest,0,NULL,flip?SDL_FLIP_HORIZONTAL:SDL_FLIP_NONE);
}
static Color type_ink(int id){
    return (Color[]){0xff857b,0xe3ce80,0x6ed8ff,0xb8f2ca,0xb0a4fe,0x63e0ae,0xffb5e0,0xe1efee}[id%8];
}
static void arrow_mark(int x,int y,Color c){
    for(int j=-9;j<=9;j++)box(x,y+j,11-abs(j),1,c);
}
static void hype(Game *g,Producer *a,int x,int y,bool player){
    Duel *d=&g->match;
    Color color=a->shown*4<=a->max?HOT:a->shown*2<=a->max?GOLD:0x79eb98;
    Color accent=type_ink(rigs[a->rig].stat[5]);
    card(x,y,460,player?168:148);
    int xp=d->start_xp,level=a->level;
    if(player&&g->page==RESULT&&d->result==1){
        int advance=(g->clock<65?g->clock:65)*110/65;
        int gained=(xp+advance)/100;
        level=a->level+gained>100?100:a->level+gained;
        xp=level==100?100:(xp+advance)%100;
    }
    print_at(x+26,y+21,3,PAPER,"%s",a->name);
    print_at(x+348,y+25,2,GOLD,"LV %d",level);
    box(x+26,y+57,8,14,accent);
    print_at(x+45,y+57,2,accent,"%s / %s",rigs[a->rig].name,rigs[a->rig].type);
    print_at(x+26,y+87,2,PAPER,"HYPE");
    box(x+88,y+83,347,21,INK);
    box(x+91,y+86,341,15,0x575071);
    int size=341*a->shown/a->max;
    if(size){box(x+91,y+86,size,15,color);box(x+91,y+86,size,3,PAPER);}
    for(int i=1;i<4;i++)box(x+91+85*i,y+96,2,5,INK);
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
        print_at(38,598,2,MINT,"TURN %02d    %s",d->turn+1,d->official?"CHAMPIONSHIP":"BEAT BATTLE");
        if(d->message[0])para(38,633,2,28,PAPER,d->message);
        else{
            print_at(38,632,3,PAPER,"WHAT WILL");
            print_at(38,666,3,GOLD,"%s",a->name);
            print_at(38,700,3,PAPER,"PLAY?");
        }
    }else{
        Track *t=&tracks[a->moves[d->pos]];
        int factor=matrix[t->type][rigs[b->rig].stat[5]];
        const char *effect=!t->power?(t->effect==1?"RESTORE HYPE":"BOOST STYLE"):
             !factor?"IMMUNE":factor>10?"SUPER EFFECTIVE":factor<10?"RESISTED":"NORMAL DAMAGE";
        print_at(38,596,2,type_ink(t->type),"%s / %s",types[t->type],((const char *[]){"PHYSICAL","SPECIAL","STATUS"})[t->kind]);
        print_at(38,629,2,PAPER,"POWER %d   ACC %d",t->power,t->accuracy);
        print_at(38,663,2,GOLD,"PLAYS %d / %d",a->left[d->pos],t->limit);
        print_at(38,702,2,d->message[0]?HOT:MINT,"%s",d->message[0]?"NO PLAYS LEFT":effect);
    }
    for(int i=0;i<4;i++){
        bool on=d->pos==i;
        int x=434+(i%2)*278,y=595+i/2*71;
        const char *s=moves?tracks[a->moves[i]].name:((const char *[]){"TRACKS","INVENTORY","GEAR","RETREAT"})[i];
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
        Producer stats=artist(a->name,id,g->p.level,g->p.gear);
        machine(45,595,138,id,g->tick/7);
        print_at(213,603,3,GOLD,"%s / %s",rigs[id].name,rigs[id].type);
        print_at(213,648,2,PAPER,"STYLE %d   PRESENCE %d   CREATIVITY %d",stats.style,stats.presence,stats.creative);
        print_at(213,677,2,PAPER,"AURA %d   COMPOSURE %d   TEMPO %d",stats.max,stats.calm,stats.tempo);
        print_at(213,715,2,MINT,id==a->rig?"EQUIPPED    LEFT / RIGHT  BROWSE    B  BACK":"A  SWITCH FOR THIS SET    COSTS ONE TURN    B  BACK");
    }else if(d->mode==BATTLE_BAG){
        print_at(48,603,3,GOLD,"JUICE  X%d",g->p.juice);
        print_at(48,655,3,PAPER,"RESTORES %d HYPE. USES ONE TURN.",a->max/2);
        print_at(48,711,2,MINT,"A  USE       B  BACK");
    }else if(d->mode==RETREAT_CHECK){
        print_at(48,606,3,PAPER,"LEAVE THIS BATTLE?");
        select_bar(48,676,232,"YES",!d->pos);select_bar(300,676,232,"NO",d->pos);
    }else{
        const char *tag=d->mode==FACE_OFF?"CHALLENGER":d->mode==PERFORMING?"NOW PLAYING":d->mode==FADE_OUT?"KNOCKOUT":d->critical?"CRITICAL HIT":d->miss?"MISS":"THE CROWD";
        if(d->mode==REPORT&&!d->critical&&!d->miss)tag=d->damage?"HYPE DROP":"ON STAGE";
        print_at(47,600,2,GOLD,"%s",tag);
        para(47,637,3,50,PAPER,d->mode==PERFORMING?d->announce:d->message);
        print_at(833,713,2,MINT,(d->mode==PERFORMING||g->link.step==LINK_REPORT)?"A  SKIP":"A  NEXT");
        if(d->mode==REPORT&&g->tick%48<30)arrow_mark(955,719,MINT);
    }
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
    if(d->kind&&g->d->room==CLUB&&g->p.station)scenery(g->p.station,614);
    else blit(rr,stage,0,0,1024,614);
    for(int i=0;i<15;i++){
        int height=89+(i*19%28),lift=abs((g->tick+13*i)%42-21)/4;
        if(live&&!d->miss)lift+=impact/2;
        if(fall&&!b->hp)lift+=abs((g->tick+5*i)%38-19);
        fan(i%3?party:cast,8+i%4,i*74,385-lift+(live&&d->miss?14:0),height,i%2);
    }
    lamp(rr,55,271,64+impact,138);lamp(rr,969,267,64+impact,138);
    int shake=(g->tick%6<3?1:-1)*impact/2;
    int enemy_x=757+slide+(!d->actor?shake:0);
    SDL_RenderSetClipRect(rr,&(SDL_Rect){0,0,1024,346});
    if(g->link.step>=LINK_PICK&&g->link.step<=LINK_END){
        int model=g->link.seat;
        person(rr,model?producer:flex,walks[model][6],enemy_x,358-(d->actor?wave:0),261,false);
    }else fan(cast,d->kind?d->id%12:g->p.opponent,enemy_x,335-(d->actor?wave:0)+(!b->hp?fall:0),244,false);
    SDL_RenderSetClipRect(rr,NULL);
    // Support the receding sampler on a tabletop behind its front apron.
    if(!b->rig){
        for(int i=0;i<16;i++){
            int edge=48-3*i;
            box(618+slide+edge,252+3*i,282-2*edge,3,i?0x363049:0x7b6784);
        }
    }
    box(618+slide,300,282,55,INK);box(618+slide,303,282,4,GOLD);
    rear_machine(675+slide,331,164,b->rig,live&&d->actor?beat:2);
    int kick=live&&!d->actor&&d->timer%18<11;
    int shift=slide+(d->actor?shake:0);
    int sink=!a->hp?fall:0;
    SDL_RenderSetClipRect(rr,&(SDL_Rect){0,0,1024,574});
    box(176-slide,518,286,83,INK);box(174-slide,514,286,4,MINT);
    machine(248-slide,418,155,a->rig,live&&!d->actor?beat:2);
    stage_player(-17-shift,193+sink,376,kick);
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
        else snprintf(title,sizeof title,"%s",d->result==1?"SET WON":d->result==2?"RETREAT":"KNOCKOUT");
        card(13,573,997,183);
        print_at(47,600,3,GOLD,"%s",title);para(47,642,3,50,PAPER,d->message);
        print_at(833,714,2,MINT,"A  NEXT");return;
    }
    battle_menu(g);
}
