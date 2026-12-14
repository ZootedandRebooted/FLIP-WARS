// SPDX-License-Identifier: GPL-3.0-only
#include "act.h"
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stddef.h>
Machine rigs[16];
int rigcount;
char lines[64][2][192];
static bool book(void){
    FILE *f=fopen("content/machines.tbl","r");if(!f)return false;
    char buf[480];rigcount=0;
    while(fgets(buf,sizeof buf,f)){
        if(rigcount==16)break;
        Machine *p=rigs+rigcount;
        if(sscanf(buf,"%20[^|]|%12[^|]|%38[^|]|%2d|%2d %2d %2d %2d %2d %2d|%5d",
        p->name,p->type,p->hint,&p->counter,p->stat,p->stat+1,p->stat+2,p->stat+3,p->stat+4,p->stat+5,&p->price)!=11||p->price<0)break;
        rigcount++;
    }
    fclose(f);
    if(rigcount<3)return false;
    for(int i=0;i<rigcount;i++)if(rigs[i].counter<0||rigs[i].counter>=rigcount)return false;
    f=fopen("content/opening.tbl","r");if(!f)return false;
    int n=0;
    while(n<64&&fgets(buf,sizeof buf,f)){
        if(sscanf(buf,"%44[^|]|%191[^\n]",lines[n][0],lines[n][1])!=2)break;
        n++;
    }
    fclose(f);return n>=62;
}
int step_index(int index,int n,unsigned key){
    if(n<1)return 0;
    return (index+n+!!(key&(DOWN|RIGHT))-!!(key&(UP|LEFT)))%n;
}
void tell(Game *g,const char *fmt,...){
    va_list args;va_start(args,fmt);vsnprintf(g->toast,sizeof g->toast,fmt,args);va_end(args);
    g->notice=148;
}
void page(Game *g,int id){
    if(id==CHANGE||id==LOOK){
        memcpy(g->fitting,g->p.outfit,sizeof g->fitting);
        // Drafts live for this fitting only. Keep the save file layout intact.
        memset(g->drafts,0,sizeof g->drafts);
        g->prior_rival=g->p.opponent;
        g->return_to=g->page;
        g->view_pose=0;
    }
    g->page=id;g->sub=g->row=g->clock=g->notice=0;
    g->lab_cue_kind=0;
}
void say(Game *g,int line,int next){page(g,WORDS);g->line=line;g->next=next;}
static unsigned check(const Career *p,size_t bytes){
    const unsigned char *c=(const unsigned char *)p;
    unsigned h=2166136261u;
    for(size_t i=0;i<bytes;i++)h=(h^c[i])*16777619u;
    return h;
}
static bool file_name(Game *g,char *tmp,const char *ext){
    return snprintf(tmp,1100,"%s/story.%s",g->dir,ext)<1100;
}
static bool valid(Game *g,Career *p){
    if((p->studio>1&&(!p->bike||p->medals<p->studio-2))||p->grace<0||p->grace>10||p->studio<0||p->studio>9||p->pass<0||p->pass>50||p->steps<0||p->steps>=32||p->cash<0||p->juice<0)return false;
    for(int i=0;i<7;i++)if(p->stocked[i]<0||p->stocked[i]>999)return false;
    if(!memchr(p->name,0,sizeof p->name)||!memchr(p->rival,0,sizeof p->rival))return false;
    if(p->room<0||p->room>PASSAGE||p->station<0||p->station>8||p->medals<0||p->medals>8||p->elite<0||p->elite>4||p->level<1||p->level>100||p->machine< -1||p->machine>=rigcount||
       p->enemy<0||p->enemy>=rigcount||!clear_at(g->map,p->x,p->y))return false;
    for(int i=0;i<4;i++)if(p->kit[i]<0||p->kit[i]>=track_count)return false;
    if(p->riding&&(!p->bike||(p->room&&p->room!=PLAZA&&p->room<WEST_MARKET)))return false;
    if(p->gear>5||((p->bike||p->room>=PLAZA)&&p->machine<0))return false;
    if(p->opponent<0||p->opponent>11||p->gear<0)return false;
    for(int i=0;i<PARTS;i++)if(p->outfit[i]<0||p->outfit[i]>(i?3:4))return false;
    if(p->chapter<0&&(p->chapter!=-1||p->machine>=0||(p->room!=STREET&&p->room!=HOME)))return false;
    if(p->single>4||p->share>1||(p->share&&!p->single))return false;
    for(int i=0;i<4;i++){
        const Beat *b=p->songs+i;
        if(b->bpm&&(b->bpm<76||b->bpm>148||!has_notes(b)))return false;
        if(p->single==i+1&&!b->bpm)return false;
    }
    for(int i=0;i<33;i++)if(p->contests[i]>BEATEN)return false;
    for(int i=0;i<8;i++)if(p->cuts[i]>3&&p->cuts[i]!=7)return false;
    if(p->room==PASSAGE)return p->bike&&p->station<p->medals&&line_ground(p->station,p->ix,p->iy);
    if(p->room>=WEST_MARKET)return p->bike&&side_ground(p->ix,p->iy);
    if(p->room==PLAZA&&(p->flags&(REACHED<<p->station)))return p->station<8&&town_ground(p->station,p->ix,p->iy);
    return !p->room||(p->ix>0&&p->ix<1024&&p->iy>=226&&p->iy<=744);
}
static bool read_slot(Game *g,Career *p,bool migrate){
    char path[1100];if(!file_name(g,path,"fw"))return false;
    FILE *f=fopen(path,"rb");if(!f)return false;
    unsigned header[3]={0};memset(p,0,sizeof *p);
    bool ok=fread(header,sizeof header,1,f)==1&&header[1]==g->map->id;
    bool old=header[0]==0x46570301;
    bool v2=header[0]==0x46570302;
    size_t size=old?offsetof(Career,studio):v2?offsetof(Career,cuts):sizeof *p;
    ok=ok&&(old||v2||header[0]==0x46570303)&&fread(p,size,1,f)==1&&
        header[2]==check(p,size)&&fgetc(f)==EOF&&valid(g,p);
    if(ok&&migrate&&(old||v2)&&(p->champion||p->elite||(p->room==CLUB&&p->station==8)))p->flags|=REACHED<<8;
    if(ok&&old&&migrate){
        if(p->machine>=0)p->hp=story_artist(p->name,p->machine,p->level,p->gear).max;
        for(int n=0;n<8;n++){
            if(p->resident&(1<<n))p->meetings[8+n]=BEATEN;
            if(p->medals>n)p->meetings[16+n]=BEATEN;
            if(p->rivals&(1<<n))p->meetings[24+n]=BEATEN;
        }
        if(p->secret)p->meetings[40]=BEATEN;
        if(p->flags&CLEAN_CUT)p->meetings[54]=BEATEN;
    }
    fclose(f);return ok;
}
static bool fetch(Game *g,Career *p){return read_slot(g,p,true);}
// Read a cosmetic snapshot even on a cold launch, without continuing the
// career. A valid zero is Puffs. Use the starter only if the slot is absent.
static void enter_online(Game *g,bool muted){
    Career saved;
    g->online_saved=read_slot(g,&saved,false);
    if(g->online_saved)memcpy(g->online_outfit,saved.outfit,sizeof saved.outfit);
    else{
        memset(g->online_outfit,0,sizeof g->online_outfit);
        g->online_outfit[HAIR]=1;
    }
    link_begin(&g->link,muted);
    if(g->online_saved&&saved.single&&saved.share)g->link.own_cut=saved.songs[saved.single-1];
    page(g,LINK_ROOM);
}
bool store_game(Game *g){
    char tmp[1100],path[1100];Career *p=&g->p;
    p->grace=g->rest_steps;p->x=g->a->x;p->y=g->a->y;p->dir=g->a->dir;p->room=g->d->room;
    p->ix=g->d->inside.x;p->iy=g->d->inside.y;
    if(!valid(g,p)||!file_name(g,tmp,"tmp")||!file_name(g,path,"fw"))return false;
    // Back up each legacy format exactly once before the first new save.
    char backup[1100];
    if(!access(path,F_OK)){
        FILE *old=fopen(path,"rb");if(!old)return false;
        unsigned tag=0;bool legacy=fread(&tag,sizeof tag,1,old)==1&&(tag==0x46570301||tag==0x46570302);
        fclose(old);
        if(!file_name(g,backup,tag==0x46570301?"082":"084"))return false;
        if(legacy&&access(backup,F_OK)){
            Career prior;
            if(read_slot(g,&prior,false)){
                FILE *copy=fopen(tmp,"wb");if(!copy)return false;
                size_t n=tag==0x46570301?offsetof(Career,studio):offsetof(Career,cuts);
                unsigned h[]={tag,g->map->id,check(&prior,n)};
                bool copied=fwrite(h,sizeof h,1,copy)==1&&fwrite(&prior,n,1,copy)==1&&!fflush(copy)&&!fsync(fileno(copy));
                if(fclose(copy)||!copied||rename(tmp,backup)){unlink(tmp);return false;}
            }
        }
    }
    FILE *f=fopen(tmp,"wb");if(!f)return false;
    unsigned header[]={0x46570303,g->map->id,check(p,sizeof *p)};
    bool ok=fwrite(header,sizeof header,1,f)==1&&fwrite(p,sizeof *p,1,f)==1&&!fflush(f)&&!fsync(fileno(f));
    if(fclose(f)||!ok||rename(tmp,path)){unlink(tmp);return false;}
    g->saved=true;return true;
}
// Test the space under the shoes. Keep the wider parts of the room walkable
// while reserving the bed, couch, sloped record bins and the people in aisles.
bool room_floor(int room,int x,int y){
    if(room==STREET||room>=PLAZA)return true;
    if(y<402||y>744||x<61||x>963)return false;
    const Actor *c=customer(room);
    if(c&&abs(x-c->x)<86&&abs(y-c->y)<123)return false;
    if(room==HOME){
        if(x<330&&y<516)return false;
        if(x>812&&y<623)return false;
        return y<=698||abs(x-512)<=53;
    }
    if(room==WAX){
        int edge=331-(y-402)*36/100;
        return x>=edge&&x<=1024-edge;
    }
    if(room==STUDIO){
        if(y<484&&(x<258||x>659))return false;
        if(y<510&&abs(x-752)<91)return false;
        if(y<528&&(x<141||x>888))return false;
    }
    int margin=168-(y-402);
    return x>=margin&&x<=1024-margin;
}
static void fit_saved_room(Game *g){
    District *d=g->d;Actor *a=&d->inside;
    if(d->room==CLUB){
        bool gate=g->p.station<8&&!(g->p.resident&(1<<g->p.station));
        int limit=gate?RESIDENT_ROW:FRONT_ROW;
        if(a->y<limit)a->y=limit;
        if(a->y>705)a->y=705;
        if(a->x<VENUE_LEFT||a->x>VENUE_RIGHT)a->x=512;
    }else if(!room_floor(d->room,a->x,a->y)){
        // Project legacy positions onto nearby open floor without editing the save.
        int best=1024*1024+768*768,x=a->x,y=a->y;
        for(int row=402;row<=744;row++)for(int col=61;col<=963;col++){
            int cost=(row-y)*(row-y)+(col-x)*(col-x);
            if(cost<best&&room_floor(d->room,col,row)){
                best=cost;a->x=col;a->y=row;
            }
        }
    }
}
bool resume_game(Game *g){
    Career p;if(!fetch(g,&p))return false;
    if(p.level==100)p.xp=100;
    if(p.machine>=0)p.machines|=1<<p.machine;
    if(p.machine>=0){
        int max=story_artist(p.name,p.machine,p.level,p.gear).max;
        if(p.hp<=0||p.hp>max)p.hp=max;
    }
    g->unpacked=false;g->unsaved=false;g->spin=0;g->match=(Duel){0};g->new_medal=false;g->rest_steps=p.grace;
    g->p=p;*g->a=(Actor){.x=p.x,.y=p.y,.dir=p.dir};
    follow_actor(g->a);
    switch_room(g->d,p.room);g->d->inside.x=p.ix;g->d->inside.y=p.iy;
    fit_saved_room(g);
    if(p.room==PLAZA&&!(p.flags&(REACHED<<p.station)))arrive(g,p.station,p.station==8?0:city_door(p.station),ROUTE_Y);
    page(g,EXPLORE);g->menu=(Menu){.quiet=g->quiet,.no_weather=g->dry,.mute_score=g->muted};return true;
}
static void fresh(Game *g){
    g->p=(Career){.name="",.rival="KILO",.level=1,.machine=-1,.opponent=9,.cash=60,.hp=35,.known=15,.kit={0,1,2,3},.juice=3,.stocked={[BLANK-1]=2}};
}
static bool music(Game *g){return g->audio&&g->audio->device&&g->audio->playing;}
static void play(Game *g,bool on){if(g->audio&&music(g)!=on)toggle_sound(g->audio);}
static void introduction(Game *g){
    int origin=g->page;
    page(g,PROLOGUE);
    g->next=origin;
}
#include "encounters.inc"
static void new_story(Game *g){
    // Only commit to a new session after the player advances the opening.
    District first;
    if(!open_district(&first,"content/people.tbl")){
        tell(g,"CANNOT OPEN CROSSROADS / B  BACK");return;
    }
    first.traffic_seed=g->d->traffic_seed;
    *g->d=first;
    reset_trip(g);g->last_road=-1;
    g->unsaved=false;g->practice=false;
    g->tick=0;g->new_medal=false;g->mentor=(Actor){0};
    g->from=g->line=g->next=g->fast=g->selected=0;
    fresh(g);
    spawn(g->a,g->map);
    g->p.chapter=-1;g->p.outfit[0]=1;
    g->a->x=508;g->a->y=906;g->a->dir=RIGHT;follow_actor(g->a);
    g->unpacked=false;switch_room(g->d,HOME);g->d->inside.y=529;g->d->inside.dir=DOWN;
    g->menu=(Menu){.quiet=g->quiet,.no_weather=g->dry,.mute_score=g->muted};
    g->match=(Duel){0};g->spin=g->hold=0;
    page(g,EXPLORE);
    title_music(g->audio,false);
}
bool game_open(Game *g,Actor *a,District *d,const Map *m,Sound *s,const char *path){
    *g=(Game){.a=a,.map=m,.d=d,.dir=path,.audio=s,.quiet=true,.menu={.quiet=true}};
    if(!book()||!load_tracks()||!load_items()||!load_tour())return false;
    g->encounter_seed=(unsigned)SDL_GetPerformanceCounter();g->last_road=-1;reset_trip(g);
    owner_open(path);
    Career p;g->saved=fetch(g,&p);fresh(g);
    page(g,TITLE);
    title_music(g->audio,true);return true;
}
static void keyboard_input(Game *g,unsigned k){
    char *name=g->page==NAME?g->p.name:g->p.rival;
    int col=g->row%10,row=g->row/10;
    g->row=10*step_index(row,4,k&(UP|DOWN))+step_index(col,10,k&(LEFT|RIGHT));
    size_t n=strlen(name);
    if((k&EXIT)||((k&PLAY)&&g->row>=38)){
        if(!n){tell(g,"ENTER A NAME FIRST");return;}
        if(g->page==NAME)page(g,LOOK);
        else{g->p.chapter=1;say(g,4,READY);}
    }else if((k&RUN)||((k&PLAY)&&g->row==36)){
        if(n){name[n-1]=0;g->sub=1;}else if(g->page==NAME)say(g,3,NAME);else page(g,DESK);
    }else if(k&PLAY){
        if(!g->sub||g->row==37){n=0;name[0]=0;g->sub=1;}
        if(n<16&&g->row<36){name[n]="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"[g->row];name[n+1]=0;}
    }
}
static void choose(Game *g){
    g->p.machine=g->row;g->p.machines=1<<g->row;g->p.enemy=rigs[g->row].counter;
    g->p.hp=story_artist(g->p.name,g->row,1,0).max;
    if(g->p.chapter==-2){say(g,12,RIVAL);return;}
    g->p.chapter=1;
    say(g,4,READY);
}
int entrance(Game *g){
    Actor *a=g->a;
    if(!g->d->room){
        if(a->dir==LEFT&&a->y>=875&&a->x<=367)return HOME;
        if(a->dir==UP&&a->y<527&&a->x>=939&&a->x<=1112)return WAX;
    }
    int door=g->d->room>=PLAZA?0:doorway(g->d,a);
    if(door<0)return g->d->inside.dir==DOWN?door:0;
    return a->dir==(door==DELI?UP:RIGHT)?door:0;
}
static int toward(int x,int to){
    return x<to-4?x+4:x>to+4?x-4:to;
}
static void meeting(Game *g,unsigned k){
    Actor *a=g->a,*v=&g->mentor;
    if(g->page==APPROACH){
        v->x=toward(v->x,a->x+76);
        v->y=toward(v->y,a->y);
        if(v->x==a->x+76&&v->y==a->y){page(g,INVITE);g->line=1;}
    }else if(g->page==INVITE){
        if(k&PLAY){if(g->line==1){g->line=2;g->clock=0;}else{page(g,ESCORT);v->dir=RIGHT;}}
    }else{
        if(a->y!=904){a->dir=a->y<904?DOWN:UP;a->y=toward(a->y,904);v->y=a->y;}
        else{
            a->dir=RIGHT;v->x=toward(v->x,1056);a->x=toward(a->x,960);
        }
        a->walk=(a->walk+4)%80;follow_actor(a);
        if(a->x==960){
            a->walk=0;g->p.chapter=-2;switch_room(g->d,STUDIO);
            g->d->inside.y=495;say(g,3,NAME);
        }
    }
}
static void explore(Game *g,unsigned k,unsigned held){
    District *d=g->d;Career *p=&g->p;
    int door=entrance(g);
    int act=NOTHING;
    if(!g->menu.active&&(k&PLAY)&&!d->room&&talk(d,g->a)){conversation(g);return;}
    if(visit(g,k)||interact(g,k))return;
    if(!g->menu.active&&door&&((k&PLAY)||(p->chapter==-1&&d->room==HOME&&d->inside.y>=716&&(held&DOWN)))){
        p->riding=0;g->unpacked=false;
        switch_room(d,door>0?door:STREET);
        if(door==STUDIO&&p->machine<0)say(g,3,DESK);
        if(door<0&&p->machine<0&&p->chapter>=0)tell(g,"FOLLOW THE LOWER WALK RIGHT TO THE STUDIO");
        return;
    }
    if(!g->menu.active&&(k&PLAY)&&d->inside.dir==UP&&d->room==HOME&&d->inside.y<460&&abs(d->inside.x-438)<148){
        if(p->machine<0)say(g,0,EXPLORE);
        else lab_enter(g);
        return;
    }
    if(!g->menu.active&&(k&PLAY)&&at_console(d)&&p->machine<0){page(g,DESK);return;}
    bool before=g->menu.active;
    act=decide(&g->menu,before?k:k&EXIT,d,g->a);
    g->dry=g->menu.no_weather;g->quiet=g->menu.quiet;g->muted=g->menu.mute_score;
    if(act==BEGIN_STORY){introduction(g);return;}
    if(act==LEAVE){g->silent=true;return;}
    if(act==WRITE_SLOT)tell(g,store_game(g)?"STORY SAVED":"SAVE FAILED");
    if(act==READ_SLOT){
        bool ok=resume_game(g);
        if(!ok&&load_game(g->map,g->a,g->dir)){switch_room(d,STREET);ok=true;}
        tell(g,ok?"SAVE LOADED":"NO SAVE FOUND");
    }
    if(act==TOGGLE)play(g,!music(g));
    if(act==CHAT){conversation(g);return;}
    if((held&EXIT)&&g->menu.active){
        if(++g->hold==90){g->menu.row=QUIT;g->menu.detail=true;g->menu.choice=1;}
    }else g->hold=0;
    if(before||g->menu.active)return;
    if(k&RUN)g->notice=0;
    if(d->room>=PLAZA){walk_plaza(g,held);return;}
    Actor b=d->inside;
    district_walk(d,g->a,g->map,held);
    if(p->chapter==-1&&!d->room&&(g->a->x>=774||g->a->y<=848)){
        g->a->dir=RIGHT;g->a->walk=0;
        g->mentor=(Actor){.x=1034,.y=904,.dir=LEFT};
        page(g,APPROACH);return;
    }
    if(block_exit(g,held))return;
    if(p->riding&&!d->room){
        district_walk(d,g->a,g->map,held);
        if(block_exit(g,held))return;
        if(!(held&RUN))district_walk(d,g->a,g->map,held);
        if(block_exit(g,held))return;
        g->spin=!!((held&RUN)&&(held&15));
    }
    if(!room_floor(d->room,d->inside.x,d->inside.y)){
        b.dir=d->inside.dir;b.walk=0;d->inside=b;
    }
}
static void sync_music(Game *g){
    int mode=NO_MUSIC;
    if(g->page==LINK_ROOM){
        int step=g->link.step;
        if(step==LINK_CITY)mode=STORY_MUSIC;
        else if(step>=LINK_PICK&&step<=LINK_END)mode=BATTLE_MUSIC;
    }else if(g->page==FIGHT||g->page==READY||g->page==RESULT)mode=BATTLE_MUSIC;
    else if(g->page!=TITLE&&g->page!=STORY_MENU&&g->page!=SETTINGS&&g->page!=CREDITS&&
           (g->page!=PROLOGUE||g->next==EXPLORE))mode=STORY_MUSIC;
    if(g->page==LAB||g->page==LESSON||g->page==PUBLISH_CUT)mode=NO_MUSIC;
    if(g->page==SEQUENCE)mode=g->audition?LAB_MUSIC:NO_MUSIC;
    if(mode==BATTLE_MUSIC&&!g->muted&&g->page!=READY&&g->audio){
        Duel *d=g->page==LINK_ROOM?&g->link.duel:&g->match;
        int seat=g->page==LINK_ROOM?!g->link.seat:1;
        producer_set(g->audio,d->venue,d->kind,d->id,d->side[seat].name);
    }
    soundtrack(g->audio,g->muted&&mode!=LAB_MUSIC?NO_MUSIC:mode);
}
int letters(Game *g){
    int elapsed=g->clock-(g->page==MEET&&g->approach?24:0);
    return elapsed<0?0:elapsed>192?768:elapsed*(g->speed==2?5:g->speed==1?3:2);
}
bool game_tick(Game *g,unsigned k,unsigned held){
    bool pause=g->page==CONVERSE||g->page==WORDS||g->page==MEET||g->page==CALL_OUT||g->page==CHECK_IN||g->page==COUNTER;
    if(!pause)g->tick++;
    g->clock++;if(g->notice)g->notice--;
    if(!pause)district_step(g->d,g->a);
    if(g->page==WORDS||g->page==CONVERSE||g->page==INVITE||g->page==MEET||g->page==CALL_OUT){
        const char *text=g->page==WORDS||g->page==INVITE?lines[g->line][1]:g->speech;
        if(g->page==WORDS&&g->line==4){
            snprintf(g->spoken,sizeof g->spoken,"%s takes the %s. %s against your %s. Ready for the first round?",
                     g->p.rival,rigs[g->p.enemy].name,rigs[g->p.enemy].type,rigs[g->p.machine].type);
            text=g->spoken;
        }
        if(g->page==MEET&&g->approach&&g->clock<24)return false;
        if((k&PLAY)&&text&&letters(g)<(int)strlen(text)){g->clock=240;return false;}
    }
    if(g->page==LINK_ROOM){link_tick(g,k,held);sync_music(g);return false;}
    if(!lab_input(g,k)&&!tour_controls(g,k)&&!system_input(g,k))switch(g->page){
    case TITLE:
        g->row=step_index(g->row,5,k);
        if(k&(PLAY|EXIT)){
            switch(g->row){
            case 0:page(g,STORY_MENU);break;
            case 1:enter_online(g,!music(g));break;
            case 2:page(g,SETTINGS);break;
            case 3:page(g,CREDITS);break;
            case 4:return true;
            }
        }break;
    case STORY_MENU:
        g->row=step_index(g->row,3,k);
        if(k&RUN)page(g,TITLE);
        else if(k&(PLAY|EXIT)){
            switch(g->row){
            case 0:introduction(g);break;
            case 1:
                if(resume_game(g))title_music(g->audio,false);
                else if(load_game(g->map,g->a,g->dir)){
                    fresh(g);strcpy(g->p.name,"PRODUCER");g->p.outfit[0]=1;page(g,EXPLORE);title_music(g->audio,false);
                    tell(g,"POSITION LOADED / FIND VEE AT THE EAST STUDIO");
                }else tell(g,"NO SAVE YET / CHOOSE NEW GAME");
                break;
            case 2:page(g,TITLE);break;
            }
        }break;
    case PROLOGUE:
        if(k&RUN)page(g,g->next);
        else if(k&(PLAY|EXIT))new_story(g);
        break;
    case SETTINGS:
        g->row=step_index(g->row,4,k&(UP|DOWN));
        if(k&(LEFT|RIGHT|PLAY)){
            if(!g->row)play(g,!music(g));
            if(g->row==1)g->menu.quiet=g->quiet=!g->quiet;
            if(g->row==2)g->menu.no_weather=g->dry=!g->dry;
            if(g->row==3)g->speed=step_index(g->speed,3,k&LEFT?LEFT:RIGHT);
        }
        if(k&RUN)page(g,TITLE);
        break;
    case CREDITS:if(k&(PLAY|RUN))page(g,TITLE);break;
    case NAME:case RIVAL:keyboard_input(g,k);break;
    case LOOK: fitting_input(g,k);break;
    case WORDS:
        if(k&PLAY){
            if(g->line==6){g->line++;g->clock=0;}
            else if(g->next==LEARN)learn_next(g);
            else page(g,g->next);
        }break;
    case APPROACH:case INVITE:case ESCORT:meeting(g,k);break;
    case EXPLORE:{
        int room=g->d->room;Actor before=room?g->d->inside:*g->a;
        explore(g,k,held);
        road_encounter(g,&before,room);break;
    }
    case RECOVERY:
        if((k&PLAY)&&g->clock>=24)page(g,EXPLORE);
        break;
    case CONVERSE:
        if(k&(PLAY|RUN))page(g,EXPLORE);
        break;
    case CALL_OUT:
        if((k&PLAY)||g->clock>146)street_challenge(g);
        break;
    case DESK:
        g->row=step_index(g->row,3,k);
        if(k&RUN)page(g,g->p.chapter==-2?LOOK:EXPLORE);
        if(k&PLAY)g->page=CONFIRM;
        break;
    case CONFIRM:
        if(k&RUN)g->page=DESK;
        if(k&PLAY)choose(g);
        break;
    case READY:challenge(g,0,0,g->p.rival,1,g->p.enemy,true);break;
    case FIGHT:fight_input(g,k);break;
    case RESULT:
        if(k&PLAY){
            if(g->unsaved&&!store_game(g))break;
            g->unsaved=false;
            if(g->match.result<0){g->match=(Duel){0};page(g,RECOVERY);}
            else if(g->practice)page(g,EXPLORE);
            else if(g->match.kind==4&&g->match.result==1&&g->p.elite==4){g->p.champion=1;page(g,FINALE);}
            else if(g->match.kind==6&&g->p.station==6&&g->match.result==1)say(g,58,LEARN);
            else if(g->new_medal){g->new_medal=false;page(g,BADGE_WIN);}
            else if(!g->p.won&&g->match.result!=2)page(g,READY);
            else if(g->p.won==1&&!g->match.kind&&!g->p.bike)say(g,5,EXPLORE);
            else learn_next(g);
        }
        break;
    }
    Ambience b=levels(g->d,g->a);
    if(g->d->room==PLAZA){
        int x=g->d->inside.x,y=g->d->inside.y;
        b.train=y<705?28:0;b.crowd=y>1110?44:20;
        b.studio=(abs(x-city_door(g->p.station))<265&&y<732)?56:10;
    }
    if(g->d->room==CLUB)b.studio=80;
    if(g->quiet||g->page!=EXPLORE)b=(Ambience){0};
    if(g->dry)b.rain=0;
    sync_music(g);
    b.studio=0;
    if(g->audio)set_ambience(g->audio,b);
    return g->silent;
}
