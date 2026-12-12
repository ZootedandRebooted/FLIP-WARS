// SPDX-License-Identifier: GPL-3.0-only
static void fan(SDL_Texture *sheet,int n,int x,int y,int size,int flip){
    int l=(n%4)*313,t=(n/4)*313;
    if(sheet==party){t=(int[]){1,325,632,944}[n/4];}
    int h=sheet==party?(int[]){320,300,305,309}[n/4]:310;
    SDL_Rect src={l+2,t,309,h},dest={x-size/2,y-size,size,size};
    SDL_RenderCopyEx(rr,sheet,&src,&dest,0,NULL,flip?SDL_FLIP_HORIZONTAL:SDL_FLIP_NONE);
}
static void hype(Producer *a,int x,int y){
    card(x,y,459,147);
    print_at(x+23,y+23,3,PAPER,"%s",a->name);
    print_at(x+356,y+25,2,GOLD,"LV %d",a->level);
    print_at(x+24,y+61,2,MINT,"%s / %s",rigs[a->rig].name,rigs[a->rig].type);
    box(x+22,y+89,415,11,INK);box(x+22,y+89,415*a->shown/a->max,11,a->shown*4>a->max?0x7ef092:HOT);
    print_at(x+23,y+111,2,PAPER,"HYPE  %d / %d",a->shown,a->max);
    print_at(x+295,y+111,2,GOLD,"%s",a->stun?"STUN":a->echo?"ECHO":a->boost?"BOOST":a->slow?"SLOW":a->charge>=0?"BUILD":"");
}
static void arena(Game *g){
    Duel *d=&g->match;Producer *a=d->side,*b=a+1;
    bool live=d->mode==4&&g->page==FIGHT;
    int wave=live?abs((d->timer%16)-8):0;
    int impact=live?(d->critical?4:2)*wave:0;
    int beat=g->tick/6;
    if(d->kind&&g->d->room==CLUB&&g->p.station)scenery(g->p.station,614);
    else blit(rr,stage,0,0,1024,614);
    for(int i=0;i<15;i++){
        int height=89+(i*19%28),lift=abs((g->tick+13*i)%42-21)/4;
        if(live&&!d->miss)lift+=impact/2;
        fan(i%3?party:cast,8+i%4,i*74,385-lift+(d->miss?14:0),height,i%2);
    }
    lamp(rr,55,271,64+impact,138);lamp(rr,969,267,64+impact,138);
    int enemy_x=757+((live&&!d->actor)?impact/2:0);
    fan(cast,g->match.kind?g->match.id%12:g->p.opponent,enemy_x,335-wave,244,false);
    box(618,300,282,55,INK);box(618,303,282,4,GOLD);
    machine(706,266,96,b->rig,live&&d->actor?beat:2);
    int kick=live&&!d->actor&&d->timer%18<11;
    int shift=(live&&d->actor)?impact/2:0;
    box(176,518,286,83,INK);box(174,514,286,4,MINT);
    machine(248,428,155,a->rig,live&&!d->actor?beat:2);
    int skin=g->p.outfit[0];
    if(skin>=2&&skin!=4){
        Actor pose={.dir=UP,.walk=kick?20:0};hero(rr,&pose,166,680+shift,384);
        box(211,444+kick*20,94,32,0x193d53);box(289,451+kick*20,36,27,0xd29c72);
    }else{
        SDL_Rect src={kick*627,(skin==1)*627,627,627},dst={-17-shift,193,376,376};
        SDL_RenderCopy(rr,skin==4&&private_perf?private_perf:styled_perf?styled_perf:performer,&src,&dst);
        costume(rr,155,556,363,UP);
    }
    if(live&&d->clip>=0){
        int origin=d->actor?732:333;int target=d->actor?333:732;
        for(int i=0;i<14;i++){
            int u=(i*5+g->tick*2)%70;
            int x=origin+(target-origin)*u/70,y=(d->actor?309:491)+(d->actor?180:-180)*u/70;
            int amp=5+abs((u+tracks[d->clip].visual*13)%27-14)*2;
            box(x,y-amp,6,amp*2,d->critical?GOLD:MINT);
        }
    }
    hype(b,23,17);hype(a,537,422);
    if(g->page==RESULT){dialogue(d->result==1?"SET WON":d->result==2?"RETREAT":"KNOCKOUT",d->message);return;}
    card(14,581,996,174);
    if(d->mode==4){
        para(45,620,3,50,PAPER,d->message);
        print_at(49,706,2,GOLD,"%s",d->miss?"THE ROOM GOES QUIET":d->critical?"THE CROWD ERUPTS":d->damage?"THE CROWD MOVES":"THE SET CONTINUES");return;
    }
    if(d->mode==3){
        print_at(44,608,3,GOLD,"%s / TIER %d",rigs[a->rig].name,g->p.gear+1);
        print_at(44,662,2,PAPER,"AURA %d  STYLE %d  PRESENCE %d  CREATIVITY %d  COMPOSURE %d  TEMPO %d",a->max,a->style,a->presence,a->creative,a->calm,a->tempo);
        print_at(44,707,2,MINT,"A OR B  BACK");return;
    }
    if(d->mode==2){
        print_at(48,623,3,GOLD,"JUICE X%d / RESTORE HALF HYPE",g->p.juice);
        print_at(48,699,2,MINT,"A  USE       B  BACK");return;
    }
    if(!d->mode)para(44,607,2,29,PAPER,d->message);
    else{
        Track *t=tracks+a->moves[d->pos];
        print_at(40,609,2,MINT,"%s / %s",types[t->type],((const char *[]){"PHYSICAL","SPECIAL","STATUS"})[t->kind]);
        print_at(40,649,2,PAPER,"POWER %d   ACC %d",t->power,t->accuracy);
        print_at(40,692,2,GOLD,"PLAYS %d / %d",a->left[d->pos],t->limit);
    }
    for(int i=0;i<4;i++){
        int x=421+(i%2)*284,y=607+i/2*62;
        const char *s=d->mode?tracks[a->moves[i]].name:((const char *[]){"TRACKS","INVENTORY","GEAR","RETREAT"})[i];
        if(d->pos==i)box(x,y,271,51,GOLD);
        print_at(x+11,y+16,strlen(s)>14?2:3,d->pos==i?INK:PAPER,"%s",s);
    }
}
