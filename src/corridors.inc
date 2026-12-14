// SPDX-License-Identifier: GPL-3.0-only
// The spaces between the routes belong to the surroundings. Lay down one
// continuous scene behind a route so trains go *under* the crossings.
static void launch_boat(int x,int y,int clock,Color hull){
    int bob=abs(clock%144-72)/16;
    y+=bob;
    blit(rr,shade,x-101,y-10,211,23);
    for(int i=0;i<7;i++){
        box(x-81+i*2,y-32+i*5,181-i*6,5,i<2?PAPER:i<5?hull:0x232439);
        fill(x-40+(clock/6+i*5)%17,y+10+i*6,96-i*6,3,hull,115-i*13);
    }
    box(x-49,y-71,91,40,INK);box(x-46,y-69,85,37,0xf0cfa2);
    box(x-56,y-74,107,7,hull);box(x-55,y-75,105,2,PAPER);
    for(int j=0;j<4;j++){
        box(x-42+j*20,y-63,18,22,INK);box(x-40+j*20,y-60,13,15,0x596e89);
        box(x-40+j*20,y-59,11,5,0x95bdcf);
    }
    for(int i=0;i<3;i++){
        box(x-62+i*57,y-31,16,20,INK);box(x-58+i*57,y-28,8,13,0xd28b60);
    }
    box(x-27,y-96,4,21,INK);box(x-30,y-99,10,6,GOLD);
    lamp(rr,x-25,y-96,18,178);
}
static void railway_stop(int x,int y,int index,int tick){
    int post=x+42;
    box(post-4,y-83,9,89,INK);box(post-1,y-84,3,80,0x89758a);
    box(post-13,y-120,26,48,INK);box(post-11,y-118,22,3,0x817688);
    for(int i=0;i<2;i++){
        bool on=(tick/320+index+i)%2==0;
        box(post-7,y-111+i*20,14,12,on?(i?MINT:HOT):0x412732);
        if(on)lamp(rr,post,y-106+i*20,30,134);
    }
    for(int i=0;i<3;i++){
        box(post+24+16*i,y-11,9,11,0x171321);
        box(post+24+16*i,y-9,8,3,GOLD);
    }
}
static void river_details(int x,int y,int tick,int seed,int n){
    int cx=x+64+seed%110;
    if(n==4&&seed%11==0)launch_boat(x+94+seed%44,y+108+seed%35,tick+seed,(Color[]){0xd75139,0x227788,0x0f8b8d}[seed%3]);
    else if(seed%3){
        for(int i=0;i<11;i++){
            int wave=abs((tick/3+seed+i*7)%23-11);
            fill(cx-32+wave,y+18+i*12,wave*2+19,4,i%4?lights[n]:PAPER,105-i*7);
        }
    }
    if(!n){
        for(int k=0;k<8;k++){
            int xx=x+(seed*51+97*k)%216;
            int yy=y+(tick*6+k*77+seed*51)%179;
            fill(xx,yy,2,10,0x92b4ea,96);
            fill(xx-2,yy+9,2,8,0x8abbec,78);
        }
    }
}
static void bleachers(int x,int y,int seed,int tick){
    for(int j=0;j<3;j++){
        int v=y+j*64;
        box(x,v,240,64,0x241c2b);
        box(x,v+17,240,42,0x554252);
        box(x,v+19,240,4,0xac8073);
        box(x+7,v+2,226,12,0x823d39);
        box(x+7,v+2,226,3,0xfca259);
        for(int k=0;k<3;k++){
            unsigned id=chip(seed,j,k);
            if(id%3==0)continue;
            int u=x+42+74*k;
            int h=77+abs((tick+seed)%48-24)/4;
            fan(id%2?party:cast,id%12,u,v+50,h,k<1);
        }
    }
}
static void line_backdrop(Game *g,int n,int ox,int oy){
    int tick=g->tick;
    box(0,0,1024,768,0x1d1931);
    int left=ox-3*CELL_W,width=(LINE_W+6)*CELL_W;
    for(int j=-3;j<LINE_H+3;j++){
        int y=oy+j*CELL_H;
        if(y>=816||y< -245)continue;
        if(n==4||n==0)canal(left,y,width,CELL_H,tick,lights[n]);
        else if(n==1||n==6){
            if(n==1||j%2)railway(left,y,width,tick,j==1||j==5,j==5);
            else surface_run(METAL,left,y,width,CELL_H);
        }else if(n==2)surface_run(TURF,left,y,width,CELL_H);
        else if(n==5)surface_run(BLACKTOP,left,y,width,CELL_H);
        else surface_run(TARMAC,left,y,width,CELL_H);
    }
    for(int j=-3;j<LINE_H+3;j++)for(int i=-3;i<LINE_W+3;i++){
        int x=ox+i*CELL_W,y=oy+j*CELL_H;
        if(x< -248||x>1032||y< -246||y>866||line_cell(n,i,j)!='#')continue;
        int seed=(int)(chip(i,j,n)%1000);
        if(n==0||n==4)river_details(x,y,tick,seed,n);
        else if(n==1||n==6){
            if(n==6&&!(j%2)){
                if(seed%3==0){
                    int v=(tick+seed)%92;
                    box(x+86,y+117,75,49,INK);
                    for(int k=0;k<6;k++)box(x+91+11*k,y+118,6,45,0x7a7483);
                    for(int k=0;k<5;k++){
                        int lift=(v+17*k)%92;
                        fill(x+95+lift/6,y+112-lift,46+lift/3,16,0xc6aab0,86-lift*3/4);
                    }
                }else prop(11,x+122,y+174,185);
            }
            if(seed%4==1)railway_stop(x,y+178,i+4,tick);
        }else if(n==5){
            if(j%3==0&&line_cell(n,i,j+1)=='#'&&i%2==0&&line_cell(n,i+1,j)=='#'&&line_cell(n,i+1,j+1)=='#'){
                court(x,y,480,384);
            }else if(j%3==2||j==-1)bleachers(x,y,seed,tick);
            else if(line_cell(n,i,j-1)!='#'&&j%3!=0&&seed%2==0)prop(6,x+120,y+158,173);
        }else if(n==2){
            if(!(seed%7))prop(12,x+112,y+160,167);
            else if(seed%3==0){
                prop(6,x+140,y+175,131);prop(8,x+55,y+176,108);
            }else{
                prop(seed%2?3:0,x+60+seed%102,y+147,194);
                prop(8,x+25+seed%58,y+185,108);
            }
            if(line_cell(n,i,j+1)!='#'){
                garden_light(x+10,y+178,170);
                string_lights(x,y+34,240,0xff8453);
            }
        }else{
            // Only the south face of each block has shopfronts. Interior
            // lots are flat roofs, with skylights and ventilation equipment.
            if(line_cell(n,i,j+1)=='#'&&line_cell(n,i+1,j)=='#'&&line_cell(n,i-1,j)=='#'){
                surface_run(METAL,x,y,CELL_W,CELL_H);
                fill(x,y,CELL_W,CELL_H,INK,126);
                if(seed%3){
                    int u=x+41+seed%56;
                    box(u-6,y+32,106,66,INK);box(u-3,y+35,100,60,0x89748b);
                    for(int k=0;k<5;k++)box(u+19*k,y+39,16,52,0x354056);
                    for(int k=0;k<3;k++)box(u,y+45+17*k,94,3,0x926e89);
                }
                continue;
            }
            tenement(n==3?1+(seed%2)*2:seed,x,y+192,240,265);
            fill(x,y,240,192,0x211038,76);
            if(n==3){
                for(int k=0;k<4;k++){
                    box(x+60*k,y,6,192,0x332344);
                    fill(x+60*k+7,y,3,190,0xd2dafc,91);
                }
                box(x,y+185,240,5,0xf472ce);
            }else if(seed%3==0)string_lights(x,y+96,240,0xff88c1);
            else if(seed%3==1){
                int height=25+seed%40;
                box(x+51,y+24,133,50,INK);box(x+51,y+74,133,3,0xec73cd);
                for(int k=0;k<9;k++){
                    int h=8+abs((tick+17*k+seed)%height-height/2);
                    box(x+58+k*14,y+68-h,9,h,k%3?0x53e9e0:0xec73cd);
                }
            }else if(line_cell(n,i,j+1)!='#')prop(14,x+120,y+169,113);
        }
    }
}
static void pier_edge(int x,int y,int n,int i,Color trim){
    edge_stones(x,y,CELL_W);
    if(n==1||n==6){
        for(int k=0;k<10;k++){
            box(x+k*24,y+3,19,8,GOLD);box(x+k*24+3,y+12,14,3,0x9a6535);
        }
        if(i%3==0)railway_stop(x,y,i+5,active->tick);
    }else{
        for(int k=0;k<4;k++){
            int xx=x+k*60;
            box(xx,y-27,9,37,INK);box(xx+1,y-26,4,33,0x9b7980);
            box(xx-2,y-30,13,5,trim);
        }
        box(x,y-23,240,4,INK);box(x,y-9,240,3,0x524658);
        if(i%3==0)garden_light(x+26,y+20,151);
    }
}
