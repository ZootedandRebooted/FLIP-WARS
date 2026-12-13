// SPDX-License-Identifier: GPL-3.0-only
// Offsets use the trimmed figure's 144-unit height. Map both edges of each
// run so adjacent pixels stay joined when scaling or facing left.
typedef struct {int x,y,h;bool mirror;} Fit;
static void stitch(Fit f,int x,int y,int w,int h,Color c){
    if(f.mirror)x=-x-w;
    int a=f.x+(x+144)*f.h/144-f.h,b=f.x+(x+w+144)*f.h/144-f.h;
    int t=f.y+(y+144)*f.h/144-f.h,d=f.y+(y+h+144)*f.h/144-f.h;
    if(b>a&&d>t)box(a,t,b-a,d-t,c);
}
static Fit shift_fit(Fit f,int x,int y){
    f.x+=(f.mirror?-x:x)*f.h/144;f.y+=y*f.h/144;return f;
}
static void patch(Fit f,int x,int y,int w,int h,int k,Color c){
    stitch(f,x+k,y,w-2*k,h,c);stitch(f,x,y+k,w,h-2*k,c);
    if(k>=4)stitch(f,x+2,y+2,w-4,h-4,c);
}
static Color darken(Color c){return (c&0xfefefe)>>1;}
static void headgear(Fit f,int row,int n,const int *v){
    bool side=row==1,front=row==2;
    int cap=v[CAP],cans=v[CANS],beard=v[BEARD];
    int ear=(int[]){42,43,43,43,42}[n];
    int width=(int[]){21,23,20,23,24}[n];
    if(cap){
        Color c=fabric[cap],d=darken(c);
        int w=width+3;
        for(int j=0;j<8;j++){
            int r=w-((int[]){15,9,6,4,2,2,0,0})[j];
            stitch(f,-r,j*3,2*r,4,INK);
            if(j){
                stitch(f,-r+2,j*3,2*r-4,3,d);
                stitch(f,-r+7,j*3,2*r-11,3,c);
            }
        }
        stitch(f,-3,-1,7,3,INK);stitch(f,-w+9,9,6,2,PAPER);
        stitch(f,-4,3,2,16,d);stitch(f,-w+4,18,2*w-8,2,d);
        if(row!=0){
            int b=side?9:-24;
            patch(f,b,20,side?30:48,7,2,INK);
            stitch(f,b+2,21,side?26:44,3,c);
            int z=side?11:4;
            for(int j=-1;j<=1;j++)stitch(f,z+j*4,7+abs(j)*2,2,10-abs(j)*4,PAPER);
            stitch(f,b+5,21,side?17:32,1,PAPER);
        }else{
            patch(f,-9,16,18,9,3,INK);stitch(f,-7,22,14,2,PAPER);
        }
    }
    if(cans){
        Color c=fabric[cans];
        int edge=side?2:width+1;
        if(side){
            for(int j=0;j<5;j++){
                int x=-9+j;stitch(f,x,2+j*6,8,9,INK);stitch(f,x+2,3+j*6,4,7,c);
            }
        }else if(n!=0||cap){
            int top=cap?-3:0;
            patch(f,-edge+1,top,2*edge-2,6,3,INK);
            stitch(f,-edge+6,top+1,2*edge-12,2,c);
            for(int j=-1;j<=1;j+=2){
                stitch(f,j*(edge-1)-3,top+3,8,9,INK);
                stitch(f,j*(edge-1)-1,top+4,4,8,c);
            }
        }
        for(int i=0;i<(side?1:2);i++){
            int x=side?-3:i?edge:-edge;
            if(!side){
                int y=n==0&&!cap?17:5;
                stitch(f,x-3,y,7,35-y,INK);stitch(f,x-1,y,3,34-y,c);
            }
            patch(f,x-8,ear-13,16,22,4,INK);
            patch(f,x-6,ear-11,12,17,3,darken(c));
            patch(f,x-5,ear-10,10,13,3,c);
            stitch(f,x-3,ear-7,6,6,INK);stitch(f,x-2,ear-7,3,3,PAPER);
        }
    }
    if(beard&&row){
        Color c=beard==1?0x604033:beard==2?0x30202b:0x211725;
        int chin=(int[]){55,54,54,53,55}[n];
        if(front){
            if(beard==3){
                for(int j=-1;j<=1;j+=2)for(int i=0;i<4;i++)
                    stitch(f,(14-i*3)*j-3,chin-12+i*3,6,8,c);
            }
            if(beard!=1){stitch(f,-7,chin-7,5,2,c);stitch(f,2,chin-7,5,2,c);}
            int w=beard*2+3;
            patch(f,-w,chin-3,w*2,3+beard*2,2,c);
            stitch(f,-3,chin-3,6,2,0x8f6050);
        }else{
            int end=n==0||n==4?19:16;
            if(beard==3)for(int i=0;i<4;i++)stitch(f,end-14+i*3,chin-12+i*3,6,8,c);
            patch(f,end-6,chin-5,6+beard*2,3+beard*2,2,c);
        }
    }
}
static void chain(Fit f,int value,bool side){
    if(!value)return;
    Color c=((Color[]){0,0xd0dfef,GOLD,0x89ffff})[value];
    for(int i=0;i<5;i++)for(int j=0;j<(side?1:2);j++){
        int x=side?i*3:(j?-1:1)*(10-i*2);
        stitch(f,x-2,i*3,5,5,INK);stitch(f,x-1,i*3,3,3,i==2?PAPER:c);
    }
    f=shift_fit(f,side?12:0,16);
    int w=value==1?3:4;
    patch(f,-w-1,-3,2*w+2,2*w+3,2,INK);
    patch(f,-w,-2,2*w,2*w+1,2,c);
    if(value==3){stitch(f,-2,-1,4,8,PAPER);stitch(f,-4,2,8,2,PAPER);}
    else stitch(f,-1,0,3,3,value==2?0xb25f17:PAPER);
}
static void pack_art(Fit f,int value,int w,int h){
    Color c=fabric[value],d=darken(c);
    patch(f,-w/2,0,w,h,5,INK);patch(f,-w/2+2,2,w-4,h-4,4,d);
    patch(f,-w/2+3,4,w-6,h/2,3,c);
    stitch(f,-w/2+4,h/2-2,w-8,3,INK);
    patch(f,-w/2+4,h/2+3,w-8,h/2-6,2,c);
    stitch(f,-3,8,7,4,PAPER);stitch(f,-1,9,4,2,0x824127);
    stitch(f,w/2-7,h/2-1,2,5,GOLD);
}
static void costume(int x,int feet,int h,int dir,int pose){
    const int *v=active->p.outfit;int n=model_id(&active->p);
    int row=dir==UP?0:dir==DOWN?2:1;
    bool side=row==1;
    Fit f={x,feet-h,h,dir==LEFT};
    int offset=side?head_shift(n,pose):0;
    if(v[HOOD]){
        Color c=fabric[v[HOOD]];
        if(!row){
            patch(f,-20,52,40,14,4,INK);patch(f,-18,54,36,10,4,c);
            stitch(f,-13,56,26,4,darken(c));stitch(f,-6,61,12,3,c);
        }else if(side){
            patch(f,-20+offset,53,25,12,4,INK);patch(f,-18+offset,55,21,8,3,c);
            stitch(f,-13+offset,56,16,3,darken(c));stitch(f,-16+offset,60,6,2,PAPER);
        }else for(int j=-1;j<=1;j+=2){
            int a=j*13;
            patch(f,a-8,54,16,12,4,INK);patch(f,a-6,56,12,8,3,c);
            stitch(f,a-1,62,2,13,PAPER);stitch(f,a-1,74,3,3,darken(c));
        }
    }
    if(v[PACK_COLOR]&&row!=2&&n==4){
        pack_art(shift_fit(f,side?-20+offset:0,v[HOOD]?64:61),v[PACK_COLOR],side?18:32,35);
    }
    if(row)chain(shift_fit(f,offset,57),v[CHAIN],side);
    headgear(shift_fit(f,offset,0),row,n,v);
}
static void stage_player(int x,int y,int size,bool hit){
    const Career *p=&active->p;int n=model_id(p);const int *v=p->outfit;
    SDL_Rect src={hit*627,(n!=0&&n!=4)*627,627,627};
    SDL_RenderCopy(rr,set_texture(p),&src,&(SDL_Rect){x,y,size,size});
    int cx=x+(n==4?113:112)*size/240;
    Fit head={cx,y+9*size/240,size*255/240,false};
    if(n==2||n==3){
        SDL_Rect face=walks[n][3];face.h=face.h*56/144;
        int width=face.w*size*107/(face.h*240);
        SDL_RenderCopy(rr,walk_texture(p),&face,&(SDL_Rect){cx-width/2,y+size*7/240,width,size*107/240});
        head.h=size*275/240;
    }else if(n==4){head.y=y+size*9/240;head.h=size*270/240;}
    else if(n==0){head.h=size*295/240;}
    if(v[HOOD]){
        Fit hood=shift_fit(head,-12,53);
        patch(hood,-11,0,27,12,4,INK);patch(hood,-9,2,23,8,3,fabric[v[HOOD]]);
    }
    if(v[PACK_COLOR]&&(n==0||n==4)){
        Fit bag=shift_fit(head,-29,62);
        pack_art(bag,v[PACK_COLOR],29,37);
    }
    if(v[CHAIN]){
        Color metal=((Color[]){0,0xd0dfef,GOLD,0x89ffff})[v[CHAIN]];
        for(int i=0;i<7;i++){
            stitch(head,4+i*2,53+i,4,3,INK);stitch(head,4+i*2,53+i,2,2,i%3?metal:PAPER);
        }
    }
    headgear(head,1,n,v);
}
