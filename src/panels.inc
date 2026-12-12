// SPDX-License-Identifier: GPL-3.0-only
static const char *looks[]={"PUFFS","TWISTS","CURLS","BOB","CUSTOM"};
static const char *tones[]={"ORIGINAL","DEEP","WARM","LIGHT"};
static const char *labels[]={"HAIR","CAP","HEADPHONES","SKIN","JACKET","PANTS","SNEAKERS","BEARD","CHAIN","TEE","HOOD","BACKPACK"};
static const char *part(Career *p,int j){
    int v=p->outfit[j];return !j?looks[v]:j==3?tones[v]:((const char *[]){"ORIGINAL","BLUE","RED","GOLD"})[v%4];
}
static void panels(Game *g){
    Career *p=&g->p;int i=g->row;
    card(69,68,886,622);
    int xp=115;
    if(g->page==PROFILE){
        print_at(xp,112,4,GOLD,"%s",p->name);avatar(g);
        Producer a=artist(p->name,p->machine<0?0:p->machine,p->level,p->gear);
        print_at(436,181,3,MINT,"LV %d    XP %d / 100",p->level,p->xp);
        print_at(436,236,3,PAPER,"REP %d    CASH %d",p->rep,p->cash);
        print_at(436,293,2,MINT,"%s / %s",p->machine<0?"NO MACHINE":rigs[p->machine].name,tiers[p->gear]);
        print_at(436,347,2,PAPER,"AURA %d      STYLE %d",a.max,a.style);
        print_at(436,393,2,PAPER,"PRESENCE %d  CREATIVITY %d",a.presence,a.creative);
        print_at(436,437,2,PAPER,"COMPOSURE %d TEMPO %d",a.calm,a.tempo);
        print_at(436,488,2,GOLD,"WINS %d   MEDALLIONS %d / 8",p->won,p->medals);
        print_at(xp,590,3,GOLD,"A  WARDROBE      B  BACK");
    }else if(g->page==PACK){
        print_at(xp,111,4,GOLD,"BAG");print_at(635,120,3,MINT,"CASH %d",p->cash);
        const char *entries[]={p->bike?"DIRT BIKE":p->job?"TEST PRESSING":"BIKE / LOCKED","WARDROBE","MISSIONS","JUICE"};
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
    }else if(g->page==CHANGE){
        print_at(xp,109,4,GOLD,g->d->room==PLAZA&&abs(g->d->inside.x-512)<110?"BARBERSHOP":"WARDROBE");avatar(g);
        for(int j=0;j<12;j++){
            int y=165+35*j;
            if(j==i)box(435,y-6,456,30,GOLD);
            print_at(449,y,2,j==i?INK:PAPER,"%s",labels[j]);
            print_at(703,y,2,j==i?INK:MINT,"%s",part(p,j));
        }
        print_at(xp,617,2,LILAC,"LEFT / RIGHT  CHANGE   A  DONE    MORE COLORS AT BODEGA");
    }else if(g->page==MARKET){
        print_at(xp,118,4,GOLD,"MACHINE EXCHANGE");
        print_at(650,118,3,MINT,"CASH %d",p->cash);
        int start=i<5?0:i-4;
        for(int j=start;j<rigcount&&j<start+5;j++){
            int y=216+52*(j-start);select_bar(xp,y,430,rigs[j].name,i==j);
            if(p->machines&(1<<j))print_at(466,y+14,2,i==j?INK:MINT,p->machine==j?"IN USE":"OWNED");
            else print_at(466,y+14,2,i==j?INK:PAPER,"%d",rigs[j].price);
        }
        machine(596,210,222,i,g->tick/6);
        print_at(xp,509,2,MINT,"%s / %s",rigs[i].type,rigs[i].hint);
        print_at(xp,586,2,PAPER,(p->machines&(1<<i))?"A  EQUIP            B  LEAVE":"A  BUY AND EQUIP    B  LEAVE");
    }else if(g->page==SHOP){
        int shop=g->d->room==PLAZA?2:g->d->room==WAX;
        print_at(xp,118,4,GOLD,shop==2?"THREAD HOUSE":shop?"NEEDLE DROP":"BODEGA");
        print_at(650,118,3,MINT,"CASH %d",p->cash);
        for(int j=0;j<4;j++){
            int id=stock[shop][j];
            select_bar(xp,210+52*j,756,items[id].name,i==j);
            print_at(723,222+52*j,2,i==j?INK:GOLD,"%d",id==1&&p->gear<5?costs[p->gear+1]:items[id].price);
        }
        para(xp,467,3,40,PAPER,items[stock[shop][i]].desc);
        print_at(xp,592,2,MINT,"A  BUY      B  LEAVE");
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
            if(t->field)print_at(545,475,2,MINT,"FIELD / %d MEDALLIONS",t->field-1);
            print_at(545,414,2,GOLD,"%s",((const char *[]){"DIRECT","RECOVER","BOOST","SLOW","ECHO","STUN","CHARGE","DRAIN"})[t->effect]);
        }
        print_at(xp,602,2,LILAC,"A  EQUIP / PLAY    X  PREVIEW    Y  FIELD    B  BACK");
    }
}
