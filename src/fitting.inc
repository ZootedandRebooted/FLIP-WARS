// SPDX-License-Identifier: GPL-3.0-only
static const char *labels[]={"HAIR / LOOK","CAP","HEADPHONES","SKIN","JACKET","PANTS","SNEAKERS","BEARD","CHAIN","TEE","HOODIE","BAG COLOR","RIVAL"};
static const char *part(const Career *p,int j){
    static const char *looks[]={"PUFFS","TWISTS","CURLS","BOB","LONG LOCS"};
    static const char *base[5][5]={
        {"CHESTNUT","PLUM","BLACK CARGO","PLUM","WHITE"},
        {"AMBER","SCARLET","INDIGO","SCARLET","WHITE"},
        {"PEACH","OLIVE","ESPRESSO","OLIVE","CREAM"},
        {"HONEY","COBALT","CHARCOAL","COBALT","WHITE"},
        {"BRONZE","ONYX","LIGHT DENIM","ROYAL","BLACK"}
    };
    int v=p->outfit[j],n=model_id(p);
    if(j==HAIR)return v==4&&!owner_available()?"TWISTS / ALT":looks[v];
    if(j==BEARD)return ((const char *[]){"CLEAN SHAVE","STUBBLE","GOATEE","FULL"})[v];
    if(j==CHAIN)return ((const char *[]){n==4?"PENDANT":"OFF","SILVER","GOLD","ICE"})[v];
    if(j==PACK_COLOR&&!p->bag[7])return "LOCKED";
    if(!v){
        if(j>=TONE&&j<=SHOES)return base[n][j-TONE];
        if(j==TEE)return base[n][4];
        if(j==PACK_COLOR&&n!=4)return "BLACK";
        return "OFF";
    }
    if(j==TONE)return ((const char *[]){"","DEEP","WARM","LIGHT"})[v];
    if(j==CANS)return ((const char *[]){"","STUDIO MONITOR","NAVY CLOSED-BACK","BONE WIRELESS"})[v];
    if(j==CAP)return ((const char *[]){"","NAVY TWILL","CLARET TWILL","OLIVE TWILL"})[v];
    if(j==JACKET)return ((const char *[]){"","NAVY","OXBLOOD","OLIVE"})[v];
    if(j==PANTS)return ((const char *[]){"","RAW INDIGO","CHARCOAL","KHAKI"})[v];
    if(j==SHOES)return ((const char *[]){"","SLATE","BURGUNDY","CREAM"})[v];
    return ((const char *[]){"","SLATE","WINE","OAT"})[v];
}
static Color sample_color(const Career *p,int j){
    int v=p->outfit[j],n=model_id(p);
    if(j==TONE)return v?complexion[v]:normal_skin[n];
    if(j==BEARD||j==HAIR)return j==BEARD&&!v?0:((Color[]){0x613e36,0x543340,0xe77633,0x363447,0x473736})[n];
    if(j==CHAIN)return ((Color[]){n==4?GOLD:0,0xcad5ee,GOLD,0x89ffff})[v];
    if(v)return garment(j,v);
    if(j==JACKET)return uniform[n];
    if(j==PANTS)return denim[n];
    if(j==SHOES)return soles[n];
    if(j==TEE)return n==4?0x343040:n==2?0xfce5c7:PAPER;
    if(j==PACK_COLOR&&p->bag[7]&&n!=4)return 0x302736;
    return 0;
}
static void swatch(int x,int y,Color c){
    box(x,y,24,22,INK);box(x+2,y+2,20,18,darken(c));
    box(x+2,y+2,18,14,c);box(x+3,y+2,16,3,glint(c));
    box(x+3,y+5,2,9,glint(c));
}
static void fitting_view(Game *g){
    bool start=g->page==LOOK,rival=g->row==PARTS;
    Career *p=&g->p;
    card(32,24,960,720);
    box(45,37,934,694,0x191729);
    print_at(73,61,5,GOLD,start?"YOUR LOOK":"WARDROBE");
    print_at(728,75,2,MINT,"THE SOUND FACTORY");
    for(int i=0;i<9;i++){
        int h=7+abs((g->tick/5+5*i)%23-11)*2;
        box(634+8*i,91-h,5,h,i%3==2?GOLD:MINT);
    }
    box(73,114,876,3,0x564660);
    // A sunset skyline, tiled stage, contact shadows and view indicators.
    box(68,135,376,468,INK);
    for(int i=0;i<32;i++)box(72,139+i*9,368,9,0x201d42+i*0x040101);
    for(int j=0;j<16;j++){
        int h=30+(j*47)%115,x=72+23*j;
        box(x,421-h,23,h,0x39264d);
        if(j%3)box(x+7,415-h,7,6,0x39264d);
        for(int i=0;i<3;i++)for(int t=0;t<h/10-1;t++)
            if((j*31+i*17+t*29)%6<2)box(x+3+i*6,427-h+t*10,3,5,t%3?0x94576c:0xe69570);
    }
    box(72,420,368,112,0x312440);
    for(int i=0;i<6;i++)box(72,420+i*(7+i*3),368,2,i?0x473658:0xd28284);
    for(int i=0;i<5;i++){
        for(int z=-1;z<=1;z+=2){
            int x=256+z*(38+57*i);
            for(int j=0;j<28;j++){
                int u=x+z*j*(i+1)/2;
                if(u>=72&&u<438)box(u,422+4*j,2,4,0x473658);
            }
        }
    }
    print_at(89,156,2,PAPER,rival?"RIVAL":((const char *[]){"FRONT","SIDE","BACK","STAGE","RIDE"})[g->view_pose]);
    if(rival)fan(cast,p->opponent,256,500,295,0);
    else if(g->view_pose==3){
        box(92,409,328,91,0x241c34);box(92,409,328,5,0x876787);
        machine(232,328,162,p->machine<0?0:p->machine,g->tick/8);
        stage_player(85,202,288,(g->tick/20)%2);
        box(85,486,342,29,INK);box(85,489,342,4,MINT);
    }else if(g->view_pose==4){
        ride(rr,256,501,285,RIGHT,(g->tick/90)%2);
    }else{
        int dirs[]={DOWN,RIGHT,UP};
        for(int j=1;j<=3;j++){
            Actor a={.dir=dirs[(g->view_pose+j)%3],.walk=j==3?(g->tick/22%4)*20:0};
            indoor_actor(rr,&a,j==1?126:j==2?386:256,j==3?513:463,j==3?316:142);
        }
    }
    box(72,532,368,3,0x876486);box(72,535,368,64,0x252039);
    print_at(90,560,2,PAPER,"%s",rival?"CHOOSE A RIVAL":p->name[0]?p->name:"PRODUCER");
    if(!rival)for(int i=0;i<5;i++)box(316+i*21,563,16,8,i==g->view_pose?MINT:0x544568);
    for(int j=0;j<PARTS+start;j++){
        int y=138+(start?36:39)*j;bool on=g->row==j,locked=j==PACK_COLOR&&!p->bag[7];
        if(on){
            box(464,y,487,33,GOLD);box(464,y,6,33,PAPER);box(470,y+30,481,3,0xd07a31);
        }else if(j%2)box(464,y,487,33,0x231f36);
        Color fg=on?INK:locked?0x9486a5:PAPER;
        print_at(483,y+9,2,fg,"%s",labels[j]);
        if(j==PARTS)print_at(732,y+9,2,on?INK:MINT,"LOOK %02d",p->opponent+1);
        else{
            Color dye=sample_color(p,j);
            if(dye&&!locked)swatch(693,y+5,dye);
            if(locked){box(700,y+13,14,11,fg);box(702,y+7,10,8,fg);box(705,y+10,4,3,on?GOLD:0x231f36);}
            print_at(732,y+9,2,on?INK:locked?fg:MINT,"%s",part(p,j));
        }
        if(on&&fitting_options(p,j)>1){print_at(656,y+9,2,INK,"<");print_at(923,y+9,2,INK,">");}
    }
    box(72,619,876,3,0x564660);
    int count=fitting_options(p,g->row);
    const char *hint=count==1?"BUY A BACKPACK AT THREAD HOUSE OR THE BODEGA":
        count==2?"BUY THREADS AT THE BODEGA FOR MORE OPTIONS":rival?"PICK YOUR RIVAL":
        g->row==HAIR?"LEFT / RIGHT  SWITCH CHARACTER":
        "LEFT / RIGHT  CHANGE";
    print_at(77,642,2,MINT,"%s",g->notice?g->toast:hint);
    print_at(77,688,2,LILAC,"UP / DOWN  SELECT       Y  VIEW       A  %s       B  CANCEL",start?"NEXT":"EQUIP");
}
