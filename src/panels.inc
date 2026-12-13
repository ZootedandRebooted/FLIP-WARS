// SPDX-License-Identifier: GPL-3.0-only
#include "fitting.inc"
#include "shops.inc"
static void supply_view(Game *g){
    Career *p=&g->p;
    fill(0,0,1024,768,INK,112);
    if(g->page==CHECK_IN||g->page==COUNTER){
        bool studio=g->page==CHECK_IN;
        card(89,328,846,371);
        print_at(129,364,3,GOLD,"%s",studio?"MISS VEE / STUDIO":g->d->room==WAX?"JUNE / NEEDLE DROP":"LEN / THE BODEGA");
        print_at(720,364,3,MINT,"$%d",p->cash);
        print_at(129,421,2,PAPER,studio?"Rest here for free. Return here after a loss.":"What can I do for you?");
        const char *options[]={"BUY","SELL",g->d->room==WAX?"GEAR & RECORDS":"SAMPLES & CLOTHING","LEAVE"};
        for(int i=0;i<(studio?3:4);i++)
            select_bar(125,464+51*i,768,studio?((const char *[]){"CHECK IN","ADVICE / MAIL","LEAVE"})[i]:options[i],g->row==i);
        return;
    }
    bool bag=g->page==POUCH;
    card(48,56,928,638);
    print_at(90,99,4,GOLD,bag?"SUPPLIES":g->sub?"SELL":"BUY");
    print_at(650,111,3,MINT,"CASH  $%d",p->cash);
    print_at(98,176,2,LILAC,"ITEM                    OWN");
    for(int j=0;j<supply_count(g);j++){
        int id=supply_id(g,j);
        select_bar(83,206+j*53,409,goods[id].name,j==g->row);
        print_at(398,216+j*53,3,j==g->row?INK:MINT,"%3d",*amount(p,id));
    }
    int id=supply_id(g,g->row);
    print_at(531,215,3,GOLD,"%s",goods[id].name);
    para(531,276,3,21,PAPER,goods[id].desc);
    if(!bag){
        int price=g->sub?goods[id].price/2:goods[id].price;
        print_at(531,432,3,MINT,"EACH   $%d",price);
        print_at(531,482,3,PAPER,"QTY   < %02d >",g->quantity);
        print_at(531,554,4,GOLD,"$%d",price*g->quantity);
    }else{
        print_at(531,435,3,MINT,"STAMINA  %d",p->hp);
        print_at(531,482,3,MINT,"QUIET STEPS  %d",p->pass);
    }
    print_at(93,644,2,LILAC,bag?"UP / DOWN  ITEM      A  USE      B  BACK":"UP / DOWN  ITEM   LEFT / RIGHT  QTY    A  CONFIRM    B  BACK");
}
static void panels(Game *g){
    Career *p=&g->p;int i=g->row;
    card(69,68,886,622);
    int xp=115;
    if(g->page==PROFILE){
        print_at(xp,112,4,GOLD,"%s",p->name);avatar(g);
        Producer a=story_artist(p->name,p->machine<0?0:p->machine,p->level,p->gear);
        print_at(436,181,3,MINT,"LV %d    XP %d / 100",p->level,p->xp);
        print_at(436,236,3,PAPER,"REP %d    CASH %d",p->rep,p->cash);
        print_at(436,293,2,MINT,"%s / %s",p->machine<0?"NO MACHINE":rigs[p->machine].name,tiers[p->gear]);
        print_at(436,347,2,PAPER,"AURA %d      STYLE %d",a.max,a.style);
        print_at(436,393,2,PAPER,"PRESENCE %d  CREATIVITY %d",a.presence,a.creative);
        print_at(436,437,2,PAPER,"COMPOSURE %d TEMPO %d",a.calm,a.tempo);
        print_at(436,488,2,GOLD,"WINS %d   BADGES %d / 8",p->won,p->medals);
        print_at(xp,590,3,GOLD,"A  WARDROBE      B  BACK");
    }else if(g->page==PACK){
        print_at(xp,111,4,GOLD,"BAG");print_at(635,120,3,MINT,"CASH %d",p->cash);
        const char *entries[]={p->bike?"DIRT BIKE":p->job?"TEST PRESSING":"BIKE / LOCKED","WARDROBE","MISSIONS","SUPPLIES"};
        for(int j=0;j<4;j++)select_bar(xp,220+65*j,353,entries[j],j==i);
        if(!i&&p->bike){
            ride(rr,688,456,213,RIGHT,false);
            print_at(552,485,3,GOLD,p->riding?"A  DISMOUNT":"A  RIDE");
        }else{
            print_at(534,224,3,MINT,"JUICE X%d",p->juice);
            print_at(534,279,3,PAPER,"SAMPLES X%d",p->bag[2]);
            print_at(534,334,3,PAPER,"VINYL X%d",p->bag[6]);
            print_at(534,389,3,PAPER,"STUDIO KIT %s",p->bag[3]?"YES":"NO");
            print_at(534,444,3,PAPER,"MOD TIER %d",p->gear);
        }
        print_at(xp,575,2,LILAC,"A  SELECT      B  BACK      START  CLOSE");
    }else if(g->page==JOB){
        print_at(xp,111,4,GOLD,"MISSIONS");
        for(int j=0;j<3;j++){
            print_at(xp,205+135*j,3,MINT,"%s / %s",jobs[j][0],(j==0?p->bike:j==1?p->extra:p->sales)?"DONE":jobs[j][2]);
            para(xp,251+135*j,2,61,PAPER,jobs[j][1]);
        }
        if(p->champion)print_at(xp,600,2,GOLD,"ENCORE / VISIT THE WEST SHOP IN SALT QUAY");
        else if(p->bike)print_at(xp,600,2,GOLD,"MISS VEE / %s IN %s",venues[p->medals].name,venues[p->medals].area);
        else print_at(xp,600,2,GOLD,p->job?"MISS VEE / NORTH TO NEEDLE DROP":"MISS VEE / MEET ME OUTSIDE");
    }else if(g->page==LEARN){
        print_at(xp,118,3,GOLD,"EQUIP %s",tracks[g->selected].name);
        print_at(xp,188,2,MINT,"CHOOSE A SLOT TO REPLACE");
        for(int j=0;j<4;j++)select_bar(xp,265+60*j,680,tracks[p->kit[j]].name,i==j);
        print_at(xp,570,2,PAPER,"A  EQUIP    B  KEEP CURRENT SET");
    }else{
        print_at(xp,112,4,GOLD,"TRACKS");
        int first=i<7?0:i-6;
        for(int j=first;j<=library_size(p)&&j<first+7;j++){
            int id=library_id(p,j-1);
            select_bar(xp,182+53*(j-first),341,j?tracks[id].name:"CURBSIDE",j==i);
            if(!j)continue;
            for(int n=0;n<4;n++)if(p->kit[n]==id)print_at(462,195+53*(j-first),2,MINT,"%d",n+1);
        }
        if(!i){
            print_at(552,226,3,MINT,"CURBSIDE");
            print_at(552,290,2,PAPER,"ORIGINAL LOOP / 92 BPM");
            print_at(552,359,3,GOLD,g->audio&&g->audio->playing?"A  STOP":"A  PLAY");
        }else{
            Track *t=&tracks[library_id(p,i-1)];
            print_at(545,226,3,MINT,"%s",types[t->type]);
            print_at(545,295,2,PAPER,"POWER %d    ACC %d",t->power,t->accuracy);
            print_at(545,350,2,PAPER,"PLAYS %d    CRIT %d",t->limit,t->crit);
            if(t->field)print_at(545,475,2,MINT,"FIELD / %d BADGES",t->field-1);
            print_at(545,414,2,GOLD,"%s",((const char *[]){"DIRECT","RECOVER","BOOST","SLOW","ECHO","STUN","CHARGE","DRAIN"})[t->effect]);
        }
        print_at(xp,602,2,LILAC,"A  EQUIP / PLAY    LEFT  PREVIEW    Y  FIELD    B  BACK");
    }
}
