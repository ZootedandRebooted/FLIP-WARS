// SPDX-License-Identifier: GPL-3.0-only
static SDL_Texture *rider,*styled,*styled_perf;
static int style_code=-1;
static void ride(SDL_Renderer *r,int x,int y,int h,int dir,bool lift){
    int pose=dir==UP?2:dir==DOWN?3:lift?1:0;
    SDL_Rect src=(SDL_Rect[]){{62,60,532,520},{690,47,523,543},{169,663,294,553},{774,661,306,554}}[pose];
    int w=src.w*h/src.h;
    blit(r,shade,x-w/2,y-10,w,13);
    SDL_Rect dest={x-w/2,y-h,w,h};
    SDL_RenderCopyEx(r,rider,&src,&dest,0,NULL,dir==LEFT?SDL_FLIP_HORIZONTAL:SDL_FLIP_NONE);
}
void owner_open(const char *path){
    if(private_walk)return;
    char file[1200];snprintf(file,sizeof file,"%s/owner.png",path);
    FILE *f=fopen(file,"rb");if(!f)return;fclose(f);
    private_walk=people_sheet(rr,file,walks[4],3);
    snprintf(file,sizeof file,"%s/owner-perform.png",path);
    private_perf=asset(rr,file,1254,1254,NULL);
}
bool owner_available(void){return private_walk&&private_perf;}
// Palette changes happen at outfit selection time, never in the frame loop.
static SDL_Texture *dress(const char *file,const Career *p,bool battle){
    SDL_Surface *src=read_image(file);if(!src)return NULL;
    SDL_Surface *s=SDL_ConvertSurfaceFormat(src,SDL_PIXELFORMAT_RGBA32,0);
    SDL_FreeSurface(src);if(!s)return NULL;
    static const int dyes[][3]={{0,0,0},{42,133,255},{239,44,60},{255,182,35}};
    static const int tones_rgb[][3]={{0,0,0},{113,60,38},{194,115,69},{249,191,151}};
    for(int y=0;y<s->h;y++)for(int x=0;x<s->w;x++){
        Uint8 *pix=(Uint8 *)s->pixels+s->pitch*y+4*x;
        if(pix[3]<110)continue;
        int r=pix[0],g=pix[1],b=pix[2],lum=(r*3+g*5+b*2)/10;
        int band=battle?50:(y%418)*100/418;
        bool skin=r>55&&r>g+12&&g>b+7&&g>r*26/100&&g<r*85/100&&b<r*8/10;
        if(skin&&p->outfit[3]&&band<79){
            int norm=(int[]){159,163,233,231,170}[p->outfit[0]];
            for(int j=0;j<3;j++){
                int v=tones_rgb[p->outfit[3]][j]*r/norm;
                pix[j]=v>255?255:v;
            }
        }else if(!skin&&lum>30&&band>37){
            int k=band>81?6:band>64?5:lum>185?9:4;
            if(p->outfit[k])for(int j=0;j<3;j++){
                int v=dyes[p->outfit[k]][j]*(lum+45)/175;
                pix[j]=v>255?255:v;
            }
        }
    }
    SDL_Texture *out=SDL_CreateTextureFromSurface(rr,s);SDL_FreeSurface(s);return out;
}
static void style_update(Career *p){
    int code=0;for(int i=0;i<12;i++)code=code*5+p->outfit[i];
    if(style_code==code)return;
    style_code=code;SDL_DestroyTexture(styled);SDL_DestroyTexture(styled_perf);
    styled=styled_perf=NULL;
    if(p->outfit[0]==4||!(p->outfit[3]||p->outfit[4]||p->outfit[5]||p->outfit[6]||p->outfit[9]))return;
    styled=dress(((const char *[]){"content/alternate.png","content/producer.png","content/fade.png","content/bob.png"})[p->outfit[0]],p,false);
    styled_perf=dress("content/perform.png",p,true);
}
