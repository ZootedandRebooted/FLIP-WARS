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
// Hand-placed pixel runs. Each layer uses the same ink, shadow and highlight
// ramp as the clothing. Art stays anchored to the ears and jaw as feet move.
static Color glint(Color c){return ((c&0xfefefe)>>1)+0x7e7e7e;}
static void cap_art(Fit f,int row,int n,int cap){
    Color c=garment(CAP,cap),s=darken(c),d=darken(s),h=glint(c);
    int w=(int[]){24,26,24,26,26}[n];
    bool side=row==1;
    // Rounded panels, seam, button and a stitched brim.
    int seam=side?8:0;
    for(int i=0;i<12;i++){
        int a=w-((int[]){17,12,9,6,4,3,2,1,1,0,0,0})[i];
        int x=-a;
        stitch(f,x,2*i,2*a,3,INK);
        if(!i)continue;
        stitch(f,x+2,2*i,2*a-4,2,s);
        stitch(f,x+5,2*i,2*a-9,2,c);
        if(i<7)stitch(f,x+6,2*i,9-i,1,h);
        stitch(f,seam*i/12,2*i,1,2,s);
        if(i>2)stitch(f,x+9+i/3,2*i,1,2,s);
    }
    patch(f,-3,-1,6,4,1,INK);stitch(f,-2,0,4,2,h);
    stitch(f,-w+2,21,2*w-4,2,s);
    if(!row){
        patch(f,-10,15,20,10,3,INK);patch(f,-8,20,16,4,1,c);
        for(int j=-5;j<=5;j+=3)stitch(f,j,21,1,1,PAPER);
        stitch(f,5,19,2,5,GOLD);
        return;
    }
    int b=side?6:-23;
    int brim=side?34:46;
    patch(f,b,21,brim,6,2,INK);stitch(f,b+1,22,brim-3,2,c);
    stitch(f,b+4,24,brim-8,1,h);stitch(f,b+7,25,brim-14,1,d);
    if(side){
        stitch(f,b+21,26,12,2,INK);stitch(f,b+29,27,7,2,INK);
        stitch(f,-12,11,3,2,d);stitch(f,-12,13,2,1,h);
    }else for(int j=-1;j<=1;j+=2){
        stitch(f,17*j-1,10,3,2,d);stitch(f,17*j-1,12,2,1,h);
    }
    // Embroidered F.
    int logo=side?12:-4;
    stitch(f,logo+1,8,3,11,s);stitch(f,logo,7,3,11,PAPER);
    stitch(f,logo+3,7,side?4:6,3,PAPER);stitch(f,logo+3,12,side?2:4,2,PAPER);
}
static void phones(Fit f,int n,bool side,int cap,int cans,int ear,int width){
    Color shell=garment(CANS,cans),pad=cans==3?0x766455:0x2f2d36;
    Color metal=cans==1?0xa0a3a1:cans==2?0x9aa9b9:0xd7cbb1;
    int edge=width+(cap?4:2),top=cap?-5:0;
    int band=cans==3?4:5, tall=cans==1?11:cans==2?12:10;
    // Low-profile headband follows the cap and crown instead of drawing a floating streak.
    if(side){
        for(int j=0;j<8;j++){
            int x=-11+(j*j)/8,y=top+4*j;
            patch(f,x,y,band+3,6,2,INK);
            stitch(f,x+1,y+1,band,4,j<3?shell:metal);
        }
    }else if(n!=0||cap){
        patch(f,-edge+10,top,2*edge-20,band+2,2,INK);
        stitch(f,-edge+11,top+1,2*edge-22,2,shell);
        for(int sign=-1;sign<=1;sign+=2)for(int j=0;j<8;j++){
            int x=sign*(edge-11+((int[]){0,3,6,8,10,11,11,11})[j]);
            int y=top+((int[]){0,1,3,6,10,14,19,24})[j];
            patch(f,x-3,y,7,7,2,INK);
            stitch(f,x-1,y+1,3,5,j>=5?metal:shell);
        }
    }
    for(int i=0;i<(side?1:2);i++){
        int x=side?-5:i?width+1:-width-1;
        stitch(f,x-2,ear-tall-6,5,8,INK);stitch(f,x-1,ear-tall-5,2,6,metal);
        int w=side?(cans==3?8:9):5;
        for(int j=-tall;j<=tall;j++){
            int d=abs(j),r=w-(d>=tall?3:d>=tall-2?2:d>=tall-4?1:0);
            stitch(f,x-r,ear+j,2*r+1,1,INK);
            if(d<tall){stitch(f,x-r+1,ear+j,2*r-1,1,pad);}
            if(d<tall-1)stitch(f,x-r+2,ear+j,2*r-3,1,j<-5?metal:j>3?darken(shell):shell);
        }
        if(side){
            stitch(f,x-5,ear-6,2,10,metal);
            if(cans==1){ // Studio monitor: vent holes and a short cable below the cup.
                for(int j=0;j<3;j++)stitch(f,x-1+j*2,ear+1,1,3,INK);
                stitch(f,x-4,ear+tall-1,2,9,INK);
            }else if(cans==2){ // Closed back: a narrow brushed-metal edge.
                stitch(f,x+4,ear-5,1,9,metal);stitch(f,x+1,ear+4,3,1,metal);
            }else{ // Wireless: recessed seam and small status light.
                stitch(f,x+3,ear-4,1,7,pad);stitch(f,x,ear+5,2,1,0x79a489);
            }
        }
    }
}
static void facial_hair(Fit f,int row,int n,int beard){
    if(!beard||!row)return;
    Color hair=((Color[]){0x25151d,0x261822,0x773616,0x191728,0x211821})[n];
    Color shade=((Color[]){0x462934,0x492832,0xad5628,0x322739,0x453038})[n];
    int chin=(int[]){55,55,54,53,55}[n];
    if(row==2){
        // Leave a narrow skin highlight under the lip and taper at the ears.
        for(int j=-1;j<=1;j+=2){
            for(int i=0;i<8;i++){
                int x=j*(15-2*i),y=chin-((int[]){12,8,6,4,3,2,2,2})[i];
                if(beard==1){
                    stitch(f,x,y,1,2,shade);stitch(f,x-j,y+2,1,1,hair);
                }else if(beard==3||i>=5){
                    const int h[]={6,6,7,7,7,7,8,8};
                    stitch(f,x-2,y,4,h[i],i>3?INK:hair);
                    stitch(f,x-1,y,3,h[i]-2,hair);stitch(f,x-1,y+i%2,1,2,shade);
                }
            }
            if(beard!=1){
                stitch(f,j<0?-6:1,chin-9,5,2,hair);
                stitch(f,j<0?-7:5,chin-8,3,2,hair);
                if(beard==2)stitch(f,j*6-1,chin-6,2,4,hair);
            }
        }
        if(beard>1)stitch(f,-2,chin-4,4,3,hair);
    }else{
        int end=(int[]){20,17,20,18,20}[n];
        for(int i=0;i<8;i++){
            int x=end-15+2*i,y=chin-((int[]){12,8,6,5,4,3,2,3})[i];
            if(beard==1)stitch(f,x,y+i%2,1,2,hair);
            else if(beard==3||i>=5){
                stitch(f,x-1,y,4,i?7:6,INK);stitch(f,x-1,y,3,5,hair);
                stitch(f,x,y+1,1,2,shade);
            }
        }
        if(beard>1){stitch(f,end-3,chin-9,6,2,hair);stitch(f,end-4,chin-8,2,3,hair);}
    }
}
static void headgear(Fit f,int row,int n,const int *v){
    int ear=(int[]){40,40,39,39,41}[n];
    int width=(int[]){18,18,18,19,21}[n];
    if(v[CAP])cap_art(f,row,n,v[CAP]);
    facial_hair(f,row,n,v[BEARD]);
    if(v[CANS])phones(f,n,row==1,v[CAP],v[CANS],ear,width);
}
static void chain(Fit f,int value,bool side){
    if(!value)return;
    Color c=((Color[]){0,0xcad5ee,GOLD,0x89ffff})[value];
    Color d=darken(c);
    for(int j=0;j<(side?1:2);j++)for(int i=0;i<8;i++){
        int x=side?2*i:(j?-1:1)*(12-((int[]){0,1,2,3,5,7,9,12})[i]);
        int y=side?i*2:((int[]){0,3,6,9,11,13,14,15})[i];
        stitch(f,x-2,y,4,4,INK);stitch(f,x-1,y,2,3,d);
        stitch(f,x-1,y,2,2,c);stitch(f,x-1,y,1,1,i%2?PAPER:c);
    }
    f=shift_fit(f,side?14:0,19);
    if(value==3){
        for(int i=-5;i<=5;i++){
            int w=6-abs(i);
            stitch(f,-w,i,2*w,1,INK);
            if(w>1)stitch(f,1-w,i,2*w-2,1,i>0?d:c);
        }
        stitch(f,-1,-3,2,5,PAPER);stitch(f,-3,-1,6,2,PAPER);
    }else{
        patch(f,-5,-3,10,10,3,INK);patch(f,-4,-2,8,8,2,d);
        patch(f,-4,-2,7,7,2,c);patch(f,-2,0,4,3,1,INK);
        stitch(f,-2,-2,3,1,PAPER);stitch(f,1,3,1,1,PAPER);
    }
}
static void pack_art(Fit f,int value,int w,int h){
    Color c=garment(PACK_COLOR,value),d=darken(c);
    patch(f,-w/2,0,w,h,5,INK);patch(f,-w/2+2,2,w-4,h-4,4,d);
    patch(f,-w/2+3,4,w-6,h/2,3,c);
    stitch(f,-w/2+4,h/2-2,w-8,3,INK);
    patch(f,-w/2+4,h/2+3,w-8,h/2-6,2,c);
    stitch(f,-3,8,7,4,PAPER);stitch(f,-1,9,4,2,0x824127);
    stitch(f,w/2-7,h/2-1,2,5,GOLD);
}
static void costume(const Career *p,int x,int feet,int h,int dir,int pose){
    const int *v=p->outfit;int n=model_id(p);
    int row=dir==UP?0:dir==DOWN?2:1;
    bool side=row==1;
    Fit f={x,feet-h,h,dir==LEFT};
    int offset=side?head_shift(n,pose):0;
    if(v[HOOD]){
        Color c=garment(HOOD,v[HOOD]);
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
    int cx=x+((int[]){128,123,112,112,114})[n]*size/240;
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
        patch(hood,-11,0,27,12,4,INK);patch(hood,-9,2,23,8,3,garment(HOOD,v[HOOD]));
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
    // The two original performance profiles face away from the camera.
    // Their ears sit forward of the crown center in the three-quarter view.
    if(n<=1){
        if(v[CAP])cap_art(head,1,n,v[CAP]);
        if(v[BEARD])facial_hair(shift_fit(head,1,0),1,n,v[BEARD]);
        if(v[CANS])phones(shift_fit(head,5,0),n,true,v[CAP],v[CANS],40,18);
    }else headgear(head,1,n,v);
}
