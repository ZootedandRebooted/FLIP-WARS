// SPDX-License-Identifier: GPL-3.0-only
static const Color lights[9]={0xffbe46,0x70dcff,0xff9bac,0xc59cff,0x40ebe6,0xff924d,0xff685c,0xe6bafa,0x9af995};
static const Color blue_cut=0x65cfff,pink_mix=0xff73ac;
static Color node_ink(const Career *p,int n,char c){
    if(c=='.')return 0x594e72;
    if(lit(p,n,c))return 0x5dba92;
    return c=='M'?pink_mix:c=='P'?LILAC:c=='A'||c=='B'?blue_cut:GOLD;
}
static void line_plan(Game *g,int n,int x,int y,int scale){
    bool mini=scale<20;
    int pad=mini?5:8;
    fill(x-pad,y-pad,LINE_W*scale+2*pad,LINE_H*scale+2*pad,0x100f21,mini?222:255);
    for(int i=0;i<15;i++)for(int j=0;j<7;j++){
        char c=line_cell(n,i,j);
        if(c=='#')continue;
        Color ink=node_ink(&g->p,n,c);
        int px=x+i*scale,py=y+j*scale;
        if(mini){
            box(px,py,scale,scale,0x827991);
            if(c!='.')box(px+1,py+1,scale-2,scale-2,ink);
        }else box(px+1,py+1,scale-2,scale-2,ink);
        if(c!='.'&&scale>20)print_at(px+(scale-10)/2,py+(scale-14)/2,2,INK,"%c",c);
    }
    if(g->d->room==PASSAGE&&g->p.station==n){
        Actor *a=&g->d->inside;
        if(mini){
            compass(rr,x+a->x*scale/CELL_W,y+a->y*scale/CELL_H,a->dir);
            return;
        }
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
#include "corridors.inc"
static void line_scene(Game *g){
    Career *p=&g->p;int n=p->station;
    Actor *a=&g->d->inside;
    int ox=512-a->x,oy=433-a->y;
    Color light=lights[n];
    line_backdrop(g,n,ox,oy);
    for(int i=0;i<LINE_W;i++)for(int j=0;j<LINE_H;j++){
        int x=ox+CELL_W*i,y=oy+CELL_H*j;
        if(x< -245||x>1024||y< -205||y>915||line_cell(n,i,j)=='#')continue;
        if(n==7||n==3)pavement(x,y,CELL_W,CELL_H,3);
        else surface_run((int[]){PAVERS,PAVERS,BOARDWALK,0,BOARDWALK,BLACKTOP,METAL,0}[n],x,y,CELL_W,CELL_H);
        fill(x,y,CELL_W,CELL_H,INK,36);
        if(line_cell(n,i,j-1)=='#')pier_edge(x,y,n,i,light);
        if(line_cell(n,i,j+1)=='#')edge_stones(x,y+175,CELL_W);
        for(int z=0;z<2;z++)if(line_cell(n,i+2*z-1,j)=='#'&&!(j==3&&(i==0||i==14))){
            box(x+z*232,y,8,CELL_H,0x272034);box(x+z*232+2,y,3,CELL_H,light);
        }
        if(j==3){
            for(int z=0;z<5;z++)box(x+6+48*z,y+139,24,4,light);
            if(line_cell(n,i,j+1)!='#'||line_cell(n,i,j-1)!='#')
                for(int z=0;z<7;z++)box(x+198+(z<4?z:6-z)*4,y+123+z*5,7,5,PAPER);
        }
        if(j==3&&(i==0||i==14)){
            char label[32];snprintf(label,sizeof label,i?"%s >":"< %s",venues[n+(i==14)].area);
            waypost(x+120,y+113,label,i&&!lit(p,n,'F'));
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
            building_label(x,y-105,c=='M'?"MIX":c=='A'?"CUT A":"CUT B",0x25334a,color);
            box(x-3,y-76,6,12,0x53626d);
        }else{
            int shift=c=='S'&&g->page==MEET&&g->approach&&g->clock<24?2*(24-g->clock):0;
            standing(cast,artists[line_face(p,n,c)],x+shift,y,110+abs(g->tick%40-20)/7,0);
            building_label(x+82,y-91,c=='P'?"B-SIDE":c=='S'?"OPENER":"CLOSER",0x25334a,color);
        }
    }
    if(p->riding)ride(rr,512,433,127,a->dir,g->spin);
    else indoor_actor(rr,a,512,433,110);
    if(g->page==EXPLORE&&!g->menu.active){
        line_plan(g,n,883,21,8);
        int w=12*(int)strlen(passages[n].name)+118;
        fill(16,76,w,32,INK,220);
        print_at(29,85,2,light,"%s",passages[n].name);
        print_at(w-59,85,2,blue_cut,"%d/2",!!(p->cuts[n]&1)+!!(p->cuts[n]&2));
        print_at(w-7,85,2,lit(p,n,'M')?MINT:pink_mix,"M");
    }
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
