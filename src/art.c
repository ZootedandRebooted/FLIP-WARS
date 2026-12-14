// SPDX-License-Identifier: GPL-3.0-only
#include "act.h"
#include <stdarg.h>
#include <math.h>
#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#ifdef HOST_PNG
#include <png.h>
#endif

static SDL_Texture *street,*producer,*status,*radar,*shade,*menu_panel;
static SDL_Texture *fleet,*locals,*turns,*depth,*rooms,*glow,*waste_can[2];
static void *images;
typedef SDL_Surface *(*Loader)(const char *);
static Loader read_image;
#ifdef HOST_PNG
static SDL_Surface *host_png(const char *path){
    png_image image={.version=PNG_IMAGE_VERSION};
    if(!png_image_begin_read_from_file(&image,path))return NULL;
    image.format=PNG_FORMAT_RGBA;
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,image.width,image.height,32,SDL_PIXELFORMAT_RGBA32);
    if(s&&!png_image_finish_read(&image,NULL,s->pixels,s->pitch,NULL)){
        SDL_FreeSurface(s);s=NULL;
    }
    png_image_free(&image);return s;
}
#endif
#include "indoor.inc"
static SDL_Texture *asset(SDL_Renderer *r,const char *file,int w,int h,SDL_Rect *region){
    SDL_Surface *s=read_image(file);
    if(!s||s->w!=w||s->h!=h){
        if(s)SDL_FreeSurface(s);
        SDL_SetError("Missing or unexpected art: %s",file);return NULL;
    }
    if(region){
        SDL_Surface *part=SDL_CreateRGBSurfaceWithFormat(0,region->w,region->h,32,SDL_PIXELFORMAT_RGBA32);
        if(!part||SDL_BlitSurface(s,region,part,NULL)){
            SDL_FreeSurface(s);SDL_FreeSurface(part);return NULL;
        }
        SDL_FreeSurface(s);s=part;
        for(int i=0;i<7;i++)for(int j=0;j<7-i;j++){
            Uint32 *p=s->pixels;int n=s->w*s->h;
            p[i*s->w+j]=p[(i+1)*s->w-1-j]=p[n-i*s->w-1-j]=p[n-(i+1)*s->w+j]=0;
        }
    }
    SDL_Texture *tex=SDL_CreateTextureFromSurface(r,s);SDL_FreeSurface(s);
    if(tex)SDL_SetTextureScaleMode(tex,SDL_ScaleModeNearest);
    return tex;
}
typedef Uint32 Color;
enum { INK=0x14121f, PAPER=0xfff4e2, GOLD=0xffbe47 };
static SDL_Surface *canvas;
static bool begin(int w,int h){
    canvas=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_ARGB8888);
    if(canvas)SDL_FillRect(canvas,NULL,0);
    return canvas!=NULL;
}
static void rect(int x,int y,int w,int h,Color c){
    SDL_Rect b={x,y,w,h};
    SDL_FillRect(canvas,&b,c|0xff000000);
}
static SDL_Texture *finish(SDL_Renderer *r){
    SDL_Texture *t=SDL_CreateTextureFromSurface(r,canvas);
    SDL_FreeSurface(canvas);canvas=NULL;
    return t;
}
// Hand-lettered 5 x 7 bitmap alphabet. Each byte is one horizontal scanline.
static const unsigned char alphabet[][7]={
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{15,16,16,16,16,16,15},
 {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
 {15,16,16,23,17,17,15},{17,17,17,31,17,17,17},{31,4,4,4,4,4,31},
 {7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,25,21,19,19,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
 {17,17,17,17,17,10,4},{17,17,17,21,21,27,17},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,6,8,16,31},
 {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
 {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
 {14,17,17,15,1,1,14},{0,0,0,0,0,0,0},{1,2,2,4,8,8,16},
 {0,0,0,31,0,0,0},{0,4,4,31,4,4,0},{0,4,0,0,0,4,0},
 {4,15,20,14,5,30,4},{25,25,2,4,8,19,19},{12,18,20,8,21,18,13}
};
static int letter(char c){
    const char *set="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 /-+:$%&";
    const char *p=strchr(set,c);return p?(int)(p-set):36;
}
static void text(int x,int y,const char *s,int k,Color c){
    while(*s){
        const unsigned char *g=alphabet[letter(*s++)];
        for(int j=0;j<7;j++)for(int i=0;i<5;i++)
            if(g[j]&(16>>i))rect(x+i*k,y+j*k,k,k,c);
        x+=6*k;
    }
}
static void panel(int x,int y,int width,int height,Color c){
    rect(x+6,y,width-12,height,c);rect(x,y+6,width,height-12,c);
    rect(x+3,y+3,width-6,height-6,c);
}
// Match the playable street, including the narrow entrance under the tracks.
// A cell is one pixel across and two tall before the map is scaled.
static SDL_Texture *make_radar(SDL_Renderer *r){
    Map m;
    if(!read_map(&m,"content/street.map")||!begin(92,68))return NULL;
    rect(0,0,92,68,INK);rect(2,2,88,64,0x314454);
    for(int j=28;j<ROWS;j++)for(int i=7;i<87;i++){
        if(m.grid[j][i]=='.')rect(i-1,4+(j-28)*2,1,2,0xa99c98);
    }
    for(int i=735/TILE;i<=1040/TILE;i+=2)rect(i-1,4+(583/TILE-28)*2,1,2,0xd8a759);
    rect(16,56,4,4,0xd9c7a8);rect(23,16,4,4,0xd9c7a8);
    rect(64,54,4,4,0xd9c7a8);
    SDL_Texture *t=finish(r);
    if(t)SDL_SetTextureScaleMode(t,SDL_ScaleModeNearest);
    return t;
}
// Paint one reusable atlas-free curb prop per finish. Depth-sorted on the
// street, so legs, cars and railings pass in front at the correct height.
static void can_oval(int cx,int cy,int rx,int ry,Color c){
    for(int y=-ry;y<=ry;y++){
        int w=(int)(rx*sqrt(1.0-(double)(y*y)/(ry*ry)));
        rect(cx-w,cy+y,2*w+1,1,c);
    }
}
static SDL_Texture *make_waste_can(SDL_Renderer *r,bool metal){
    if(!begin(64,96))return NULL;
    Color outline=0x151a20,base=metal?0x3f474f:0x202b2b;
    Color mid=metal?0x647079:0x354443,lit=metal?0x94a0a7:0x647573;
    can_oval(32,89,28,6,0x29252f);
    can_oval(32,83,28,10,outline);rect(3,19,58,65,outline);
    for(int y=20;y<86;y++){
        int inset=(y-20)/39;
        for(int x=5+inset;x<59-inset;x++){
            int rib=(x-5)%7,bend=(x*19+y*23+x*y)%119;
            Color c=rib<2?base:rib==2?lit:mid;
            if(x>46&&rib!=2)c=base;
            if(y>77&&rib>2)c=base;
            if(y>36&&y<76&&bend==0)c=0x876955;
            rect(x,y,1,1,c);
        }
    }
    can_oval(32,81,26,6,base);rect(8,82,46,3,outline);
    can_oval(32,22,31,12,outline);can_oval(32,18,31,13,base);
    can_oval(32,15,30,11,lit);can_oval(32,15,26,8,mid);
    can_oval(32,14,20,5,outline);can_oval(32,13,17,3,0x282631);
    rect(11,23,18,2,lit);rect(33,24,17,2,mid);
    rect(15,32,15,3,0xaba494);rect(16,35,10,1,base);
    rect(40,55,6,2,lit);rect(39,57,5,1,base);
    SDL_Texture *t=finish(r);
    if(t)SDL_SetTextureScaleMode(t,SDL_ScaleModeNearest);
    return t;
}
bool open_art(SDL_Renderer *r){
#ifdef HOST_PNG
    read_image=host_png;
#else
    images=SDL_LoadObject("libSDL2_image-2.0.so.0");
    if(!images)return false;
    void *symbol=SDL_LoadFunction(images,"IMG_Load");
    if(!symbol)return false;
    memcpy(&read_image,&symbol,sizeof read_image);
#endif
    street=asset(r,"content/street.png",ART_W,ART_H,NULL);
    if(!street)return false;
    waste_can[0]=make_waste_can(r,false);waste_can[1]=make_waste_can(r,true);
    if(!waste_can[0]||!waste_can[1])return false;
    producer=people_sheet(r,"content/producer.png",walks[1],3);
    if(!producer)return false;
    if(!begin(252,63))return false;
    panel(0,0,252,63,PAPER);panel(3,3,246,57,INK);
    text(14,11,"PRODUCER    LV 12",2,PAPER);text(14,37,"HYPE 42/42",2,0x7fe5ff);
    rect(145,39,90,8,0x7af08b);
    status=finish(r);
    if(!status)return false;
    fleet=asset(r,"content/traffic.png",1254,1254,NULL);
    locals=asset(r,"content/crowd.png",1254,1254,NULL);
    rooms=asset(r,"content/inside.png",1024,1536,NULL);
    depth=asset(r,"content/avenue.png",1254,1254,NULL);
    turns=asset(r,"content/turns.png",1254,1254,NULL);
    if(!turns)return false;
    if(!fleet||!locals||!rooms||!depth||!begin(80,80))return false;
    Uint32 *pix=canvas->pixels;
    for(int i=0;i<80;i++)for(int j=0;j<80;j++){
        int a=1600-(i-40)*(i-40)-(j-40)*(j-40);
        if(a>0)pix[i+j*80]=(((unsigned)(a*a/11000))<<24)|0xffc473;
    }
    glow=finish(r);
    if(!glow)return false;
    SDL_SetTextureBlendMode(glow,SDL_BLENDMODE_ADD);
    radar=make_radar(r);
    if(!radar||!begin(80,16))return false;
    for(int i=0;i<80;i++)for(int j=0;j<16;j++){
        int dx=i-40,dy=(j-8)*5;
        if(dx*dx+dy*dy<1590)rect(i,j,1,1,0x180e25);
    }
    shade=finish(r);
    if(!shade)return false;
    SDL_SetTextureAlphaMod(shade,138);
    return true;
}
static int blit(SDL_Renderer *r,SDL_Texture *t,int x,int y,int w,int h){
    SDL_Rect dst={x,y,w,h};return SDL_RenderCopy(r,t,NULL,&dst);
}
static void marker(SDL_Renderer *r,int x,int y,int dir){
    for(int layer=0;layer<2;layer++){
        if(layer)SDL_SetRenderDrawColor(r,234,55,40,255);
        else SDL_SetRenderDrawColor(r,255,250,225,255);
        for(int j=-8+layer*3;j<=7-layer*2;j++){
            int half=(j+9)/2+1-layer*2;
            if(half<1)half=1;
            int k=dir==UP||dir==LEFT?j:-j;
            if(dir==UP||dir==DOWN)SDL_RenderDrawLine(r,x-half,y+k,x+half,y+k);
            else SDL_RenderDrawLine(r,x+k,y-half,x+k,y+half);
        }
    }
}
// A small high-contrast compass tip keeps adjacent stops visible.
static void compass(SDL_Renderer *r,int x,int y,int dir){
    for(int j=-5;j<=4;j++){
        int h=(j+6)/2;
        for(int layer=0;layer<2;layer++){
            if(layer&&(j< -2||j==4))continue;
            if(layer)SDL_SetRenderDrawColor(r,240,46,47,255);
            else SDL_SetRenderDrawColor(r,255,253,226,255);
            int d=dir==UP||dir==LEFT?j:-j,w=h-layer;
            if(dir==UP||dir==DOWN)SDL_RenderDrawLine(r,x-w,y+d,x+w,y+d);
            else SDL_RenderDrawLine(r,x+d,y-w,x+d,y+w);
        }
    }
}
static Game *active;
static void home_plan(SDL_Renderer *r,const Actor *a,int x,int y,int scale){
    blit(r,radar,x,y,92*scale,68*scale);
    if(active&&active->p.bike&&active->page!=LINK_ROOM){
        const int exits[][3]={{1016,UPTOWN_Y,UP},{124,638,LEFT},{1284,650,RIGHT}};
        SDL_SetRenderDrawColor(r,93,224,156,255);
        for(int i=0;i<3;i++){
            int mx=x+(exits[i][0]-16)*scale/TILE,my=y+(exits[i][1]-416)*scale*2/TILE;
            int s=2*scale,dir=exits[i][2];
            if(dir==UP){
                SDL_RenderDrawLine(r,mx,my-s,mx-s,my);SDL_RenderDrawLine(r,mx,my-s,mx+s,my);
                SDL_RenderDrawLine(r,mx,my-s,mx,my+s);
            }else{
                int dx=dir==LEFT?-s:s;
                SDL_RenderDrawLine(r,mx+dx,my,mx,my-s);SDL_RenderDrawLine(r,mx+dx,my,mx,my+s);
                SDL_RenderDrawLine(r,mx+dx,my,mx-dx,my);
            }
        }
    }
    int px=x+(a->x-16)*scale/TILE,py=y+(a->y-416)*scale*2/TILE;
    if(scale==1)compass(r,px,py,a->dir);
    else marker(r,px,py,a->dir);
}
static SDL_Texture *popup;
static char last_message[80];
static int vx(const Actor *a,int x){return (x-a->cx)*1024/W;}
static int vy(const Actor *a,int y){return (y-a->cy)*768/H;}
static void lamp(SDL_Renderer *r,int x,int y,int rad,int alpha){
    SDL_SetTextureAlphaMod(glow,alpha);
    blit(r,glow,x-rad,y-rad,rad*2,rad*2);
}

static SDL_Renderer *rr;
static SDL_Texture *squares,*floor_art,*show1,*show2;
static void club_scene(Game *g);
static void room_people(const District *d);
static SDL_Texture *stage,*performer,*private_perf,*private_walk,*cast,*party,*fade,*bob;
static SDL_Texture *flex,*apartment,*records,*font_atlas;
#include "skin.inc"
static void costume(const Career *,int,int,int,int,int);
static void indoor_actor(SDL_Renderer *r,const Actor *p,int x,int feet,int h){
    int look=active?model_id(&active->p):1;
    int pose=(int[]){0,1,0,2}[p->walk/20];
    int row=p->dir==UP?0:p->dir==DOWN?2:1;
    SDL_Texture *sheet=active?walk_texture(&active->p):producer;
    int lift=0;
    blit(r,shade,x-h/4,feet-7,h/2,12);
    person(r,sheet,walks[look][3*row+pose],x,feet-lift,h,p->dir==LEFT||(row!=1&&pose==2));
    if(active)costume(&active->p,x,feet-lift,h,p->dir,pose);
}
// Verify the actual rendered rows on the current backend. The temporary plate
// never reaches the display or disk, including when an owner look is installed.
bool room_scale_test(SDL_Renderer *r){
    SDL_Texture *looks[]={flex,producer,fade,bob,private_walk};
    int count=owner_available()?5:4;
    SDL_Surface *sheet=SDL_CreateRGBSurfaceWithFormat(0,1024,768,32,SDL_PIXELFORMAT_ARGB8888);
    if(!sheet)return false;
    bool ok=true;
    for(int first=0;first<count;first+=4){
        SDL_SetRenderDrawColor(r,0,255,0,255);SDL_RenderClear(r);
        for(int i=first;i<count&&i<first+4;i++)for(int j=0;j<9;j++){
            person(r,looks[i],walks[i][j],56+112*j,180+(i-first)*192,ROOM_HEIGHT,false);
        }
        if(SDL_RenderReadPixels(r,NULL,sheet->format->format,sheet->pixels,sheet->pitch)){
            ok=false;break;
        }
        for(int i=first;i<count&&i<first+4;i++)for(int j=0;j<9;j++){
            int top=192,base=-1;
            for(int y=0;y<192;y++){
                Uint32 *line=(Uint32 *)((Uint8*)sheet->pixels+((i-first)*192+y)*sheet->pitch);
                for(int x=j*112;x<(j+1)*112;x++)if(((line[x]>>8)&255)<200){
                    if(y<top)top=y;
                    base=y;break;
                }
            }
            if(abs(base-179)>2||abs(top-(180-ROOM_HEIGHT))>2){
                printf("scale mismatch look=%d pose=%d top=%d bottom=%d\n",i,j,top,base);ok=false;
            }
        }
    }
    SDL_FreeSurface(sheet);
    if(ok)printf("PASS room scale / %d walking frames at %d px, matching baselines within 2 px\n",9*count,ROOM_HEIGHT);
    return ok;
}
static void hero(SDL_Renderer *r,const Actor *p,int sx,int sy,int height){
    if(active&&active->p.riding&&p==active->a&&!active->d->room){
        ride(r,sx,sy,height+11+(p->walk/18)%2,p->dir,active->spin);return;
    }
    indoor_actor(r,p,sx,sy,height);
}
static void pedestrian(SDL_Renderer *r,const Actor *a,const Local *p,unsigned tick){
    static const SDL_Rect frames[]={
        {86,14,178,285},{417,13,120,285},{696,14,191,285},{1048,13,117,285},
        {79,326,196,293},{395,326,157,293},{699,326,190,293},{1026,326,157,293},
        {72,636,184,300},{398,636,151,300},{660,636,216,300},{989,636,222,300},
        {64,974,209,280},{373,964,182,290},{656,941,204,313},{925,977,320,277}
    };
    int type=p->look+(p->look==0||p->look==4?p->pose:0);
    SDL_Rect src=frames[type];
    int x=vx(a,p->x),y=vy(a,p->y);
    int h=45+(p->y-325)*67/585;
    if(type==12||type==13)h=p->y<300?62:87;
    if(type==14||type==15)h=72;
    if(type==11||type==15)h+=(int[]){0,1,3,1}[(tick/15)%4];
    if(type==10||type==8)h+=p->pose;
    int w=src.w*h/src.h;
    SDL_Rect box={x-w/2,y-h,w,h};
    if(x+w<0||x-w>=1024)return;
    if(p->y>340)blit(r,shade,x-w/2,y-4,w,8);
    SDL_RenderCopyEx(r,locals,&src,&box,0,NULL,p->facing?SDL_FLIP_HORIZONTAL:SDL_FLIP_NONE);
}
static const SDL_Rect motors[]={
    {17,70,408,198},{449,72,363,196},{844,83,395,190},{7,359,457,220},
    {485,360,343,222},{857,340,392,242},{83,629,311,285},{484,622,324,294},
    {855,628,345,280},{26,956,1204,275},{69,109,495,432},{678,89,490,451},
    {79,731,480,448},{664,681,514,499}
};
static const SDL_Rect turn_frames[4][4]={
    {{45,58,227,216},{331,69,257,207},{623,81,294,189},{936,115,307,146}},
    {{46,375,226,196},{319,368,276,206},{619,383,295,188},{935,403,309,160}},
    {{47,670,225,223},{324,666,275,218},{620,673,297,212},{929,695,317,174}},
    {{44,1002,227,211},{317,1002,279,203},{619,1018,301,180},{927,1030,322,161}}
};
static int clamp_turn(const Car *c){
    int s=c->distance/16;
    return s<220?0:s<286?1:s<355?2:3;
}
static void vehicle(SDL_Renderer *r,const Actor *a,const Car *c,unsigned tick,int night){
    SDL_Rect src=motors[c->kind];
    int h,w=car_width(c)*1024/W;
    int x=vx(a,c->x),y=vy(a,c->y);
    if(x+w/2<0||x-w/2>=1024)return;
    h=car_height(c)*1024/W;
    int frame=clamp_turn(c);
    if(c->kind>=FRONT){
        int row=c->kind==CAB?0:c->kind==FRONT?1:c->kind==BACK?2:3;
        src=turn_frames[row][frame];
    }
    bool bike=c->kind==BIKE||c->kind==QUAD;
    bool left=c->speed<0&&c->kind<FRONT;
    double angle=0;
    if(bike){
        int q=c->age%142;
        int degree=28-(q<28?q:q>113?141-q:28)*c->velocity/(16*abs(c->speed));
        angle=left?-degree:degree;
    }
    SDL_Rect box={x-w/2,y-h,w,h};
    SDL_Point pivot={left?3*w/4:w/4,h-3};
    SDL_RenderSetClipRect(r,&(SDL_Rect){vx(a,90),0,1025,768});
    if(c->kind<FRONT||frame==3)SDL_RenderSetClipRect(r,&(SDL_Rect){vx(a,90),0,vx(a,1306)-vx(a,90),768});
    blit(r,shade,x-w/2,y-h/13,w,h/9+2);
    SDL_RenderCopyEx(r,c->kind<FRONT?fleet:turns,&src,&box,angle,&pivot,
                     left?SDL_FLIP_HORIZONTAL:SDL_FLIP_NONE);
    if(c->kind<BIKE){
        lamp(r,x+(left?-1:1)*(w/2-7),y-h/3,26,95+night);
        if(c->kind==MEDIC&&tick%20<10)lamp(r,x,y-h+10,42,198);
    }
    if(c->kind<BIKE&&c->velocity<abs(c->speed)*10){
        lamp(r,x+(left?1:-1)*(w/2-9),y-h/3,15,169);
        SDL_SetRenderDrawColor(r,255,42,36,255);
        SDL_Rect brake={x+(left?1:-1)*(w/2-9)-4,y-h/3-3,8,5};
        SDL_RenderFillRect(r,&brake);
    }
    if((c->kind==FRONT||c->kind==CAB)&&frame==0){
        lamp(r,x-w/3,y-h/3,w/4,128);lamp(r,x+w/3,y-h/3,w/4,128);
    }
    SDL_RenderSetClipRect(r,NULL);
}
static void transit(SDL_Renderer *r,const Actor *a,const District *d){
    int l=vx(a,680),t=vy(a,49);
    SDL_RenderSetClipRect(r,&(SDL_Rect){l,t,vx(a,1310)-l,vy(a,181)-t});
    for(int n=0;n<4;n++){
        SDL_Rect dest={vx(a,d->rail+n*499),vy(a,65),416,96};
        if(dest.x+416>=l&&dest.x<vx(a,1310))SDL_RenderCopy(r,fleet,&motors[TRAIN],&dest);
    }
    SDL_RenderSetClipRect(r,NULL);
}
static void signals(SDL_Renderer *r,const Actor *a,const District *d){
    int x=vx(a,728),y=vy(a,397);
    if(d->signal!=WALK){
        SDL_SetRenderDrawColor(r,19,21,23,255);SDL_RenderFillRect(r,&(SDL_Rect){x-13,y-14,26,28});
        SDL_SetRenderDrawColor(r,255,d->signal==AMBER?173:69,42,255);
        SDL_RenderFillRect(r,&(SDL_Rect){x-6,y-2,13,10});
        for(int k=0;k<4;k++)SDL_RenderFillRect(r,&(SDL_Rect){x-6+k*4,y-9,2,9});
        SDL_RenderFillRect(r,&(SDL_Rect){x-10,y-3,5,6});
    }
    int pole=vx(a,685),py=vy(a,367);
    SDL_SetRenderDrawColor(r,23,22,30,255);
    SDL_RenderFillRect(r,&(SDL_Rect){pole-10,py-47,21,54});
    for(int i=0;i<3;i++){
        bool lit=(d->signal==ROAD&&i==2)||(d->signal==AMBER&&i==1)||(d->signal==WALK&&i==0);
        SDL_SetRenderDrawColor(r,lit?(i==2?49:255):52,lit?(i==0?45:224):46,lit?(i==2?132:42):49,255);
        SDL_RenderFillRect(r,&(SDL_Rect){pole-5,py-42+16*i,11,11});
    }
}
static bool roaming(void){
    return active&&active->page==LINK_ROOM&&active->link.step==LINK_CITY;
}
static void guest_actor(SDL_Renderer *r,int slot,int x,int feet,int h,int dir,int pose){
    const Social *hub=&active->link.hub;
    const OnlineLook *look=hub->plaza?&hub->visitors[slot].look:&hub->partner;
    Career other={0};
    if(look->shared)memcpy(other.outfit,look->outfit,sizeof other.outfit);
    else other.outfit[HAIR]=hub->plaza?slot%4:active->link.seat;
    int n=other.outfit[HAIR],row=dir==UP?0:dir==DOWN?2:1;
    SDL_Texture *sheet=look->shared?guest_texture(&other,slot):((SDL_Texture *[]){flex,producer,fade,bob})[n];
    person(r,sheet,walks[n][3*row+pose],x,feet,h,dir==LEFT||(row!=1&&pose==2));
    if(look->shared)costume(&other,x,feet,h,dir,pose);
}
static void friend_sprite(SDL_Renderer *r,const Actor *p,int slot,int x,int feet,int h){
    blit(r,shade,x-h/4,feet-7,h/2,12);
    guest_actor(r,slot,x,feet,h,p->dir,(int[]){0,1,0,2}[p->walk/20]);
}
static void route_wayfinding(const Actor *a,bool posts);
static void street_scene(SDL_Renderer *r,const Actor *a,const District *d,bool weather){
    SDL_Rect region={a->cx,a->cy,W,H};
    SDL_RenderCopy(r,street,&region,NULL);
    if(active)route_wayfinding(a,false);
    transit(r,a,d);signals(r,a,d);
    // A parked car occupies the curb by the tree, clear of both travel lanes.
    SDL_Rect bay={vx(a,1157),vy(a,429),45,42};
    SDL_RenderCopy(r,depth,&motors[REAR],&bay);
    // Shadows and sprites share the foot-position sort order.
    static const int cans[][5]={{719,566,43,65,1},{1359,562,46,67,0},{563,875,59,98,0},{1107,904,64,116,1}};
    struct Layer {int y,kind,id;} layers[LOCALS+CARS+10+CROWD];int total=0;
    for(int i=0;i<4;i++)layers[total++]=(struct Layer){cans[i][1],6,i};
    layers[total++]=(struct Layer){a->y,0,0};
    if(roaming()&&active->link.hub.plaza){
        for(int i=0;i<CROWD;i++){
            Visitor *v=&active->link.hub.visitors[i];
            if(v->name[0])layers[total++]=(struct Layer){v->actor.y,5,i};
        }
    }else if(roaming())layers[total++]=(struct Layer){active->link.peer.y,5,0};
    for(int i=0;i<=d->count;i++)if(d->people[i].visible)
        layers[total++]=(struct Layer){d->people[i].y,1,i};
    for(int i=0;i<CARS;i++)if(d->fleet[i].on)
        layers[total++]=(struct Layer){d->fleet[i].y,2,i};
    layers[total++]=(struct Layer){818,3,0};
    layers[total++]=(struct Layer){864,4,0};
    for(int i=1;i<total;i++){
        struct Layer k=layers[i];int j=i;
        for(;j>0&&layers[j-1].y>k.y;j--)layers[j]=layers[j-1];
        layers[j]=k;
    }
    for(int i=0;i<total;i++){
        int n=layers[i].id;
        switch(layers[i].kind){
        case 6:{
            const int *q=cans[n];
            int x=vx(a,q[0]-q[2]/2),y=vy(a,q[1]-q[3]);
            blit(r,waste_can[q[4]],x,y,vx(a,q[0]+q[2]/2)-x,vy(a,q[1])-y);
            break;
        }
        case 5:{
            Actor *peer=active->link.hub.plaza?&active->link.hub.visitors[n].actor:&active->link.peer;
            friend_sprite(r,peer,n,vx(a,peer->x),vy(a,peer->y),55+(peer->y-448)*57/392);
            break;
        }
        case 0:if(active&&!roaming()&&active->page!=EXPLORE&&active->page!=CONVERSE&&active->page!=CALL_OUT&&active->page!=WORDS&&active->page!=APPROACH&&active->page!=INVITE&&active->page!=ESCORT)break;hero(r,a,vx(a,a->x),vy(a,a->y),55+(a->y-448)*57/392);break;
        case 1:pedestrian(r,a,&d->people[n],d->tick);break;
        case 2:vehicle(r,a,&d->fleet[n],d->tick,d->night);break;
        case 3:{
            // These fences sit on the near sidewalk, in front of passing vehicles.
            SDL_Rect fence[]={{92,696,440,122},{1134,697,178,124},{1291,569,88,248}};
            // The curbside mesh stays translucent. Keep posts and buildings opaque.
            SDL_SetTextureBlendMode(street,SDL_BLENDMODE_BLEND);
            for(int j=0;j<3;j++){
                SDL_Rect q=fence[j],dest={vx(a,q.x),vy(a,q.y),vx(a,q.x+q.w)-vx(a,q.x),vy(a,q.y+q.h)-vy(a,q.y)};
                SDL_SetTextureAlphaMod(street,j==2?255:123);
                SDL_RenderCopy(r,street,&q,&dest);
                if(j!=2){
                    SDL_SetTextureAlphaMod(street,255);
                    q.h=12;dest.h=10;SDL_RenderCopy(r,street,&q,&dest);
                }
            }
            SDL_SetTextureAlphaMod(street,255);
            SDL_SetTextureBlendMode(street,SDL_BLENDMODE_NONE);
            break;
        }
        case 4: {
            SDL_Rect q={984,767,53,80},dst={vx(a,984),vy(a,767),45,67};
            if(a->x>943&&a->x<1085&&a->y<844)SDL_RenderCopy(r,street,&q,&dst);
            break;
        }
        }
    }
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    if(active)route_wayfinding(a,true);
    if(d->night&&(!active||!(active->p.flags&1))){
        SDL_SetRenderDrawColor(r,8,12,55,d->night*11/10);SDL_RenderFillRect(r,NULL);
    }
    int pulse=abs((int)(d->tick%96)-48);
    lamp(r,vx(a,453),vy(a,491),99,28+pulse/2+d->night/2);
    lamp(r,vx(a,548),vy(a,429),32,50+pulse);
    lamp(r,vx(a,1390),vy(a,247),76,72+d->night);
    lamp(r,vx(a,1525),vy(a,808),89,34+pulse+d->night);
    if(weather&&d->rain){
        SDL_SetRenderDrawColor(r,149,196,246,(Uint8)d->rain);
        for(unsigned i=0;i<115;i++){
            int y=(i*317+d->tick*9)%793;
            int x=(i*89+1320-y/4)%1043;
            SDL_RenderDrawLine(r,x,y,x-2,y+9);
        }
    }
}
static void pointer(int x,int y,Color c){
    for(int j=-8;j<=8;j++)rect(x,y+j,10-abs(j),1,c);
}
static const char *titles[]={"PRODUCER","TRACKS","BAG","MAP","BADGES","SAVE","LOAD","OPTIONS","NEW GAME","QUIT GAME"};
static void icon(int x,int y,int n,Color c){
    const Uint8 marks[][9]={
        {28,62,62,28,0,62,127,127,65},{3,31,31,17,17,23,119,112,0},
        {28,34,127,65,127,73,65,127,0},{17,59,109,73,73,73,91,110,68},
        {28,62,107,119,107,62,28,54,34},{126,83,83,67,127,65,93,65,127},{28,34,65,72,76,65,34,28,0},
        {34,28,127,99,99,127,28,34,0},{8,8,8,127,8,8,8,0,0},{62,34,32,47,47,32,34,62,0}};
    for(int j=0;j<9;j++)for(int i=0;i<7;i++)if(marks[n][j]&(64>>i))rect(x+i*3,y+j*3,3,3,c);
}
static void window_frame(int x,int y,int width,int height){
    panel(x,y+6,width,height,0x170e23);
    panel(x,y,width,height,0x150f20);
    panel(x+3,y+3,width-6,height-6,PAPER);
    panel(x+6,y+6,width-12,height-12,INK);
    panel(x+10,y+10,width-20,height-20,0x211c32);
}
static SDL_Texture *make_menu(SDL_Renderer *r,const Hud *ui,int location){
    const Menu *m=&ui->menu;
    if(!begin(940,576))return NULL;
    window_frame(618,0,320,563);
    panel(641,22,270,57,INK);
    text(663,40,"FLIP",3,PAPER);text(742,40,"WARS",3,GOLD);
    for(int i=0;i<5;i++)rect(845+i*9,62-(i%3+1)*9,5,(i%3+1)*9,0x5be4e9);
    for(int i=0;i<MENU_SIZE;i++){
        bool selected=i==m->row;
        int y=86+42*i;
        if(selected){
            panel(638,y,280,39,GOLD);
            pointer(650,y+20,INK);
        }
        icon(678,y+6,i,selected?INK:0x76dfde);
        text(719,y+10,titles[i],3,selected?INK:PAPER);
    }
    rect(644,507,265,2,0x665475);
    text(654,523,ui->pad?"A  OK      B  BACK":"C  OK      Z  BACK",2,0xffde87);
    if(m->detail&&!(active&&m->row==PRODUCER)){
        window_frame(36,110,546,306);
        text(75,146,titles[m->row],4,GOLD);
        rect(74,196,460,2,0x775c82);
        switch(m->row){
        case PRODUCER:
            text(75,225,"PRODUCER",4,PAPER);
            text(75,284,"LEVEL 12     HYPE 42/42",2,0x89e6e5);
            text(75,341,"HOME BLOCK",2,PAPER);break;
        case TRACKS:
            text(75,229,"CURBSIDE",3,PAPER);
            text(75,286,"ORIGINAL LOOP   92 BPM",2,0x8ae5de);
            text(75,342,ui->music?"STOP PLAYBACK":"PLAY TRACK",3,GOLD);break;
        case BAG:
            text(75,232,"YOUR BAG IS EMPTY",3,PAPER);
            text(75,301,"NO ITEMS COLLECTED",2,0x8ae5de);break;
        case MAP:
            text(75,223,location==DELI?"BODEGA":location==STUDIO?"STUDIO":"CROSSROADS",3,PAPER);
            text(75,282,"RED AWNING    /   BODEGA",2,0x94ede0);
            text(75,323,"EAST GATE     /   STUDIO",2,0x94ede0);
            text(75,363,"CROSS ON WALK",2,GOLD);break;
        case BADGES:
            text(75,230,"BADGE CASE",3,GOLD);
            text(75,292,"BEAT EACH CLUB LEADER",2,PAPER);break;
        case OPTIONS:
            for(int i=0;i<3;i++){
                if(m->choice==i)pointer(73,234+i*47,GOLD);
                text(102,224+i*47,i==2?"MUSIC":i?"WEATHER":"STREET AUDIO",3,PAPER);
                text(449,224+i*47,(i==2?m->mute_score:i?m->no_weather:m->quiet)?"OFF":"ON",3,0x74e6df);
            }
            text(75,366,"LEFT / RIGHT TO CHANGE",2,GOLD);break;
        default:
            text(75,229,m->row==SLOT?(active?"SAVE YOUR STORY":"SAVE YOUR POSITION"):m->row==RESTORE?"LOAD LAST SAVE":m->row==NEW_STORY?"START NEW GAME?":"EXIT TO LAUNCHER",3,PAPER);
            if(m->row==NEW_STORY){
                text(75,267,"UNSAVED PROGRESS WILL BE LOST",2,0xf8a689);
                text(75,297,"OLD SAVE STAYS UNTIL YOU SAVE",2,0x87e5df);
            }else if(m->row!=SLOT)text(75,279,"UNSAVED MOVES WILL BE LOST",2,0xf8a689);
            else text(75,279,active?"OVERWRITES YOUR STORY SLOT":location?"SAVES AT THE ENTRANCE":"OVERWRITES THE CURRENT SLOT",2,0x87e5df);
            pointer(m->choice?288:89,355,GOLD);
            text(121,345,"YES",3,PAPER);text(320,345,"NO",3,PAPER);
            break;
        }
    }
    return finish(r);
}
static int menu_code=-1;
int draw_scene(SDL_Renderer *r,const Actor *a,const Hud *ui,const District *d){
    if(SDL_RenderClear(r))return -1;
    if(!d->room)street_scene(r,a,d,!ui->menu.no_weather);
    else if(active&&d->room>=PLAZA)club_scene(active);
    else if(d->room==HOME||d->room==WAX){
        blit(r,d->room==HOME?apartment:records,0,0,1024,768);
        room_people(d);
    }
    else {
        SDL_Rect src={0,(d->room-1)*768,1024,768};
        if(SDL_RenderCopy(r,rooms,&src,NULL))return -1;
        room_people(d);
        if(d->room==STUDIO)lamp(r,516,128,70,80+abs((int)(d->tick%80)-40));
    }
    if(!active&&blit(r,status,13,13,252,63))return -1;
    if(!d->room&&!ui->menu.active&&(!active||active->page==EXPLORE))
        home_plan(r,a,916,16,1);
    if(ui->music){
        SDL_SetRenderDrawColor(r,255,210,108,255);
        for(int j=0;j<5;j++){
            int high=3+(int[]){3,6,4,7,2}[j]*ui->level/7;
            if(high>21)high=21;
            SDL_Rect bar={274+j*5,67-high,3,high};SDL_RenderFillRect(r,&bar);
        }
    }
    int door=doorway(d,a);
    const char *msg=ui->notice;
    if(!active&&!msg&&door)msg=door<0?"Y  RETURN TO STREET":door==DELI?"Y  ENTER BODEGA":"Y  ENTER STUDIO";
    if(!active&&!msg&&at_console(d))msg=ui->music?"Y  STOP TRACK":"Y  PLAY CURBSIDE";
    if(!active&&!msg&&talk(d,a))msg="A  TALK";
    if(msg&&!ui->menu.active){
        int n=(int)strlen(msg)*12+30;
        if(strcmp(msg,last_message)){
            if(!begin(n,38))return -1;
            panel(0,0,n,38,INK);text(16,12,msg,2,PAPER);
            if(popup)SDL_DestroyTexture(popup);
            popup=finish(r);if(!popup)return -1;
            snprintf(last_message,sizeof last_message,"%s",msg);
        }
        if(blit(r,popup,(1024-n)/2,23,n,38))return -1;
    }
    if(ui->menu.active){
        const Menu *m=&ui->menu;
        int code=m->row+16*m->detail+32*m->choice+16384*m->quiet+128*m->no_weather+32768*m->mute_score+
                 256*ui->music+512*ui->pad+1024*d->room+8192*(active!=NULL);
        if(!menu_panel||menu_code!=code){
            if(menu_panel)SDL_DestroyTexture(menu_panel);
            menu_panel=make_menu(r,ui,d->room);menu_code=code;
        }
        SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(r,9,7,26,85);SDL_RenderFillRect(r,NULL);
        if(!menu_panel||blit(r,menu_panel,47,91,940,576))return -1;
        if(m->detail&&m->row==MAP){
            home_plan(r,a,489,330,1);
        }
    }
    if(ui->exit_progress>25&&ui->exit_progress<90){
        SDL_SetRenderDrawColor(r,255,198,73,255);
        SDL_Rect bar={0,762,(ui->exit_progress-25)*1024/65,6};SDL_RenderFillRect(r,&bar);
    }
    return 0;
}
#include "paint.inc"
void close_art(void){
    game_free();
    SDL_Texture *textures[]={street,producer,status,radar,shade,menu_panel,popup,fleet,locals,turns,depth,rooms,glow,waste_can[0],waste_can[1]};
    for(size_t i=0;i<sizeof textures/sizeof *textures;i++)if(textures[i])SDL_DestroyTexture(textures[i]);
    if(images)SDL_UnloadObject(images);
}
