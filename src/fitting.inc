// SPDX-License-Identifier: GPL-3.0-only
static const char *labels[]={"HAIR","CAP","HEADPHONES","SKIN","JACKET","PANTS","SNEAKERS","BEARD","CHAIN","TEE","HOODIE","BACKPACK","RIVAL"};
static const char *part(const Career *p,int j){
    static const char *looks[]={"PUFFS","TWISTS","CURLS","BOB","CUSTOM"};
    static const char *tones[]={"ORIGINAL","DEEP","WARM","LIGHT"};
    static const char *beards[]={"ORIGINAL","STUBBLE","GOATEE","FULL"};
    static const char *chains[]={"ORIGINAL","SILVER","GOLD","ICE"};
    static const char *colors[]={"ORIGINAL","BLUE","RED","GOLD"};
    int v=p->outfit[j];
    if(j==HAIR)return v==4&&!owner_available()?"LOCAL / AWAY":looks[v];
    if(j==TONE)return tones[v];
    if(j==BEARD)return beards[v];
    if(j==CHAIN)return chains[v];
    if(j==PACK_COLOR&&!p->bag[7])return "LOCKED";
    if(!v&&(j==CAP||j==CANS||j==HOOD))return "OFF";
    return colors[v];
}
static Color sample_color(const Career *p,int j){
    int v=p->outfit[j];
    if(j==TONE)return v?complexion[v]:normal_skin[model_id(p)];
    if(j==CHAIN)return ((Color[]){0,0xcad5ee,GOLD,0x89ffff})[v];
    return j==BEARD||j==HAIR||!v?0:fabric[v];
}
static void fitting_view(Game *g){
    bool start=g->page==LOOK,rival=g->row==PARTS;
    Career *p=&g->p;
    card(36,30,952,708);
    print_at(78,68,5,GOLD,start?"YOUR LOOK":"WARDROBE");
    print_at(681,81,2,MINT,start?"THE SOUND FACTORY":"PRODUCER  /  STYLE");
    box(78,123,866,3,0x665174);
    box(75,149,370,444,INK);
    for(int i=0;i<33;i++)box(78,152+11*i,364,11,0x1a172e + (i/2)*0x020104);
    for(int j=0;j<18;j++){
        int h=21+(j*41+g->tick/8)%84;
        fill(83+20*j,424-h,15,h,0x895482,77);
    }
    for(int i=0;i<5;i++)box(78,424+i*(10+i*4),364,2,0x583963);
    print_at(99,173,2,MINT,rival?"RIVAL":((const char *[]){"FRONT","SIDE","BACK","STAGE","RIDE"})[g->view_pose]);
    if(rival)fan(cast,p->opponent,259,496,260,0);
    else if(g->view_pose==3){
        machine(236,360,162,p->machine<0?0:p->machine,g->tick/8);
        stage_player(90,208,286,(g->tick/20)%2);
    }else if(g->view_pose==4){
        ride(rr,260,493,264,RIGHT,(g->tick/90)%2);
    }else{
        int dirs[]={DOWN,RIGHT,UP};
        for(int j=1;j<=3;j++){
            Actor a={.dir=dirs[(g->view_pose+j)%3],.walk=j==3?(g->tick/19%4)*20:0};
            indoor_actor(rr,&a,j==1?131:j==2?389:260,j==3?504:461,j==3?292:144);
        }
    }
    box(97,526,325,2,0x755882);
    print_at(104,550,2,PAPER,"%s",rival?"CHOOSE A RIVAL":p->name[0]?p->name:"PRODUCER");
    if(!rival)print_at(348,550,2,MINT,"%d / 5",g->view_pose+1);
    for(int j=0;j<PARTS+start;j++){
        int y=150+(start?35:38)*j;bool on=g->row==j;
        if(on)box(465,y-6,482,31,GOLD);
        Color col=on?INK:PAPER;
        print_at(480,y+2,2,col,"%s",labels[j]);
        if(j==PARTS)print_at(739,y+2,2,on?INK:MINT,"LOOK %02d",p->opponent+1);
        else{
            Color dye=sample_color(p,j);
            if(dye){
                box(695,y,21,19,INK);box(698,y+3,15,13,dye);
            }
            print_at(739,y+2,2,on?INK:MINT,"%s",part(p,j));
        }
        if(on&&fitting_options(p,j)>1){print_at(664,y+2,2,INK,"<");print_at(910,y+2,2,INK,">");}
    }
    box(77,616,866,3,0x665174);
    int count=fitting_options(p,g->row);
    const char *hint=count==1?"BUY A BACKPACK AT THREAD HOUSE OR THE BODEGA":
        count==2?"BUY THREADS FOR RED AND GOLD":rival?"YOUR RIVAL HAS THEIR OWN STYLE":
        (g->row==HAIR&&owner_available())?"X  USE YOUR LOCAL LOOK":"LEFT / RIGHT  CHANGE";
    print_at(83,639,2,MINT,"%s",g->notice?g->toast:hint);
    print_at(83,685,2,LILAC,"UP / DOWN  SELECT       Y  VIEW       A  %s       B  CANCEL",start?"NEXT":"EQUIP");
}
