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
    if(g->d->room==PLAZA){
        quarter(squares,v->district,768);
        lamp(rr,512,256,78,100+abs(g->tick%86-43));
        for(int i=0;i<6;i++){
            int xx=178+(i%2)*620+abs((g->tick/2+i*92)%120-60);
            fan(cast,(i+n*2)%12,xx,422+i/2*94+abs((i*17+g->tick)%90-45)/8,106,i%2);
        }
        if(v->district==0||v->district==1){
            if(v->district==1){fill(36,302,184,40,INK,235);print_at(58,315,2,MINT,"BARBERSHOP");}
            fill(745,302,236,40,INK,235);
            print_at(766,315,2,MINT,v->district==1?"THREAD HOUSE":"MACHINE EXCHANGE");
        }
        if(p->riding)ride(rr,a->x,a->y,159,a->dir,g->spin);
        else hero(rr,a,a->x,a->y,128);
    }else{
        scenery(n,768);
        int bounce=abs((g->tick%40)-20);
        for(int i=0;i<8;i++){
            int x=161+(i%2)*696,y=300+101*(i/2);
            lamp(rr,x,y,87,55+bounce*3);
        }
        int portrait=n==8?finalists[p->elite%4].portrait:n;
        fan(cast,portrait,512,n==0?207:262,161,0);
        machine(477,n==0?135:190,72,n==8?finalists[p->elite%4].rig:v->rig,g->tick/8);
        for(int row=0;row<5;row++)for(int side=0;side<2;side++)for(int j=0;j<3;j++){
            int i=row*6+side*3+j;
            int x=411-90*j-(row%2)*29;
            if(side)x=1024-x;
            int y=346+79*row+16*(j%2)-abs((g->tick+7*i)%40-20)/2;
            bool guest=(i+n)%4==1;
            int pose=(i*5+3*n+row)%12;
            if(guest)pose=12+(i/3+n)%4;
            fan(guest?cast:party,pose,x,y,98+row*6,side);
        }
        if(n<8&&!(p->resident&(1<<n))){
            bool rival=n&&!(n%2)&&!(p->rivals&(1<<n));
            fan(cast,rival?p->opponent:(n+5)%12,512,421,109,0);
            print_at(505,275-bounce/3,4,GOLD,"!");
        }
        hero(rr,a,a->x,a->y,119);
    }
    int w=(int)strlen(v->name)*18+58;
    fill(997-w,30,w,52,INK,225);print_at(1020-w,46,3,GOLD,"%s",v->name);
}
static void tour_ui(Game *g){
    Career *p=&g->p;
    if(g->page==TOUR){
        card(30,41,964,680);print_at(68,85,4,GOLD,"THE CIRCUIT");
        print_at(685,96,2,MINT,"%d / 8 MEDALLIONS",p->medals);
        for(int i=0;i<=9;i++){
            int y=156+49*i;
            select_bar(63,y,356,i?venues[i-1].name:"CROSSROADS",g->row==i);
            print_at(429,y+11,2,i<=p->medals?GOLD:MINT,"%s",!i?"":i<=p->medals?"WIN":i>p->medals+1?"-":">");
        }
        if(!g->row){
            blit(rr,radar,615,180,199,199);
            marker(rr,635+(g->a->x-112)*150/1210,200+(g->a->y-448)*146/480,g->a->dir);
            para(517,423,2,34,PAPER,"Bodega: red awning. Studio: lower east gate. Records: north under the train. Apartment: lower west steps.");
        }else{
            Venue *v=venues+g->row-1;
            print_at(523,172,3,MINT,"%s",v->area);
            fan(cast,g->row==9?11:g->row-1,709,393,188,0);
            print_at(523,418,3,PAPER,"%s / LV %d",v->boss,v->level);
            print_at(523,480,2,GOLD,"%s / %s",v->genre,rigs[v->rig].type);
            print_at(523,524,2,PAPER,"%s MEDALLION",v->medal);
            print_at(523,565,2,MINT,"%s",g->row==9?"FINAL BROADCAST":tracks[v->track].name);
        }
        print_at(68,653,2,LILAC,"A  TRAVEL     B  CLOSE     WIN THE RESIDENT SET BEFORE THE HEADLINER");
    }else if(g->page==MEET){
        Venue *v=venues+p->station;
        if(g->from==5)dialogue("GHOST SIGNAL","Took you long enough to find me. One take. No cuts. Win it and I will give you the missing track.");
        else if(p->station==8)dialogue(finalists[p->elite%4].name,p->elite==3?v->story:"Live from the block. Four sets stand between you and the master tape. Win this one and step back up for the next.");
        else if(g->from==3)dialogue(p->rival,"Glasshouse offered me a deal. But they wanted your name off the tape. Show me what we are fighting for.");
        else if(g->from==1)dialogue(v->local,"I run the opening set here. Move this crowd and the stage is yours. Bring a track that counters my machine.");
        else dialogue(v->boss,v->story);
    }else if(g->page==FINALE){
        fill(0,0,1024,768,INK,68);
        card(96,102,830,198);print_at(156,146,6,GOLD,"CIRCUIT CHAMPION");
        print_at(159,230,4,MINT,"%s",p->name);
        dialogue(lines[8+g->row][0],lines[8+g->row][1]);
    }
}
