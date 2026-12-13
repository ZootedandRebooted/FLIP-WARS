// SPDX-License-Identifier: GPL-3.0-only
static void hub_meter(int x,int y,int tick){
    for(int i=0;i<11;i++){
        int h=4+abs((tick/2+i*5)%34-17)*2;
        box(x+i*12,y-h,8,h,i<6?MINT:i<9?GOLD:HOT);
    }
}
static void hub_invite(const Social *h){
    if(!h->nonce)return;
    const char *what[]={"BEAT BATTLE","CITY WALK","FRIEND REQUEST"};
    fill(0,0,1024,768,INK,154);
    card(163,236,698,294);
    link_center(512,282,3,MINT,h->sent?"INVITE SENT":"INCOMING INVITE");
    link_center(512,334,6,PAPER,h->pending);
    link_center(512,408,3,GOLD,what[h->mode]);
    link_center(512,474,2,PAPER,h->sent?"WAITING FOR A REPLY      B  CANCEL":"A  ACCEPT         B  DECLINE");
}
static void hub_pages(Game *g){
    Link *l=&g->link;Social *h=&l->hub;
    const char *items[]={"FIND A BATTLE","PRODUCERS","FRIENDS","PUBLIC LOBBIES","ONLINE PLAZA","LEADERBOARD"};
    const char *tips[]={"Match with the next available producer. Every win counts.",
        "Meet producers online. Invite them to battle or walk.",
        "See who's around and challenge a friend.",
        "Join an open set or host your own battle or walk.",
        "Walk through Crossroads and trade beats with the crowd.",
        "See the top 25 producers by ranked wins."};
    const char *statuses[]={"ONLINE","SEARCHING","BEAT BATTLE","CITY WALK","IN PLAZA","IN A SET","BUSY","OFFLINE"};
    const char *tip="A  SELECT       B  BACK";
    if(!h->plaza)street_scene(rr,g->a,g->d,true);
    fill(0,0,1024,768,INK,115);
    card(57,66,910,634);
    print_at(102,109,5,PAPER,"ONLINE");print_at(311,109,5,GOLD,"HUB");
    hub_meter(428,145,g->tick);
    if(l->step==LINK_HUB||h->plaza){
        print_at(640,116,3,MINT,"%s",h->name);
        print_at(640,149,2,LILAC,"%d ONLINE   %d WIN%s",1+h->online,h->wins,h->wins==1?"":"S");
    }
    box(99,184,823,4,0x514266);
    if(l->step==LINK_RIG){
        Actor preview={.dir=DOWN};
        indoor_actor(rr,&preview,876,176,93);
        link_center(702,108,2,LILAC,g->online_saved?"STORY LOOK":"STARTER LOOK");
        link_center(702,137,3,MINT,part(&g->p,HAIR));
        print_at(105,219,3,MINT,"CHOOSE YOUR SAMPLER");
        print_at(537,222,2,GOLD,l->own_cut.bpm?"SHARING HOME CUT / %d BPM":"SIGNATURE SET / PRIVATE",l->own_cut.bpm);
        for(int i=0;i<3;i++){
            int x=236+i*276;bool on=l->rig==i;
            box(x-128,276,256,255,on?GOLD:0x43365d);
            box(x-123,281,246,202,0x18152c);
            machine(x-88,294,176,i,on?g->tick/7:2);
            link_center(x,500,2,on?INK:PAPER,rigs[i].name);
        }
        link_center(512,557,2,PAPER,rigs[l->rig].hint);
        link_center(512,586,2,LILAC,"YOUR NAME AND WINS ARE PUBLIC.");
        link_center(512,610,2,LILAC,g->p.outfit[HAIR]==4?
            "OTHERS SEE TWISTS WITH YOUR OUTFIT. YOUR ART STAYS HERE.":
            "PLAYERS IN YOUR SESSION SEE YOUR LOOK AND OUTFIT.");
        tip="LEFT / RIGHT  BROWSE        A  GO ONLINE        B  TITLE";
    }else if(l->step==LINK_NAME){
        print_at(105,220,3,MINT,"PICK YOUR PRODUCER NAME");
        print_at(105,262,2,LILAC,"USE A STAGE NAME. THIS DEVICE WILL REMEMBER IT.");
        box(108,304,804,71,INK);
        for(int i=0;i<10;i++){
            int x=227+i*58;
            if(i<(int)strlen(h->name))print_at(x+5,321,5,GOLD,"%c",h->name[i]);
            box(x,361,36,4,i==(int)strlen(h->name)?MINT:0x55466a);
        }
        for(int i=0;i<36;i++){
            int x=178+(i%9)*75,y=394+i/9*55;
            box(x,y,65,46,h->key==i?GOLD:0x3a3051);
            print_at(x+23,y+10,4,h->key==i?INK:PAPER,"%c","ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"[i]);
        }
        tip="A  TYPE      B  ERASE / BACK      START  REGISTER";
    }else if(l->step==LINK_ERROR){
        link_center(512,305,4,HOT,"CONNECTION CLOSED");
        para(159,407,3,38,PAPER,l->problem);
        tip="A  RETURN TO SAMPLERS";
    }else if(l->step==LINK_CONNECT||l->step==LINK_APPROVE||h->busy||
             (h->status>=SEEKING&&h->status<=OPEN_WALK)){
        bool waiting=h->status==SEEKING||h->status==OPEN_BEATS||h->status==OPEN_WALK;
        const char *labels[]={"CONNECTING","FINDING A BATTLE","HOSTING A BATTLE","HOSTING A WALK"};
        link_center(512,245,4,GOLD,waiting?labels[h->status]:"CONNECTING");
        machine(417,316,190,l->rig,g->tick/6);
        for(int i=0;i<5;i++)box(436+i*34,535,19,8,i==g->tick/8%5?MINT:0x57496f);
        link_center(512,583,2,PAPER,waiting?(h->status==SEEKING?"WAITING FOR ANOTHER PRODUCER TO SEARCH.":"YOUR PUBLIC LOBBY IS OPEN."):
                   "THE FIRST CONNECTION CAN TAKE A MINUTE.");
        tip=h->busy?"PLEASE WAIT":"B  CANCEL";
    }else if(h->page==HUB_MAIN){
        for(int i=0;i<6;i++){
            int y=223+i*58;
            bool on=i==h->main;
            box(105,y,416,51,on?GOLD:0x332b49);
            box(105,y,5,51,on?PAPER:0x55476b);
            print_at(129,y+15,3,on?INK:PAPER,"%s",items[i]);
            if(on)print_at(485,y+14,3,INK,">");
        }
        box(553,223,364,343,0x17142a);
        machine(644,241,182,l->rig,g->tick/7);
        link_center(735,442,2,MINT,rigs[l->rig].name);
        para(574,481,2,27,PAPER,tips[h->main]);
        print_at(113,592,2,MINT,"LEFT  INVITES   %s",h->private_invites?"FRIENDS ONLY":"EVERYONE");
        print_at(627,592,2,MINT,"Y  CHANGE SAMPLER");
        tip="A  SELECT        B  GO OFFLINE";
    }else if(h->page==HUB_PERSON||h->page==HUB_DROP){
        int i=hub_lookup(h,h->focus);Contact *p=i>=0?&h->people[i]:NULL;
        print_at(118,239,5,PAPER,"%s",h->focus);
        if(p)print_at(118,304,2,MINT,"%s",statuses[p->state]);
        if(h->page==HUB_DROP){
            print_at(118,389,3,HOT,"REMOVE FROM FRIENDS?");
            tip="A  REMOVE FRIEND       B  KEEP";
        }else{
            const char *acts[]={"INVITE TO BATTLE","INVITE TO WALK",p&&p->pal?"REMOVE FRIEND":"ADD FRIEND"};
            for(int j=0;j<3;j++)select_bar(116,370+j*67,392,acts[j],h->row==j);
            if(p&&p->state!=OFFLINE){
                machine(607,279,212,p->rig,g->tick/8);
                link_center(713,519,2,MINT,rigs[p->rig].name);
                print_at(118,581,2,LILAC,"%d RANKED WIN%s",p->wins,p->wins==1?"":"S");
            }
        }
    }else{
        int ids[HUB_MAX],extra=h->page==HUB_PUBLIC?2:0;
        bool ranks=h->page==HUB_RANKS;
        int n=ranks?h->rank_count:hub_list(h,ids)+extra;
        const char *title=h->page==HUB_PEOPLE?"PRODUCERS":h->page==HUB_FRIENDS?"FRIENDS":ranks?"WORLD LEADERBOARD":"PUBLIC LOBBIES";
        print_at(110,219,3,MINT,"%s",title);
        if(n)print_at(761,222,2,LILAC,"%d / %d",h->row+1,n);
        int start=h->row/6*6;
        for(int i=start;i<n&&i<start+6;i++){
            int y=273+(i-start)*56;
            bool on=i==h->row;
            box(106,y,810,47,on?GOLD:0x332b49);
            Color fg=on?INK:PAPER;
            if(i<extra){
                print_at(130,y+13,3,fg,i?"+ HOST CITY WALK":"+ HOST BEAT BATTLE");
                continue;
            }
            Contact *p=ranks?&h->ranks[i]:&h->people[ids[i-extra]];
            if(ranks){
                print_at(128,y+13,3,fg,"%02d   %s",i+1,p->name);
                print_at(593,y+14,3,fg,"%d WIN%s",p->wins,p->wins==1?"":"S");
            }else{
                print_at(128,y+13,3,fg,"%s",p->name);
                if(p->pal)print_at(343,y+16,2,on?INK:GOLD,"FRIEND");
                print_at(555,y+13,3,on?INK:p->state==OFFLINE?LILAC:MINT,"%s",statuses[p->state]);
            }
        }
        if(!n){
            link_center(512,369,3,PAPER,ranks?"NO RANKED WINS YET":h->page==HUB_FRIENDS?"NO FRIENDS YET":"YOU'RE FIRST ON THE BLOCK");
            link_center(512,437,2,MINT,ranks?"WIN A SET IN FIND A BATTLE TO GET ON THE BOARD.":
                h->page==HUB_FRIENDS?"SELECT A PRODUCER AND CHOOSE ADD FRIEND.":"FRIENDS WILL APPEAR HERE WHEN THEY CONNECT.");
        }
        tip=ranks?"UP / DOWN  SCROLL       B  BACK":extra?"A  HOST OR JOIN       B  BACK":"A  VIEW PRODUCER       B  BACK";
    }
    box(99,627,823,3,0x514266);
    link_center(512,651,2,h->timer?GOLD:MINT,h->timer?h->notice:tip);
    hub_invite(h);
}
static void plaza_hud(Game *g){
    Link *l=&g->link;Social *h=&l->hub;
    if(h->page!=HUB_MAIN){hub_pages(g);return;}
    int total=1,near=hub_near(l);
    for(int i=0;i<=CROWD;i++){
        bool self=i==CROWD;
        if(!self&&!h->visitors[i].name[0])continue;
        if(!self)total++;
        Actor *p=self?&l->me:&h->visitors[i].actor;
        int x=vx(&l->me,p->x),y=vy(&l->me,p->y)-87-(p->y-448)*57/392;
        const char *name=self?h->name:h->visitors[i].name;
        int w=(int)strlen(name)*12+18;
        if(!self&&abs(p->x-l->me.x)<96&&abs(p->y-l->me.y)<46)y-=32;
        box(x-w/2,y,w,26,self?GOLD:i==near?MINT:INK);
        link_center(x,y+6,2,self||i==near?INK:PAPER,name);
    }
    fill(20,20,490,58,INK,235);
    print_at(40,38,3,MINT,"ONLINE PLAZA   %d / %d",total,CROWD);
    if(l->jam_clock||h->timer){
        fill(20,89,520,39,INK,222);
        if(l->jam_clock)print_at(40,101,2,GOLD,"%s DROPS A BEAT",h->jam);
        else print_at(40,101,2,GOLD,"%s",h->notice);
    }
    fill(17,713,990,42,INK,235);
    link_center(512,727,2,PAPER,"A  MEET     B  RUN     B+Y  PLAY BEAT     Y  PRODUCERS     START  HUB");
    hub_invite(h);
}
