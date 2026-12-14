// SPDX-License-Identifier: GPL-3.0-only
// Keep one source per pose family. Only recolor a texture when it is needed
// after a change. Never modify the original sprite sheets or the career file.
#include "pixels.inc"
static SDL_Texture *rider;
static char custom_walk[1200],custom_set[1200];
typedef struct {SDL_Surface *source; SDL_Texture *sprite; int look; bool ready;} Layer;
static Layer streetwear,stagewear,roadwear;
static Layer guests[CROWD];
static int guest_style[CROWD][PARTS];
static int fitted[PARTS]={-1};
static const Color fabric[]={0x342b46,0x2477e3,0xe52b43,0xf4b126};
static const Color complexion[]={0,0x744933,0xb47e5c,0xe6b394};
static const Color complexion_low[]={0,0x2c2026,0x49303a,0x795353};
static const Color complexion_high[]={0,0xc68e68,0xe9b98b,0xf7d5bb};
static Color garment(int part,int value){
    static const Color material[][4]={
        {0,0x394c69,0x732d38,0x776448}, // caps: twill
        {0,0x52585b,0x465467,0xc9bda7}, // headphones: graphite, navy, bone
        {0,0x345574,0x793a48,0x656447}, // jackets
        {0,0x38495b,0x46454a,0xa08b6d}, // denim, charcoal, khaki
        {0,0x536677,0x87404a,0xd5c7af}, // leather and canvas
        {0,0x8493a1,0x824853,0xd0ba97}, // cotton tees
        {0,0x565f6d,0x793e4a,0xb5a083}, // fleece
        {0,0x3e5268,0x6a4149,0x7c6b50}  // bags
    };
    int i=part==CAP?0:part==CANS?1:part==JACKET?2:part==PANTS?3:part==SHOES?4:
          part==TEE?5:part==HOOD?6:part==PACK_COLOR?7:-1;
    return i<0?fabric[value]:material[i][value];
}
static const Color normal_skin[]={0xb56836,0xb46125,0xffc390,0xfbc88e,0xa45a24};
static const Color uniform[]={0xa145b1,0xf02b20,0x788849,0x245be1,0x433b46};
static const Color denim[]={0x43374f,0x394879,0x574336,0x353448,0x5a99d1};
static const Color soles[]={0xb359bf,0xe92a36,0x59693a,0x255fda,0x2348cf};
static void clear_layer(Layer *l){
    SDL_FreeSurface(l->source);SDL_DestroyTexture(l->sprite);*l=(Layer){0};
}
static void clear_guests(void){
    for(int i=0;i<CROWD;i++)if(guests[i].sprite||guests[i].source)clear_layer(&guests[i]);
}
static void release_looks(void){
    clear_guests();
    clear_layer(&streetwear);clear_layer(&stagewear);clear_layer(&roadwear);fitted[0]=-1;
    private_walk=private_perf=NULL;
}
void owner_open(const char *path){
    if(private_walk)return;
    snprintf(custom_walk,sizeof custom_walk,"%s/owner.png",path);
    FILE *f=fopen(custom_walk,"rb");if(!f)return;fclose(f);
    private_walk=people_sheet(rr,custom_walk,walks[4],3);
    snprintf(custom_set,sizeof custom_set,"%s/owner-perform.png",path);
    private_perf=asset(rr,custom_set,1254,1254,NULL);
    if(!private_walk||!private_perf){
        SDL_DestroyTexture(private_walk);SDL_DestroyTexture(private_perf);
        private_walk=private_perf=NULL;
    }
}
bool owner_available(void){return private_walk&&private_perf;}
static int model_id(const Career *p){
    return p->outfit[HAIR]==4&&!owner_available()?1:p->outfit[HAIR];
}
static const char *walk_file(int n){
    return ((const char *[]){"content/alternate.png","content/producer.png","content/fade.png","content/bob.png",custom_walk})[n];
}
static void style_update(const Career *p){
    if(!memcmp(fitted,p->outfit,sizeof fitted))return;
    memcpy(fitted,p->outfit,sizeof fitted);
    streetwear.ready=stagewear.ready=roadwear.ready=false;
}
static SDL_Surface *base_pixels(Layer *l,const char *file,int model){
    if(l->source&&l->look!=model)clear_layer(l);
    if(!l->source){
        SDL_Surface *s=read_image(file);if(!s)return NULL;
        if(s->w==1254&&s->h==1254)l->source=SDL_ConvertSurfaceFormat(s,SDL_PIXELFORMAT_RGBA32,0);
        SDL_FreeSurface(s);l->look=model;
    }
    return l->source;
}
static SDL_Texture *finish_look(Layer *l,SDL_Surface *s){
    if(!l->sprite)l->sprite=SDL_CreateTexture(rr,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,s->w,s->h);
    if(l->sprite&&!SDL_UpdateTexture(l->sprite,NULL,s->pixels,s->pitch)){
        SDL_SetTextureBlendMode(l->sprite,SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(l->sprite,SDL_ScaleModeNearest);l->ready=true;
    }
    SDL_FreeSurface(s);return l->ready?l->sprite:NULL;
}
static int bounded(int v){return v<0?0:v>255?255:v;}
static void shade_rgb(Uint8 *p,Color c,int level){
    for(int j=0;j<3;j++){
        int value=c>>(16-j*8)&255;
        p[j]=(Uint8)bounded(level<=200?value*level/200:value+(255-value)*(level-200)/120);
    }
}
static int lightness(const Uint8 *p){return (3*p[0]+5*p[1]+2*p[2])/10;}
static bool flesh(const Uint8 *p){
    return p[0]>49&&p[0]>p[1]+14&&p[1]>p[2]+6&&p[1]*100>p[0]*29&&p[1]*100<p[0]*87;
}
static void skin_paint(Uint8 *p,int model,int value,bool borrowed){
    int r=borrowed?181:(int[]){179,180,252,246,164}[model];
    if(!value){if(borrowed)shade_rgb(p,normal_skin[model],200*p[0]/r);return;}
    // Match the source pose's lighting to a warm three-stop skin ramp.
    // Avoid clipping bright skin to white or turning dark shadow pixels gray.
    int light=p[0]*200/r;
    Color low=light<200?complexion_low[value]:complexion[value];
    Color high=light<200?complexion[value]:complexion_high[value];
    int weight=light<200?SDL_clamp((light-46)*256/154,0,256):SDL_clamp((light-200)*256/89,0,256);
    for(int i=0;i<3;i++){
        int a=(low>>(16-i*8))&255,b=(high>>(16-i*8))&255;
        p[i]=(Uint8)(a+(b-a)*weight/256);
    }
}
static void color_cloth(Uint8 *p,Color c,int reference){
    int v=lightness(p);
    if(!c||v<19)return;
    // Retain the dark seams, shadows, laces and highlights in the pixel art.
    int level=(v-15)*175/(reference-15);
    if(level>221)level=221+(level-221)/4;
    shade_rgb(p,c,level>282?282:level);
}
static int head_shift(int model,int pose){
    static const int offset[5][3]={{5,3,0},{0,-2,-3},{1,0,-4},{0,-2,-4},{5,0,0}};
    return offset[model][pose];
}
// Coordinates are relative to the visible crown and feet of each individual
// pose. In particular a raised shoe is well above the other shoe's baseline.
static void walk_color(Uint8 *p,int x,int y,int row,int pose,int model,const int *v){
    int ax=abs(x),lum=lightness(p);
    bool side=row==1,front=row==2;
    int head=side?head_shift(model,pose):0;
    if(v[CAP]&&tuck(model,x-head,y,side)){p[3]=0;return;}
    int jaw=(int[]){55,55,55,54,56}[model];
    bool copper=model==2&&(y<(front?26:side?24:31)||(y<36&&p[1]*100<p[0]*56));
    bool face=y<jaw+5&&!copper&&y>18&&abs(x-head)<(side?28:22);
    bool hand=y>65&&y<112&&(side||ax>10);
    // The exposed midriff in the cropped varsity jacket follows skin tone.
    if(model==0&&front&&y>=82&&y<91&&ax<10)hand=true;
    if(flesh(p)&&(face||hand)){
        // Preserve jewelry and the private character's gold frames.
        if(!(p[0]>184&&p[1]>p[0]*64/100&&p[2]<p[1]*42/100))
            skin_paint(p,model,v[TONE],false);
        return;
    }
    if(y<jaw-2||lum<19)return;
    if(hand&&model==4&&p[0]>143&&p[1]>101&&p[2]<90)return;
    // Match the outline of the original backpack, leaving the jacket visible.
    if(row!=2&&model!=4&&y>=59&&y<=98&&(side?x< -13+head:ax<15)&&
       abs(p[0]-p[1])<30&&abs(p[1]-p[2])<38&&lum<123){
        if(v[PACK_COLOR])color_cloth(p,garment(PACK_COLOR,v[PACK_COLOR]),64);
        return;
    }
    if(y<57&&ax<11)return;
    if(model==4&&y<91&&(side?x< -11:!front&&ax<21))return;
    bool white=lum>145;
    int waist=(int[]){87,99,100,96,95}[model];
    int ankle=(int[]){130,131,132,126,130}[model];
    if(side&&pose)ankle=114+(ax<10?11:0);
    if(!side&&pose&&y>110&&white&&ax>5)ankle=114;
    bool trim=model==1&&p[0]>65&&p[0]>p[1]*2&&p[0]>p[2]*2;
    if(trim&&y>108)ankle=y;
    if(y>=ankle){
        if(v[SHOES]&&lum<200)color_cloth(p,garment(SHOES,v[SHOES]),model==4?57:trim?98:103);
        return;
    }
    // The opening of each jacket tracks the tee, including the moving arm.
    if(y<waist+2){
        bool tee=(front&&ax<(model==4?12:9))||(side&&x>=10+head&&x<=19+head);
        if(tee&&(white||(model==4&&lum<100))){
            if(v[TEE])color_cloth(p,garment(TEE,v[TEE]),model==4?45:216);
            return;
        }
        if(model==4&&p[0]>134&&p[1]>92&&p[2]<p[1]*8/10){
            if(v[CHAIN])color_cloth(p,((Color[]){0,0xcbddfb,GOLD,0x71e7f9})[v[CHAIN]],146);
            return;
        }
        if(!front&&model!=4&&y>=61&&y<=96&&(side?x< -15+head:ax<13)&&lum>110)return;
        if(y<waist&&v[JACKET]&&!(white&&lum>202)){
            color_cloth(p,garment(JACKET,v[JACKET]),(int[]){107,101,112,94,46}[model]);
        }
        if(y<waist||white)return;
    }
    if(v[PANTS]||model==2)color_cloth(p,v[PANTS]?garment(PANTS,v[PANTS]):denim[model],(int[]){70,65,56,62,159}[model]);
}
static SDL_Texture *dress_walk(const Career *p,Layer *l){
    if(l->ready)return l->sprite;
    int n=model_id(p);const int *v=p->outfit;
    SDL_Texture *base=((SDL_Texture *[]){flex,producer,fade,bob,private_walk})[n];
    make_palette();
    SDL_Surface *src=base_pixels(l,walk_file(n),n);if(!src)return base;
    SDL_Surface *s=SDL_ConvertSurface(src,src->format,0);if(!s)return base;
    for(int i=0;i<9;i++){
        SDL_Rect frame=walks[n][i];
        for(int y=0;y<frame.h;y++){
            Uint8 *q=(Uint8 *)s->pixels+(y+frame.y)*s->pitch+frame.x*4;
            for(int x=0;x<frame.w;x++,q+=4)if(q[3]>99)
                walk_color(q,(x-frame.w/2)*144/frame.h,y*144/frame.h,i/3,i%3,n,v);
        }
        pixel_cell(s,frame,144);
    }
    SDL_Texture *t=finish_look(l,s);return t?t:base;
}

static SDL_Texture *walk_texture(const Career *p){return dress_walk(p,&streetwear);}
static SDL_Texture *guest_texture(const Career *p,int slot){
    Layer *l=&guests[slot];
    if(memcmp(guest_style[slot],p->outfit,sizeof p->outfit)){
        memcpy(guest_style[slot],p->outfit,sizeof p->outfit);
        l->ready=false;
    }
    if(l->ready)return l->sprite;
    SDL_Texture *sheet=dress_walk(p,l);
    // Keep the rendered sheet. A visitor never edits a look mid-session.
    SDL_FreeSurface(l->source);l->source=NULL;
    return sheet;
}

// Both performance poses use the same pad-playing hands. Curls and Bob borrow
// the animated sleeves, with their own side-profile artwork above the collar.
static SDL_Texture *set_texture(const Career *p){
    Layer *l=&stagewear;if(l->ready)return l->sprite;
    int n=model_id(p);const int *v=p->outfit;
    SDL_Texture *base=n==4?private_perf:performer;
    bool swap=n==2||n==3;
    make_palette();
    SDL_Surface *src=base_pixels(l,n==4?custom_set:"content/perform.png",n==4);
    if(!src)return base;
    SDL_Surface *s=SDL_ConvertSurface(src,src->format,0);if(!s)return base;
    for(int j=0;j<627;j++)for(int i=0;i<1254;i++){
        bool hit=i>=627;
        int x=(i%627)*240/627,y=j*240/627;
        Uint8 *q=(Uint8*)s->pixels+(j+((n!=0&&n!=4)?627:0))*s->pitch+4*i;
        if(q[3]<96)continue;
        bool head=y<101||(x>118&&y<116&&x<164);
        if(v[CAP]&&!swap&&tuck(n,(x-(n==0?127:n==1?122:114))*144/(n==0?298:262),(y-10)*144/(n==0?298:262),true)){q[3]=0;continue;}
        if(swap&&head){q[3]=0;continue;}
        if(head||(n==4&&x<89+(200-y)/4&&y<217)){
            if(n!=4&&y>55&&x>116&&flesh(q))skin_paint(q,n,v[TONE],false);
            if(n==4&&x>132&&flesh(q)&&q[1]<q[0]*63/100)skin_paint(q,n,v[TONE],false);
            continue;
        }
        bool hands=n==4?x>126&&y<201:x>(hit&&y>=171?178:y<164?156:161);
        if(hands&&flesh(q)){skin_paint(q,n,v[TONE],swap);continue;}
        if(n!=0&&n!=4&&x<92&&y>121&&y<216&&q[0]<q[1]+36){
            if(v[PACK_COLOR])color_cloth(q,garment(PACK_COLOR,v[PACK_COLOR]),60);
            continue;
        }
        if(n==0&&q[0]>q[1]&&q[1]>q[2]&&y<205)continue;
        if(n==4&&flesh(q)){skin_paint(q,n,v[TONE],false);continue;}
        bool trim=n==4?y>210:y>199&&x<106&&lightness(q)>161;
        if(trim&&v[TEE])color_cloth(q,garment(TEE,v[TEE]),n==4?44:208);
        else if((v[JACKET]||swap)&&!trim&&lightness(q)<213){
            Color cloth=v[JACKET]?garment(JACKET,v[JACKET]):uniform[n];
            // Follow the shoulder as the hand hits the pads. Keep contours,
            // seams and fabric folds below the contrast panel.
            int arm=x-(hit?126:124),line=y-(hit?149:148)-abs(arm)*2/3;
            bool sleeve=abs(arm)<24&&y>=122&&y<=184&&q[0]>q[1]+36;
            if(sleeve&&n==3){
                if(line<0)cloth=0x198e9e;
                if((line>=0&&line<5)||(line>=8&&line<11))cloth=0xe6ebff;
            }
            if(sleeve&&n==2&&abs(arm)<13&&y>=148&&y<=169){
                if(y==148||y==169||abs(arm)>10||y==155)cloth=0x242431;
                else if(y==152&&abs(arm)<3)cloth=GOLD;
                else cloth=(cloth&0xfefefe)>>1;
            }
            color_cloth(q,cloth,n==4?47:98);
        }
    }
    for(int i=0;i<2;i++)pixel_cell(s,(SDL_Rect){i*627,(n!=0&&n!=4)*627,627,627},192);
    SDL_Texture *t=finish_look(l,s);return t?t:base;
}
static SDL_Texture *bike_texture(const Career *p){
    make_palette();
    Layer *l=&roadwear;if(l->ready)return l->sprite;
    int n=model_id(p);const int *v=p->outfit;
    SDL_Surface *base=base_pixels(l,"content/rider.png",0);if(!base)return rider;
    SDL_Surface *s=SDL_ConvertSurface(base,base->format,0);if(!s)return rider;
    for(int j=0;j<s->h;j++)for(int i=0;i<s->w;i++){
        Uint8 *q=(Uint8*)s->pixels+j*s->pitch+4*i;if(q[3]<100)continue;
        int x=i*480/1254,y=j*480/1254;
        bool side=y<240,wheelie=x>=240;
        if(side){x-=wheelie?326:115;y-=wheelie?22:26;}
        else{x-=wheelie?355:120;y-=258;}
        if(y<0||y>159||abs(x)>57)continue;
        int ax=abs(x);
        bool red=q[0]>60&&q[0]>q[1]*2&&q[0]>q[2]*2;
        bool blue=q[2]>q[0]+8&&q[2]>q[1]+2;
        bool helmet=y<51||(side&&y<57&&x>0);
        bool shoe=side?x>=-24&&x<22&&y>(wheelie?115:127)&&y<(wheelie?139:152):ax>=20&&ax<=40&&y>126;
        bool bag=side?x< -24&&y<92:!wheelie&&ax<18&&y<94;
        bool top=side?(wheelie?(x>=-31&&x<24&&y<=(x< -6?85:x<9?77:67)):
                                (x>=-28&&x<22&&y<91)):y<91;
        if(helmet){
            if(red)color_cloth(q,v[CAP]?garment(CAP,v[CAP]):v[JACKET]?garment(JACKET,v[JACKET]):uniform[n],102);
        }
        else if(flesh(q)&&!red&&(side?x>17:ax>29)&&y<90)skin_paint(q,n,v[TONE],true);
        else if(shoe&&red)color_cloth(q,v[SHOES]?garment(SHOES,v[SHOES]):soles[n],96);
        else if(v[HOOD]&&red&&top&&y<60)color_cloth(q,garment(HOOD,v[HOOD]),98);
        else if(bag&&!red){if(v[PACK_COLOR])color_cloth(q,garment(PACK_COLOR,v[PACK_COLOR]),55);}
        else if(top&&red)color_cloth(q,v[JACKET]?garment(JACKET,v[JACKET]):uniform[n],101);
        else if(top&&v[TEE]&&lightness(q)>175&&ax<15)color_cloth(q,garment(TEE,v[TEE]),204);
        else if(blue&&y>=74&&y<138&&(side?x<23:ax<45)){
            if(v[PANTS]||n!=1)color_cloth(q,v[PANTS]?garment(PANTS,v[PANTS]):denim[n],72);
        }
    }
    for(int i=0;i<4;i++)pixel_cell(s,(SDL_Rect){i%2*627,i/2*627,627,627},192);
    SDL_Texture *t=finish_look(l,s);return t?t:rider;
}
// The tire, fork, plate and hands share one transform. Never paste a
// wheel from a different perspective over the rider.
static void ride(SDL_Renderer *r,int x,int y,int h,int dir,bool lift){
    int pose=dir==UP?2:dir==DOWN?3:lift?1:0;
    SDL_Rect src=(SDL_Rect[]){{62,60,532,520},{690,47,523,543},{169,663,294,553},{774,661,306,554}}[pose];
    SDL_Texture *bike=active?bike_texture(&active->p):rider;
    int w=src.w*h/src.h;
    SDL_Rect dest={x-w/2,y-h,w,h};
    if(lift&&(dir==UP||dir==DOWN)){
        blit(r,shade,x-w/2,y-7,w,11);
        if(dir==UP){
            // Seen from behind, the front assembly is hidden by the rider.
            // Lift the bars and lean into the balance point above the hub.
            SDL_Point pivot={w/2,h-3};
            dest.h=h*111/100;dest.y=y-dest.h+2;pivot.y=dest.h-3;
            SDL_RenderCopyEx(r,bike,&src,&dest,-8,&pivot,SDL_FLIP_NONE);
        }else{
            // The rear tire is narrower in perspective. Its contact patch
            // stays under the raised chassis, including at small map scales.
            int tread=h*14/100;
            SDL_Rect rear={266,988,94,218},ground={x-tread*2/3,y-h*39/100,tread*4/3,h*39/100};
            SDL_RenderCopy(r,bike,&rear,&ground);
            int rise=h*23/100;
            dest.h=h*89/100;dest.y=y-rise-dest.h;
            SDL_Point pivot={w/2,dest.h/3};
            SDL_RenderCopyEx(r,bike,&src,&dest,-10,&pivot,SDL_FLIP_NONE);
        }
        return;
    }
    blit(r,shade,x-w/2,y-10,w,13);
    SDL_RenderCopyEx(r,bike,&src,&dest,0,NULL,dir==LEFT?SDL_FLIP_HORIZONTAL:SDL_FLIP_NONE);
}
