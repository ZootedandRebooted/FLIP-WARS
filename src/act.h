// SPDX-License-Identifier: GPL-3.0-only
#ifndef ACT_H
#define ACT_H
#include "art.h"
#include "sound.h"
#include "duel.h"
#include "link.h"
enum {TITLE,NAME,LOOK,RIVAL,WORDS,EXPLORE,DESK,CONFIRM,READY,SETTINGS,CREDITS,PROLOGUE,FIGHT,RESULT,PACK,LIBRARY,SHOP,LEARN,CHANGE,PROFILE,JOB,TOUR,MEET,FINALE,MARKET,APPROACH,INVITE,ESCORT,CHAPTER,BADGE_CASE,BADGE_WIN,LINK_ROOM,STORY_MENU};
enum {HOME=3,WAX=4,PLAZA,CLUB};
// Native pixels from crown to soles. Close-ups and wide venues have their own scale.
enum {ROOM_HEIGHT=168,VENUE_HEIGHT=108,VENUE_LEFT=454,VENUE_RIGHT=570,
      RESIDENT_FEET=388,FRONT_ROW=VENUE_HEIGHT+266,
      RESIDENT_ROW=RESIDENT_FEET+VENUE_HEIGHT+8};
bool room_floor(int room,int x,int y);
bool room_scale_test(SDL_Renderer *r);
enum {CITY_W=2560,CITY_TOP=460,CITY_BOTTOM=1480,ROUTE_Y=656};
enum {CLEAN_CUT=1<<9, CONTRACT=1<<10, REACHED=1<<12, FOUND=1<<21};
int detour(int n);
int city_lot(int n,int slot);
int city_door(int n);
int footbridge(int n,int i);
bool city_ground(int n,int x,int y);

typedef struct {
    char area[20],name[20],boss[20],genre[20],medal[16],local[16],story[158];
    int district,level,rig,track,prize;
} Venue;
extern Venue venues[9];
typedef struct {char name[20];int portrait,rig,level;} Finalist;
extern Finalist finalists[4];
typedef struct {char name[21],type[13],hint[39];int counter,stat[6],price;} Machine;
enum { HAIR,CAP,CANS,TONE,JACKET,PANTS,SHOES,BEARD,CHAIN,TEE,HOOD,PACK_COLOR,PARTS };
typedef struct {
    char name[17],rival[17];
    int outfit[PARTS],machine,enemy,chapter,level,hp,xp,cash,rep;
    int room,x,y,dir,ix,iy;
    int kit[4],gear,juice,won,opponent;
    unsigned known,pending;
    int bag[8],bike,riding,job,extra,medals,station,wins,final,flags;
    int resident,rivals,elite,champion,secret;
    int machines,sales;
} Career;
typedef struct Game {
    Link link;
    Career p;
    Actor mentor;
    bool new_medal;
    int page,row,sub,tick,line,next,clock,notice,hold;
    bool saved,silent,quiet,dry,muted;
    int speed,selected,from,fast,spin;
    int fitting[PARTS],return_to,view_pose,prior_rival;
    char toast[100];
    Menu menu;
    Duel match;
    const char *dir;
    const Map *map;
    Actor *a;
    District *d;
    Sound *audio;
} Game;
void arrive(Game *g,int n,int x,int y);
void advice(Game *g);
extern Machine rigs[16];
extern int rigcount;
extern char lines[64][2][192];
bool game_open(Game *g,Actor *a,District *d,const Map *m,Sound *s,const char *path);
bool game_tick(Game *g,unsigned key,unsigned held);
int entrance(Game *g);
void challenge(Game *g,int kind,int id,const char *name,int level,int rig,bool official);
void fight_input(Game *g,unsigned k);
typedef struct {char name[21],desc[80];int price;} Item;
extern Item items[8];extern int stock[3][4],costs[6];
extern char jobs[3][3][90],tiers[6][20];
bool load_items(void);
int library_id(Career *p,int row);
int library_size(Career *p);
void unlock(Game *g,int id);
void reward(Game *g);
void learn_next(Game *g);
bool wardrobe_test(SDL_Renderer *r,const Game *game);
int fitting_options(const Career *p,int row);
void fitting_input(Game *g,unsigned k);
bool system_input(Game *g,unsigned k);
bool interact(Game *g,unsigned k);
const Actor *customer(int room);
bool beside_customer(const District *d);
bool owner_available(void);
void owner_open(const char *path);
bool load_tour(void);
void tour_reward(Game *g);
bool tour_controls(Game *g,unsigned k);
bool visit(Game *g,unsigned k);
void walk_plaza(Game *g,unsigned held);
const char *tour_prompt(Game *g);
void game_draw(SDL_Renderer *r,Game *g);
bool game_art(SDL_Renderer *r);
void game_free(void);
void tell(Game *g,const char *fmt,...);
void page(Game *g,int id);
int step_index(int index,int n,unsigned key);
void say(Game *g,int line,int next);
bool store_game(Game *g);
bool resume_game(Game *g);
bool campaign_test(SDL_Renderer *r,Sound *s,const Map *m,const char *data,int (*cap)(SDL_Renderer*,const char*,const char*));
#endif
