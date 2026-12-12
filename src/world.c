// SPDX-License-Identifier: GPL-3.0-only
#include "world.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

static uint32_t digest(const char *s) {
    uint32_t h=2166136261u;
    for(;*s;s++) h=(h^(unsigned char)*s)*16777619u;
    return h;
}

bool read_map(Map *m,const char *path) {
    FILE *f=fopen(path,"r");
    if(!f) return false;
    Map t={0};
    char buf[COLS+4];
    int starts=0;
    for(int y=0;y<ROWS;y++){
        if(!fgets(buf,sizeof buf,f)) goto bad;
        buf[strcspn(buf,"\r\n")]=0;
        if(strlen(buf)!=COLS || strspn(buf,".#@")!=COLS) goto bad;
        t.id=(t.id^digest(buf))*16777619u;
        for(int x=0;x<COLS;x++) {
            if((y<6||x==0||x==COLS-1||y==ROWS-1) && buf[x]!='#') goto bad;
            if(buf[x]=='@'){
                t.start_x=x*TILE+TILE/2; t.start_y=y*TILE+TILE/2;
                starts++;buf[x]='.';
            }
        }
        memcpy(t.grid[y],buf,COLS+1);
    }
    if(starts!=1||fgetc(f)!=EOF||ferror(f)) goto bad;
    fclose(f);
    *m=t;
    return true;
bad:
    fclose(f);
    return false;
}
bool read_config(Config *c,const char *path) {
    FILE *f=fopen(path,"r");
    if(!f) return false;
    int b[6],ok=fscanf(f," sound=%3d dash=%3d save=%3d load=%3d exit=%3d volume=%3d ",
                       &b[0],&b[1],&b[2],&b[3],&b[4],&b[5])==6 && fgetc(f)==EOF;
    fclose(f);
    if(!ok||b[5]<0||b[5]>100) return false;
    for(int i=0;i<5;i++){
        if(b[i]<0||b[i]>31) return false;
        for(int j=0;j<i;j++) if(b[i]==b[j]) return false;
    }
    *c=(Config){b[0],b[1],b[2],b[3],b[4],b[5]};
    return true;
}
// Anchor at the sole, so a tall sprite can overlap the backdrop.
bool clear_at(const Map *m,int x,int y) {
    if(x<10||y<6||x>=COLS*TILE-10||y>=ROWS*TILE-5) return false;
    for(int j=y-6;j<=y+5;j+=11)
        for(int i=x-10;i<=x+10;i+=10)
            if(m->grid[j/TILE][i/TILE]!='.') return false;
    return true;
}
static int bound(int v,int hi) { return v<0?0:v>hi?hi:v; }
void follow_actor(Actor *a){
    a->cx=bound(a->x-500,ART_W-W);
    a->cy=bound((a->y-545)/7,ART_H-H);
}
void spawn(Actor *a,const Map *m) {
    *a=(Actor){.x=m->start_x,.y=m->start_y,.dir=UP}; follow_actor(a);
}
void move_player(Actor *a,const Map *m,unsigned held) {
    int dx=!!(held&RIGHT)-!!(held&LEFT),dy=!!(held&DOWN)-!!(held&UP);
    if(dx) dy=0;
    if(!dx&&!dy){a->walk=0;return;}
    a->dir=dx?(dx>0?RIGHT:LEFT):(dy>0?DOWN:UP);
    int step=held&RUN?6:4;
    for(int i=0;i<step;i++){
        if(!clear_at(m,a->x+dx,a->y+dy)){a->collisions++;a->walk=0;break;}
        a->x+=dx;a->y+=dy;a->walk=(a->walk+1)%80;
    }
    follow_actor(a);
}
static bool path_for(char out[1024],const char *dir,const char *name) {
    int n=snprintf(out,1024,"%s/%s",dir,name);
    return n>0&&n<1024;
}
bool save_game(const Map *m,const Actor *a,const char *dir) {
    char path[1024],tmp[1024],line[100];
    if(!clear_at(m,a->x,a->y)||!path_for(path,dir,"position.fw")||
       !path_for(tmp,dir,"position.tmp")) return false;
    int n=snprintf(line,sizeof line,"FW01 %08x %d %d %d",m->id,a->x,a->y,a->dir);
    FILE *f=fopen(tmp,"w");
    if(!f) return false;
    bool ok=fprintf(f,"%s %08x\n",line,digest(line))==n+10 && !fflush(f)&&!fsync(fileno(f));
    if(fclose(f)) ok=false;
    if(!ok||rename(tmp,path)){unlink(tmp);return false;}
    int fd=open(dir,O_RDONLY);
    if(fd<0) return false;
    ok=fsync(fd)==0||errno==EINVAL;
    close(fd);
    return ok;
}
bool load_game(const Map *m,Actor *a,const char *dir) {
    char path[1024],line[100],canonical[100],payload[70];
    if(!path_for(path,dir,"position.fw")) return false;
    FILE *f=fopen(path,"r");
    if(!f) return false;
    bool ok=fgets(line,sizeof line,f)&&fgetc(f)==EOF&&!ferror(f);
    fclose(f);
    int x,y,d;
    unsigned id,hash;
    if(!ok||sscanf(line,"FW01 %8x %5d %5d %2d %8x",&id,&x,&y,&d,&hash)!=5 ||
       id!=m->id||!clear_at(m,x,y)||(d!=LEFT&&d!=RIGHT&&d!=UP&&d!=DOWN)) return false;
    snprintf(payload,sizeof payload,"FW01 %08x %d %d %d",id,x,y,d);
    snprintf(canonical,sizeof canonical,"%s %08x\n",payload,digest(payload));
    if(strcmp(canonical,line)) return false;
    *a=(Actor){.x=x,.y=y,.dir=d}; follow_actor(a); return true;
}
