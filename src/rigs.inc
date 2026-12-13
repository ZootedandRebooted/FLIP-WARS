// SPDX-License-Identifier: GPL-3.0-only
// Hand-plotted 8-bit hardware. Each cell has its own palette and LED positions.
// Reuse the MPC pad map when facing the opponent. The 194 x 236 mm deck
// recedes toward their hands, with the sockets facing the camera.
static void deck_cell(int cx,int cy,int width,int ht,int u,int v,int cols,int rows,Color c){
    for(int j=48-v-rows;j<48-v;j++){
        int span=width-width*(47-j)/300;
        int left=cx+(width-span)/2;
        int x=(48-u-cols)*span/48;
        box(left+x,cy+j*ht/48,(48-u)*span/48-x,(j+1)*ht/48-j*ht/48,c);
    }
}
// The small red lettering spans the speaker and meters. The larger dark
// wordmark is on the silver front lip, below the entire rubber wrist rest.
static void mpc_labels(int x,int y,int w,int h){
    static const unsigned char label[10][5]={
        {17,27,21,17,17},{7,5,7,4,4},{7,4,4,4,7},{0},
        {7,4,7,1,7},{7,5,7,5,5},{17,27,21,17,17},
        {7,5,7,4,4},{4,4,4,4,7},{7,4,7,4,7}
    };
    int right=x+45*w/48;
    for(int i=9;i>=0;i--){
        int cols=i==0||i==6?5:i==3?1:3;
        for(int row=0;row<5;row++)for(int bit=0;bit<cols;bit++)
            if(label[i][row]&(1<<bit))box(right-bit,y+h*4/48-5+row,1,1,0xee3740);
        right-=cols+1;
    }
    int lip=(44*h/48+47*h/48-7)/2;
    print_at(x+46*w/48-59,y+lip,1,0x43404d,"MPC SAMPLE");
}
static void machine_face(int cx,int cy,int width,int index,int beat,bool away){
    enum {Bk=0x100f1b,Lt=0xe0e0d5,Gy=0x86828b,Dk=0x464553,Or=0xff6135,Bl=0x4ac0ff};
    int id=index%3,ratio=width,ht=width*47/48;
    if(away)ht=width*56/100;
    else if(width==64)ht=35;
    if(width==192){cx+=26;cy-=8;ratio=140;ht=132;}
    if(id){int slim=ratio*(id==1?65:75)/100;cx+=(ratio-slim)/2;ratio=slim;}
#define PIX(a,b,w,h,c) do{ if(away) deck_cell(cx,cy,ratio,ht,a,b,w,h,c); else box(cx+(a)*ratio/48,cy+(b)*ht/48,((a)+(w))*ratio/48-(a)*ratio/48,((b)+(h))*ht/48-(b)*ht/48,c); }while(0)
    PIX(0,1,48,46,Bk);PIX(1,0,46,48,Bk);
    if(!id){
        PIX(1,1,46,46,0x9398a0);PIX(1,2,46,43,0xd3d6da);PIX(2,1,44,12,Bk);
        PIX(4,2,6,1,0xd52225);
        if(away||ratio<132)PIX(32,2,13,1,0xc22225);
        PIX(5,5,5,5,Dk);PIX(6,5,3,4,Gy);PIX(7,4,1,3,PAPER);PIX(11,11,2,1,MINT);
        PIX(17,4,13,8,Dk);PIX(18,5,11,6,0x202127);PIX(18,5,4,1,PAPER);
        for(int j=0;j<11;j++){int v=(j*7+beat)%2;PIX(18+j,7-v,1,1+v,0xfee369);PIX(18+j,9,1,1+v,0xffed99);}
        for(int j=0;j<2;j++){
            PIX(32+j*2,4,1,2,HOT);PIX(32+j*2,7,1,1,0xffee78);PIX(32+j*2,9,1,3,0x7fe35f);
        }
        PIX(37,4,7,8,0x282629);
        for(int j=0;j<4;j++){PIX(37,4+j*2,7,1,0x1a181b);}
        for(int j=0;j<3;j++){
            PIX(14+j*9,15,5,3,Gy);PIX(15+j*9,14,3,3,0xa7a2a3);PIX(16+j*9,14,1,2,PAPER);
        }
        for(int j=0;j<4;j++){
            PIX(3+j%2*4,14+j/2*2,3,1,j<2?Dk:0xbf2c39);
            PIX(37+j%2*4,14+j/2*2,3,1,0x188ec9);
            PIX(3+j%2*4,19+j/2*2,3,1,Dk);
            PIX(37+j%2*4,19+j/2*2,3,1,Dk);
        }
        PIX(12,18,24,21,Bk);
        for(int j=0;j<16;j++){
            int xx=12+j%4*6,yy=19+j/4*5;
            Color glow_color=(Color[]){0xd497ff,0x709aff,0x4dbcf5,0xfd83ca}[j%4];
            PIX(xx,yy,5,4,j==beat%16?glow_color:0x747887);
            PIX(xx,yy+4,5,1,j==beat%16?PAPER:glow_color);
        }
        PIX(6,24,1,10,Bk);PIX(5,27,3,4,Gy);PIX(5,27,3,2,PAPER);
        PIX(39,23,5,5,Gy);PIX(38,24,7,3,Gy);PIX(39,23,5,3,0xaba6a2);
        for(int j=0;j<6;j++){
            PIX(37+j%2*4,29+j/2*3,3,2,Dk);PIX(37+j%2*4,30+j/2*3,3,1,j==5?MINT:j==2?HOT:Gy);
        }
        PIX(3,36,3,2,Dk);PIX(7,36,3,2,Dk);
        PIX(2,39,44,5,0x626772);PIX(3,39,42,1,Gy);
        if(!away){
            PIX(1,44,46,3,0xdeddd6);
            if(ratio>=132)mpc_labels(cx,cy,ratio,ht);
            else PIX(27,45,19,1,Dk);
        }else PIX(2,44,44,3,0x626772);
    }else if(id==1){
        PIX(1,1,46,45,Gy);PIX(3,1,42,44,0x9998a1);
        PIX(5,2,10,1,PAPER);PIX(28,2,14,1,PAPER);
        PIX(6,4,36,4,Dk);
        for(int j=0;j<4;j++){PIX(6+j*10,4,6,4,Bk);PIX(7+j*10,4,4,3,0x242531);PIX(9+j*10,4,1,1,PAPER);}
        PIX(5,10,38,9,0x36333c);PIX(17,9,14,11,Bk);PIX(15,11,18,7,Bk);
        PIX(17,11,14,7,0x303342);PIX(17,16,14,1,Lt);
        for(int j=0;j<14;j++){
            int v=(j+beat)%4==0?1:0;PIX(17+j,14-v,1,1+2*v,PAPER);
        }
        for(int j=0;j<3;j++){
            PIX(6,10+j*3,8,2,Bk);PIX(34,10+j*3,7,2,Bk);
        }
        for(int j=0;j<24;j++){PIX(5+j%8*5,21+j/8*3,4,2,j==9||j==10?HOT:j==19?GOLD:Bk);}
        for(int j=0;j<20;j++){
            int xx=5+j%5*8,yy=30+j/5*4;
            PIX(xx,yy,7,3,j%5<4&&j/5*4+j%5==beat%16?GOLD:Bk);
            PIX(xx+3,yy,2,1,j==2?PAPER:Or);
        }
    }else{
        PIX(1,1,46,46,0xbab5b2);PIX(1,1,46,11,Lt);
        PIX(3,2,7,1,Gy);PIX(11,2,4,1,Or);PIX(17,2,11,1,Dk);
        PIX(3,5,5,1,Dk);PIX(3,6,3,1,Or);
        PIX(33,3,13,9,Gy);
        for(int j=0;j<30;j++){PIX(34+j%6*2,3+j/6*2,1,1,Bk);}
        PIX(1,12,46,9,Bk);PIX(3,14,2,1,Or);
        for(int j=0;j<3;j++){PIX(18+j*3,14,2,3,Lt);PIX(18+j*3,15,1,1,Bk);}
        for(int j=0;j<7;j++){PIX(5+j*5,18,2,1,j==1?Bl:Or);}
        PIX(34,14,4,3,Or);PIX(36,16,2,1,Bl);
        PIX(3,23,4,3,PAPER);PIX(33,23,6,4,0xc53d1a);PIX(34,22,4,4,Or);PIX(35,23,2,2,0xff8030);PIX(41,23,4,3,Bk);
        for(int j=0;j<3;j++){PIX(9+j*6,23,5,2,Dk);}
        PIX(15,25,5,1,Or);
        PIX(3,28,5,1,Bk);PIX(3,31,5,1,Bk);
        PIX(5,34,1,8,Bk);PIX(3,35+beat%5,5,2,Gy);
        for(int j=0;j<24;j++){
            int xx=9+j%6*6,yy=28+j/6*5;
            PIX(xx,yy,5,4,Dk);
            Color key=j%6==0||j==10||j==11||j==16||j==17?Lt:j==22||j==4?Or:Bk;
            PIX(xx,yy,4,3,j==beat%24&&key!=Or?PAPER:key);
            PIX(xx+1,yy,1,1,Gy);
        }
    }
#undef PIX
}

static void machine(int x,int y,int width,int index,int beat){
    machine_face(x,y,width,index,beat,false);
}
static void rear_mpc(int center,int bottom,int width,int beat){
    const Color ink=0x15131e;
    int x=center-width/2,wall=width*18/100,deck=width*56/100,y=bottom-wall;
    box(x+3,bottom-1,width-6,3,ink);
    machine_face(x,y-deck,width,0,beat,true);
    box(x,y-1,width,wall+1,ink);
    box(x+2,y,width-4,wall-2,0xb5b5bb);
    box(x+2,y,width-4,wall/2,0xe2e0db);
    box(x+2,y,width-4,2,PAPER);
    if(width>=110){
        print_at(x+6,y+2,1,0x9e2729,"AKAI");
        print_at(x+width-65,y+2,1,0x454151,"MPC SAMPLE");
    }else{
        box(x+3,y+2,width/6,2,0xb02831);box(x+width*2/3,y+2,width/4,2,0x4b4650);
    }
    // Headphones, sync, MIDI pair, stereo out and in, gain, USB-C and power.
    int line=y+wall*7/10;
    for(int i=0;i<9;i++){
        int pos=(int[]){7,13,19,25,34,43,53,62,73}[i];
        int size=width*(i<4?4:i==8?8:6)/100;
        int l=x+width*pos/100-size/2,t=line-size/2;
        box(l,t,size,size,0x625c67);
        int rim=size>=5?1:0;
        box(l+rim,t+rim,size-rim*2,size-rim*2,ink);
        if(i==8)box(l+size/2,t,1,size/2,PAPER);
    }
    box(x+width*82/100,line-1,width/15,2,ink);
    box(x+width*92/100,line-width/40,width/20,width/20,ink);
}

// The far booth faces the artist. Coordinates in this view run from the
// wrist edge (far) down to the sockets (near). Keep menus face-up.
static void rear_machine(int x,int y,int width,int index,int beat){
    enum {black=0x100f1a,steel=0x74727f,lip=0xeceae6,orange=0xff6126,gray=0xb0abb1};
    if(index%3==0){
        rear_mpc(x+width/2,y,width*72/100,beat);
        return;
    }
    int id=index%3,w=width*(id==1?77:91)/100;
    int h=width*(id==1?61:42)/100;
    x+=(width-w)/2;y-=h;
#define R(X,Y,W,H,C) box(x+(X)*w/96,y+(Y)*h/52,((X)+(W))*w/96-(X)*w/96,((Y)+(H))*h/52-(Y)*h/52,C)
#define JACK(X,Y,S) do{R((X)-(S)/2,(Y)-(S)/2,S,S,steel);R((X)-(S)/2+1,(Y)-(S)/2+1,(S)-2,(S)-2,black);}while(0)
    R(3,49,90,5,black);R(0,2,96,48,black);R(2,0,92,51,black);
    R(2,2,92,27,id==1?0x676675:id?0xc1bcbc:0xcad0d7);
    if(id==1){
        for(int i=0;i<20;i++){
            R(6+i%5*17,3+i/5*4,15,3,black);
            R(8+i%5*17,4+i/5*4,6,1,i==beat%20?lip:orange);
        }
        R(5,20,86,7,0x383643);R(33,17,30,10,black);R(36,20,24,3,steel);
        for(int i=0;i<4;i++){R(15+i*20,23,8,7,black);R(18+i*20,23,2,5,lip);}
        R(2,29,92,19,0x242432);R(3,29,90,1,steel);R(4,46,88,2,0x41404a);
        print_at(x+w/12,y+31*h/52,1,lip,w>=90?"ROLAND SP-404":"SP-404");
        JACK(10,42,6);R(16,40,7,4,gray);R(19,40,4,4,black);
        R(26,39,8,4,steel);R(27,40,6,2,black);JACK(39,42,5);JACK(46,42,5);
        for(int i=0;i<4;i++){JACK(55+i*10,42,8);}
    }else{
        for(int i=0;i<24;i++){
            R(5+i%6*13,3+i/6*4,10,3,i==1||i==beat%24?orange:i%6==5?lip:black);
        }
        R(83,4,3,13,black);R(80,7,9,4,lip);R(3,20,90,9,black);
        for(int i=0;i<9;i++)R(11+i*9,22,5,3,i%3==1?lip:orange);
        R(1,29,94,18,0xd5d2ce);R(1,37,94,10,gray);
        R(5,26,5,10,steel);R(5,26,5,3,black);R(19,26,5,10,gray);
        R(19,26,5,3,orange);R(85,26,5,10,lip);
        R(5,40,7,5,orange);R(17,36,9,11,steel);R(18,41,7,3,black);
        R(39,36,22,11,0x262433);for(int i=0;i<4;i++){JACK(43+5*i,42,5);}
        R(65,36,9,11,orange);R(83,36,9,11,lip);JACK(70,42,5);JACK(88,42,5);
    }
#undef JACK
#undef R
}
