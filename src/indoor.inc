// SPDX-License-Identifier: GPL-3.0-only
// Size people by their visible silhouette. Transparent margins differ between
// the nine walking poses, outfits and crowd sheets. Measure once on load.
static SDL_Rect walks[5][9],artists[16],dancers[16];
static bool trim_cells(SDL_Surface *image,SDL_Rect *cells,int columns){
    SDL_Surface *s=SDL_ConvertSurfaceFormat(image,SDL_PIXELFORMAT_RGBA32,0);
    if(!s)return false;
    const int walking[]={0,460,780,1254};
    const int groups[]={0,313,626,939,1254};
    const int party_rows[]={0,313,630,942,1254};
    for(int j=0;j<columns;j++)for(int i=0;i<columns;i++){
        int x0=columns==3?walking[i]:groups[i];
        int x1=columns==3?walking[i+1]:groups[i+1];
        const int *ys=cells==dancers?party_rows:groups;
        int y0=columns==3?j*418:ys[j],y1=columns==3?y0+418:ys[j+1];
        int left=x1,right=x0-1,top=y1,base=y0-1;
        for(int y=y0;y<y1;y++){
            const Uint8 *row=(const Uint8 *)s->pixels+y*s->pitch;
            for(int x=x0;x<x1;x++)if(row[4*x+3]>=128){
                if(x<left)left=x;
                if(x>right)right=x;
                if(y<top)top=y;
                base=y;
            }
        }
        cells[j*columns+i]=right>=left?(SDL_Rect){left,top,right-left+1,base-top+1}:
                                        (SDL_Rect){x0,y0,x1-x0,y1-y0};
    }
    SDL_FreeSurface(s);return true;
}
static SDL_Texture *people_sheet(SDL_Renderer *r,const char *path,SDL_Rect *cells,int columns){
    SDL_Surface *s=read_image(path);
    if(!s||s->w!=1254||s->h!=1254||!trim_cells(s,cells,columns)){
        SDL_FreeSurface(s);SDL_SetError("Invalid character sheet: %s",path);return NULL;
    }
    SDL_Texture *out=SDL_CreateTextureFromSurface(r,s);
    SDL_FreeSurface(s);
    if(out)SDL_SetTextureScaleMode(out,SDL_ScaleModeNearest);
    return out;
}
static SDL_Rect standing_rect(SDL_Rect src,int x,int feet,int height){
    int width=(src.w*height+src.h/2)/src.h;
    return (SDL_Rect){x-width/2,feet-height,width,height};
}
static void person(SDL_Renderer *r,SDL_Texture *sheet,SDL_Rect src,int x,int feet,int height,bool flip){
    SDL_Rect dest=standing_rect(src,x,feet,height);
    SDL_RenderCopyEx(r,sheet,&src,&dest,0,NULL,flip?SDL_FLIP_HORIZONTAL:SDL_FLIP_NONE);
}
