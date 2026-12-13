// SPDX-License-Identifier: GPL-3.0-only
#ifndef ACT_H
#define ACT_H
#include "art.h"
#include "sound.h"
#include "duel.h"
#include "link.h"
enum {TITLE,NAME,LOOK,RIVAL,WORDS,EXPLORE,DESK,CONFIRM,READY,SETTINGS,CREDITS,PROLOGUE,FIGHT,RESULT,PACK,LIBRARY,SHOP,LEARN,CHANGE,PROFILE,JOB,TOUR,MEET,FINALE,MARKET,APPROACH,INVITE,ESCORT,CHAPTER,BADGE_CASE,BADGE_WIN,LINK_ROOM,STORY_MENU,CONVERSE,CALL_OUT,RECOVERY,COUNTER,SUPPLIES,POUCH,CHECK_IN};
enum {HOME=3,WAX=4,PLAZA,CLUB,WEST_MARKET,UPTOWN};
// Native pixels from crown to soles. Close-ups and wide venues have their own scale.
enum {ROOM_HEIGHT=168,VENUE_HEIGHT=108,VENUE_LEFT=454,VENUE_RIGHT=570,
      RESIDENT_FEET=388,FRONT_ROW=VENUE_HEIGHT+266,
      RESIDENT_ROW=RESIDENT_FEET+VENUE_HEIGHT+8};
bool room_floor(int room,int x,int y);
bool room_scale_test(SDL_Renderer *r);
enum {SIDE_WIDTH=1920,CITY_W=2560,CITY_TOP=460,CITY_BOTTOM=1480,ROUTE_Y=656};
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
typedef struct {
    char name[17],rival[17];
    int outfit[PARTS],machine,enemy,chapter,level,hp,xp,cash,rep;
    int room,x,y,dir,ix,iy;
    int kit[4],gear,juice,won,opponent;
    unsigned known,pending;
    int bag[8],bike,riding,job,extra,medals,station,wins,final,flags;
    int resident,rivals,elite,champion,secret;
    int machines,sales;
    // Append only. Version 1 saves end immediately above this line.
    int studio,stocked[7],pass,steps,grace;
    unsigned char meetings[56],visits[8][9],neighbors[32];
} Career;
typedef struct Game {
    Link link;
    Career p;
    Actor mentor;
    bool new_medal;
    int page,row,sub,tick,line,next,clock,notice,hold;
    bool saved,silent,quiet,dry,muted;
    int speed,selected,from,fast,spin;
    int fitting[PARTS],drafts[5][PARTS],return_to,view_pose,prior_rival;
    int online_outfit[PARTS];
    bool online_saved;
    char toast[100];
    const char *speech,*talker;
    int quantity,contact,approach,rare,flip,zone;
    bool unsaved,practice;
    char spoken[192];
    int speaker,distance_left,rest_steps,last_road,road_rig;
    unsigned encounter_seed;
    Menu menu;
    Duel match;
    const char *dir;
    const Map *map;
    Actor *a;
    District *d;
    Sound *audio;
} Game;
Actor city_walker(int n,int slot,int tick);
int city_neighbor(Game *g);
bool side_ground(int x,int y);
bool block_exit(Game *g,unsigned held);
void arrive(Game *g,int n,int x,int y);
void advice(Game *g);
extern const char *road_names[12];
extern Machine rigs[16];
extern int rigcount;
extern char lines[64][2][192];
bool game_open(Game *g,Actor *a,District *d,const Map *m,Sound *s,const char *path);
bool game_tick(Game *g,unsigned key,unsigned held);
int entrance(Game *g);
Producer story_artist(const char *name,int rig,int level,int gear);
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
bool online_look_test(SDL_Renderer *r,const Game *game);
int fitting_options(const Career *p,int row);
void fitting_input(Game *g,unsigned k);
bool system_input(Game *g,unsigned k);
bool by_counter(const District *d);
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
enum {UNMET,INTRODUCED,DECLINED,ACCEPTED,LOST,BEATEN};
enum {JUICE,BOTTLE,RESET_TAPE,SLATE,BATTERIES,PASS,TOKEN,BLANK,GOODS};
extern const Item goods[GOODS];
int *amount(Career *p,int id);
int supply_id(Game *g,int row);
int supply_count(Game *g);
void studio_return(Game *g);
void meet(Game *g,int kind,bool approach);
void speak(Game *g,const char *name,const char *line);
int letters(Game *g);
bool store_game(Game *g);
bool resume_game(Game *g);
bool campaign_test(SDL_Renderer *r,Sound *s,const Map *m,const char *data,int (*cap)(SDL_Renderer*,const char*,const char*));
#endif
