// SPDX-License-Identifier: GPL-3.0-only
static void quarter(SDL_Texture *tex,int n,int h){
    SDL_Rect src={n%2*724+3,n/2*543+3,718,537};
    SDL_RenderCopy(rr,tex,&src,&(SDL_Rect){0,0,1024,h});
}
static void scenery(int n,int h){
    if(n==0)blit(rr,floor_art,0,0,1024,h);
    else quarter(n>4?show2:show1,(n-1)%4,h);
}
static void club_scene(Game *g){
    Career *p=&g->p;Actor *a=&g->d->inside;int n=p->station;
    Venue *v=venues+n;
    if(g->d->room==PASSAGE){line_scene(g);return;}
    if(g->d->room>=WEST_MARKET){side_scene(g);return;}
    if(g->d->room==PLAZA){
        city_scene(g);return;
    }else{
        scenery(n,768);
        int bounce=abs((g->tick%40)-20);
        for(int i=0;i<8;i++){
            int x=161+(i%2)*696,y=300+101*(i/2);
            lamp(rr,x,y,87,55+bounce*3);
        }
        if(g->page==FINALE)return;
        int portrait=n==8?finalists[p->elite%4].portrait:n;
        // Each backdrop has a different counter and a different floor edge.
        int counter=(int[]){153,202,204,208,204,230,176,197,203}[n];
        SDL_RenderSetClipRect(rr,&(SDL_Rect){0,0,1024,counter});
        person(rr,cast,artists[portrait],512,counter+23,VENUE_HEIGHT,false);
        SDL_RenderSetClipRect(rr,NULL);
        rear_machine(470,counter+29,84,n==8?finalists[p->elite%4].rig:v->rig,g->tick/8);
        // The porch starts below a fence. Stagger both banks around the aisle.
        for(int row=n==8?1:0;row<4;row++)for(int side=0;side<2;side++)for(int j=0;j<3;j++){
            int i=row*6+side*3+j;
            int stride=(int[]){89,100,97,100,99,96,92,90,119}[n];
            int x=368-stride*j-12*(row%2);
            if(side)x=1024-x;
            int y=337+108*row+(j==1?9:0);
            if(n==6)y-=16;
            int pose=(i*7+3*n)%20;
            bool guest=pose>=16;
            if(guest)pose-=4;
            standing(guest?cast:party,guest?artists[pose]:dancers[pose],x,y,VENUE_HEIGHT-6+abs((g->tick+7*i)%40-20)/4,side);
        }
        if(n<8&&!(p->resident&(1<<n))){
            bool rival=n&&!(n%2)&&!(p->rivals&(1<<n));
            int offset=g->page==MEET&&g->approach&&g->clock<24?(24-g->clock)*4:0;
            standing(cast,artists[rival?p->opponent:(n+5)%12],512+offset,RESIDENT_FEET-offset/2,VENUE_HEIGHT,offset>0);
            print_at(505,258-bounce/5,3,GOLD,"!");
        }
        indoor_actor(rr,a,a->x,a->y,VENUE_HEIGHT);
    }
    int w=(int)strlen(v->name)*18+58;
    fill(997-w,30,w,52,INK,225);print_at(1020-w,46,3,GOLD,"%s",v->name);
    if(n<8){
        int left=(!(p->resident&(1<<n)))+(n&&!(n%2)&&!(p->rivals&(1<<n)));
        fill(749,87,248,38,INK,232);
        if(left)print_at(765,99,2,MINT,"OPENERS LEFT  %d",left);
        else print_at(765,99,2,MINT,"HEADLINER READY");
    }
}
static void tour_ui(Game *g){
    Career *p=&g->p;
    if(g->page==TOUR&&g->sub){line_map(g);return;}
    if(g->page==TOUR){
        card(30,41,964,680);print_at(68,85,4,GOLD,"THE CIRCUIT");
        print_at(685,96,2,MINT,"%d / 8 BADGES",p->medals);
        for(int i=0;i<=9;i++){
            int y=156+49*i;
            select_bar(63,y,356,!i?"CROSSROADS":i==9?"THE STOOP":venues[i-1].area,g->row==i);
            print_at(429,y+11,2,i<=p->medals?GOLD:MINT,"%s",!i?"":i<=p->medals?"WIN":i>p->medals+1?"-":">");
        }
        if(!g->row){
            blit(rr,radar,615,180,199,199);
            marker(rr,635+(g->a->x-112)*150/1210,200+(g->a->y-448)*146/480,g->a->dir);
            para(517,423,2,34,PAPER,"West Market to the left. Uptown under the train. Rail Yard to the right. Home by the west steps.");
        }else{
            Venue *v=venues+g->row-1;
            print_at(523,172,3,MINT,"%s",v->name);
            bool seen=g->row<=p->medals||(p->flags&(REACHED<<(g->row-1)));
            print_at(523,214,2,LILAC,"%s",g->row>p->medals+1?"LOCKED":seen?"VISITED / A TO RETURN":g->row==1?"HEAD EAST UNDER THE TRAIN":"CROSS THE EAST BRIDGE");
            fan(cast,g->row==9?11:g->row-1,709,398,158,0);
            print_at(523,418,3,PAPER,"%s / LV %d",v->boss,show_level(p,g->row-1)+(g->row==9));
            print_at(523,480,2,GOLD,"%s / %s",v->genre,rigs[v->rig].type);
            if(g->row<9){
                badge_pin(g->row-1,860,319,4,g->row<=p->medals);
                print_at(523,524,2,PAPER,"%s BADGE",v->medal);
            }else print_at(523,524,2,PAPER,"CIRCUIT CHAMPIONSHIP");
            print_at(523,565,2,MINT,"%s",g->row==9?"FINAL BROADCAST":tracks[v->track].name);
        }
        print_at(68,653,2,LILAC,"LEFT / RIGHT  LOST LINES    Y  TOWN MAP    A  VISIT    B  CLOSE");
    }else if(g->page==MEET){
        if(g->approach&&g->clock<24)return;
        card(31,490,962,255);print_at(60,516,3,GOLD,"%s",g->talker);
        typed(g,60,559,3,49,g->speech);
        select_bar(60,684,305,*meeting_state(p,g->contact)==BEATEN?"REMATCH":"BATTLE",g->row==0);
        select_bar(383,684,263,"NOT NOW",g->row==1);
        print_at(710,697,2,MINT,"A  PICK   B  PASS");
    }else if(g->page==CHAPTER){
        int n=p->station;
        if(!g->row)dialogue(venues[n].boss,venues[n].story);
        else{
            char text[180];
            snprintf(text,sizeof text,"East to %s. Win the opener, collect two samples and mix a reel. Beat the closer to reach %s.",passages[n].name,venues[n+1].area);
            dialogue(lines[28+n][0],text);
        }
    }else if(g->page==FINALE){
        fill(0,0,1024,768,INK,68);
        card(96,102,830,198);print_at(156,146,6,GOLD,"CIRCUIT CHAMPION");
        print_at(159,230,4,MINT,"%s",p->name);
        standing(cast,artists[p->opponent],324,500,ROOM_HEIGHT,false);
        standing(locals,vee_pose,700,500,ROOM_HEIGHT,true);
        Actor end={.dir=DOWN};indoor_actor(rr,&end,512,500,ROOM_HEIGHT);
        if(!g->row){
            char msg[191];snprintf(msg,sizeof msg,"%s switches the feed. A train door bangs. The block claps on the two. Then the label boss says it. Erase their names.",p->rival);
            dialogue(lines[8][0],msg);
        }else if(g->row==4)dialogue(p->rival,"Next up, the live album. Go back to every club for an encore battle. Then meet me on these steps.");
        else dialogue(lines[8+g->row][0],lines[8+g->row][1]);
    }
}
