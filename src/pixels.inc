// SPDX-License-Identifier: GPL-3.0-only
// Fifteen color ramps and a neutral ramp. The closest-color table is shared
// by walking, performing and riding. Index 0 is reserved for transparent ink.
static Color pixels[256];
static Uint8 color_index[32768];
static void make_palette(void){
    if(pixels[1])return;
    static const Color ramps[16]={
        0xbcb4c1,0xc1b5ff,0x6474ba,0x315bfd,0x359dec,0x19c7c3,0x81ad50,0xffd027,
        0xf26218,0xe53137,0xe54b89,0xad54c0,0x985746,0xc66e36,0xf19b61,0xffc899
    };
    for(int i=1;i<256;i++){
        int k=i&15;
        for(int j=0;j<24;j+=8){
            int c=(ramps[i/16]>>j)&255;
            int floor=j==0?16:j==8?7:11;
            int value=k<11?floor+(c-floor)*k/11:c+(255-c)*(k-11)/4;
            pixels[i]|=(Color)value<<j;
        }
    }
}
static Uint8 ink_index(int r,int g,int b){
    int key=(r>>3)*1024+(g>>3)*32+(b>>3);
    if(!color_index[key]){
        int best=1000000;
        for(int i=1;i<256;i++){
            int dr=(r|4)-(r&3)-(int)(pixels[i]>>16);
            int dg=(g|4)-(g&3)-(int)((pixels[i]>>8)&255);
            int db=(b|4)-(b&3)-(int)(pixels[i]&255);
            int error=3*dr*dr+4*dg*dg+2*db*db;
            if(error<best){best=error;color_index[key]=(Uint8)i;}
        }
    }
    return color_index[key];
}
// Sample each cell independently. Fully transparent neighbors never darken
// a bright edge. Do this once per outfit, with nearest-neighbor display.
static void pixel_cell(SDL_Surface *s,SDL_Rect src,int lines){
    int width=(src.w*lines+src.h/2)/src.h;
    for(int j=0;j<lines;j++){
        int y0=src.y+j*src.h/lines,y1=src.y+(j+1)*src.h/lines;
        for(int i=0;i<width;i++){
            int x0=src.x+i*src.w/width,x1=src.x+(i+1)*src.w/width;
            int r=0,g=0,b=0,a=0;
            for(int y=y0;y<y1;y++){
                Uint8 *q=(Uint8*)s->pixels+y*s->pitch+4*x0;
                for(int x=x0;x<x1;x++,q+=4){
                    r+=q[0]*q[3];g+=q[1]*q[3];b+=q[2]*q[3];a+=q[3];
                }
            }
            if(!a)continue;
            Uint8 index=a>=106*(x1-x0)*(y1-y0)?ink_index(r/a,g/a,b/a):0;
            Color c=pixels[index];
            for(int y=y0;y<y1;y++){
                Uint8 *q=(Uint8*)s->pixels+y*s->pitch+4*x0;
                for(int x=x0;x<x1;x++,q+=4){q[0]=c>>16;q[1]=c>>8;q[2]=c;q[3]=index?255:0;}
            }
        }
    }
}
// Tuck the crown under the hat, leaving puffs, fringe and long hair visible.
static bool tuck(int n,int x,int y,bool side){
    if(y<0||y>25||n==0)return false;
    int radius=(int[]){0,24,23,25,26}[n];
    if(side&&x>0)x+=3;
    if(y<13)return true;
    return abs(x)>radius-3+(y-13)*2/3;
}
