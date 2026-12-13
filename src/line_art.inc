// SPDX-License-Identifier: GPL-3.0-only
static const Color lights[9]={0xffbe46,0x70dcff,0xff9bac,0xc59cff,0x40ebe6,0xff924d,0xff685c,0xe6bafa,0x9af995};
static const Color blue_cut=0x65cfff,pink_mix=0xff73ac;
static Color node_ink(const Career *p,int n,char c){
    if(c=='.')return 0x594e72;
    if(lit(p,n,c))return 0x5dba92;
    return c=='M'?pink_mix:c=='P'?LILAC:c=='A'||c=='B'?blue_cut:GOLD;
}
static void line_plan(Game *g,int n,int x,int y,int scale){
    box(x-8,y-8,15*scale+16,7*scale+16,0x100f21);
    for(int i=0;i<15;i++)for(int j=0;j<7;j++){
        char c=line_cell(n,i,j);
        if(c=='#')continue;
        Color ink=node_ink(&g->p,n,c);
        int px=x+i*scale,py=y+j*scale;
        box(px+1,py+1,scale-2,scale-2,ink);
        if(c!='.'&&scale>20)print_at(px+(scale-10)/2,py+(scale-14)/2,2,INK,"%c",c);
    }
    if(g->d->room==PASSAGE&&g->p.station==n){
        Actor *a=&g->d->inside;
        int px=x+a->x/CELL_W*scale,py=y+a->y/CELL_H*scale;
        for(int i=0;i<2;i++){
            box(px-1,py-1+i*(scale-1),scale+2,3,PAPER);
            box(px-1+i*(scale-1),py-1,3,scale+2,PAPER);
        }
    }
}
static void line_map(Game *g){
    Career *p=&g->p;int n=g->row;
    const Passage *v=passages+n;
    card(26,38,971,692);
    print_at(67,78,4,GOLD,"LOST LINES");
    print_at(490,88,2,MINT,p->contests[32]==BEATEN?"LIVE ALBUM / COMPLETE":
        p->champion?"ENCORES %d / 8":"RESTORE THE PARTY MASTER",encore_count(p));
    for(int i=0;i<8;i++){
        int y=159+i*56;
        select_bar(63,y,318,passages[i].name,n==i);
        print_at(393,y+12,2,MINT,"%s",p->medals<=i?"-":lit(p,i,'F')?"ON AIR":"OPEN");
    }
    line_plan(g,n,504,161,29);
    print_at(503,389,2,LILAC,"FROM %s TO %s",venues[n].area,venues[n+1].area);
    if(p->medals>n){
        const char *names[]={v->scout,v->sample[0],v->sample[1],"MIX REEL",v->closer?v->closer:p->rival,v->guest};
        for(int i=0;i<6;i++){
            char c="SABMFP"[i];int y=426+i*29;
            print_at(504,y,2,node_ink(p,n,c),"%c  %s",c,names[i]);
            print_at(788,y,2,lit(p,n,c)?MINT:PAPER,"%s",lit(p,n,c)?"DONE":i==5?"B-SIDE":i==4?"CLOSER":i==0?"OPENER":i==3?"MIX":"SAMPLE");
        }
    }else print_at(503,464,2,LILAC,"WIN AT %s TO ENTER",venues[n].name);
    box(64,611,887,2,0x52435f);
    if(p->champion&&encore_count(p)==8)print_at(68,631,2,GOLD,p->contests[32]==BEATEN?"LOST LINES / LIVE ALBUM COMPLETE":"ALL EIGHT LIVE CUTS / VISIT YOUR RIVAL AT THE STOOP");
    else print_at(68,631,2,GOLD,p->champion?"%s ENCORE / %s":"GREEN MARKS ARE COMPLETE. WHITE SHOWS YOUR POSITION.",
        venues[n].boss,p->contests[24+n]==BEATEN?"RECORDED":encore_count(p)<8?"RETURN TO CLUB":"VISIT THE STOOP");
    print_at(68,674,2,MINT,"LEFT / RIGHT  CITIES     A  TRAVEL TO LINE START     B  CLOSE");
}
static void line_scene(Game *g){
    Career *p=&g->p;int n=p->station;
    Actor *a=&g->d->inside;
    int ox=512-a->x,oy=433-a->y;
    Color light=lights[n];
    // Moving canal reflections, train tracks, bleachers and gardens occupy
    // different districts. The walkable stone edge follows the actual grid.
    box(0,0,1024,768,((Color[]){0x263550,0x20192e,0x35233a,0x22153b,0x123c56,0x442234,0x34202a,0x191737})[n]);
    for(int i=-1;i<=15;i++)for(int j=-2;j<=8;j++){
        int x=ox+CELL_W*i,y=oy+CELL_H*j;
        if(x< -290||x>1070||y< -245||y>935)continue;
        int seed=(i+4)*19+(j+5)*37+n;
        char node=line_cell(n,i,j);
        if(node=='#'){
            if(n==0||n==4){
                for(int z=0;z<12;z++){
                    int u=x+((g->tick/3+seed*53+z*73)%194);
                    fill(u,y+z*16,23+(z%3)*8,3,z%3?light:0x6591d4,67);
                    fill(u+9,y+z*16+5,23,2,0x8fa5b1,45);
                }
            }else if(n==1||n==6){
                for(int z=0;z<6;z++)box(x+z*40,y+44,16,103,0x543740);
                for(int z=0;z<2;z++){
                    box(x,y+63+z*64,CELL_W,12,0x0f0d18);
                    box(x,y+65+z*64,CELL_W,4,0x83778a);
                }
                if(j==1||j==5){
                    SDL_RenderSetClipRect(rr,&(SDL_Rect){x,y,CELL_W,CELL_H});
                    int train=ox+(g->tick*(j==5?3:-3))%880;
                    int a0=train+(x-train)/880*880;
                    for(int t=-1;t<=1;t++)SDL_RenderCopy(rr,fleet,motors+TRAIN,&(SDL_Rect){a0+880*t,y+12,690,141});
                    SDL_RenderSetClipRect(rr,NULL);
                }
            }else if(n==5){
                for(int z=0;z<3;z++){
                    box(x,y+62*z,CELL_W,47,0x773a38);box(x,y+62*z,CELL_W,6,0xd18757);
                    if(z>0)standing(party,dancers[(seed+z)%12],x+z*78,y+62*z+35,80,z==2);
                }
            }else{
                box(x,y,CELL_W,CELL_H,0x192c32);
                for(int k=0;k<5;k++)box(x+23+k*39,y+34+seed*k%116,6,4,0x6c8a54);
                for(int z=0;z<3;z++)prop((seed+z)%4,x+40+z*80,y+117+z%2*52,135+seed%35);
                if(seed%3==1){prop(4,x+115,y+148,141);lamp(rr,x+115,y+43,53,126);}
                fill(x,y,CELL_W,CELL_H,INK,n==2?50:115);
            }
            continue;
        }
        pavement(x,y,CELL_W,CELL_H,n%4);
        fill(x,y,CELL_W,CELL_H,INK,45);
        if(line_cell(n,i,j-1)=='#'){
            edge_stones(x,y,CELL_W);
            box(x,y+4,CELL_W,3,light);
            if(i%3==0){
                prop(4,x+26,y+20,149);lamp(rr,x+26,y-92,50,150);
            }else if((n==4||n==0)&&node=='.'){
                for(int k=0;k<4;k++)box(x+60*k,y-6,8,17,0x6c5563);
                box(x,y-4,CELL_W,4,0xc19d65);
            }
        }
        if(line_cell(n,i,j+1)=='#')edge_stones(x,y+175,CELL_W);
        for(int z=0;z<2;z++)if(line_cell(n,i+2*z-1,j)=='#'&&!(j==3&&(i==0||i==14))){
            box(x+z*232,y,8,CELL_H,0x272034);box(x+z*232+2,y,3,CELL_H,light);
        }
        if(j==3)for(int z=0;z<5;z++)box(x+6+48*z,y+139,24,4,light);
        if(j==3&&(i==0||i==14)){
            char label[32];snprintf(label,sizeof label,i?"%s >":"< %s",venues[n+(i==14)].area);
            plaque(x+120,y+67,label,i&&!lit(p,n,'F')?HOT:GOLD);
        }
    }
    for(int j=0;j<7;j++)for(int i=0;i<15;i++){
        char c=line_cell(n,i,j);if(c=='#'||c=='.')continue;
        int x=ox+CELL_W*i+120,y=oy+CELL_H*j+55;
        if(x< -125||x>1149||y< -10||y>937)continue;
        Color color=node_ink(p,n,c);
        blit(rr,shade,x-48,y-7,96,14);
        if(c=='M'||c=='A'||c=='B'){
            prop(c=='M'?13:11,x,y,98);
            plaque(x,y-99,c=='M'?"MIX":c=='A'?"CUT A":"CUT B",color);
        }else{
            int shift=c=='S'&&g->page==MEET&&g->approach&&g->clock<24?2*(24-g->clock):0;
            standing(cast,artists[line_face(p,n,c)],x+shift,y,110+abs(g->tick%40-20)/7,0);
            plaque(x,y-115,c=='P'?"B-SIDE":c=='S'?"OPENER":"CLOSER",color);
        }
    }
    if(p->riding)ride(rr,512,433,127,a->dir,g->spin);
    else indoor_actor(rr,a,512,433,110);
    fill(17,105,379,40,INK,232);print_at(34,118,2,light,"L%02d  %s",n+1,passages[n].name);
    line_plan(g,n,751,30,16);
    fill(743,148,256,57,INK,223);
    print_at(757,157,2,blue_cut,"BLUE  SAMPLES %d/2",!!(p->cuts[n]&1)+!!(p->cuts[n]&2));
    print_at(757,181,2,pink_mix,"PINK  MIX %s",lit(p,n,'M')?"DONE":"DESK");
}
static void splice_view(Game *g){
    int n=g->p.station;const Passage *p=passages+n;
    int count=(int)strlen(p->pattern);bool reverse=n==3||n==6;
    card(48,70,928,620);
    print_at(93,113,4,GOLD,"MIX DESK");
    print_at(550,122,3,MINT,"%02d / %s",n+1,p->name);
    for(int j=0;j<2;j++){
        int x=96+425*j;Color pen=j?pink_mix:blue_cut;
        print_at(x,200,2,pen,"CUT %c / %s",'A'+j,p->sample[j]);
        box(x,235,390,92,INK);
        for(int z=0;z<93;z++){
            int h=2+((z*31+n*17+j*5)%23)*((z+5*j)%16)/10;
            box(x+10+z*4,280-h,3,2*h,pen);
        }
        box(x+10+g->tick*3%370,239,2,84,PAPER);
    }
    print_at(95,372,3,PAPER,reverse?"PLAY BACKWARDS   <":"PLAY LEFT TO RIGHT   >");
    for(int j=0;j<count;j++){
        int x=512-count*51+102*j;
        bool done=reverse?j>=count-g->pad_step:j<g->pad_step;
        bool next=g->pad_delay?j==count-1-(g->pad_delay-1)/16:j==(reverse?count-1-g->pad_step:g->pad_step);
        Color c=next?GOLD:done?MINT:LILAC;
        box(x,429,89,84,c);box(x+4,433,81,76,done?0x18534c:INK);
        print_at(x+29,450,6,c,"%c",p->pattern[j]);
        if(next)box(x+20,518,50,6,GOLD);
    }
    print_at(98,556,2,g->pad_flash?HOT:MINT,g->pad_flash?"TRY AGAIN FROM THE FIRST LIT PAD":g->pad_delay?"LISTEN...":"L LEFT    U UP    R RIGHT    D DOWN");
    print_at(98,626,2,LILAC,"D-PAD  PLAY NOTES     A  LISTEN TO ORIGINAL     B  LEAVE");
}
