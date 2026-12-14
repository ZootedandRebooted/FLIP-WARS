// SPDX-License-Identifier: GPL-3.0-only
#ifndef ACT_H
#define ACT_H
#include "art.h"
#include "sound.h"
#include "duel.h"
#include "link.h"
// Crossroads exits follow the posted roads, not the curb beside the tracks.
enum { UPTOWN_X0=968, UPTOWN_X1=1064, UPTOWN_Y=466, WEST_Y0=566, WEST_Y1=800, WEST_X1=620, EAST_X0=1208, EAST_Y0=626, EAST_Y1=681 };
enum {TITLE,NAME,LOOK,RIVAL,WORDS,EXPLORE,DESK,CONFIRM,READY,SETTINGS,CREDITS,PROLOGUE,FIGHT,RESULT,PACK,LIBRARY,SHOP,LEARN,CHANGE,PROFILE,JOB,TOUR,MEET,FINALE,MARKET,APPROACH,INVITE,ESCORT,CHAPTER,BADGE_CASE,BADGE_WIN,LINK_ROOM,STORY_MENU,CONVERSE,CALL_OUT,RECOVERY,COUNTER,SUPPLIES,POUCH,CHECK_IN,SPLICE,TOWN_PLAN,LAB,SEQUENCE,LESSON,PUBLISH_CUT};
enum {HOME=3,WAX=4,PLAZA,CLUB,WEST_MARKET,UPTOWN,PASSAGE};
// Native pixels from crown to soles. Close-ups and wide venues have their own scale.
enum {ROOM_HEIGHT=168,VENUE_HEIGHT=108,VENUE_LEFT=454,VENUE_RIGHT=570,
      RESIDENT_FEET=388,FRONT_ROW=VENUE_HEIGHT+266,
      RESIDENT_ROW=RESIDENT_FEET+VENUE_HEIGHT+8};
bool room_floor(int room,int x,int y);
bool room_scale_test(SDL_Renderer *r);
enum {SIDE_WIDTH=1920,CITY_W=2560,CITY_TOP=460,CITY_BOTTOM=1480,ROUTE_Y=656};
enum {CLEAN_CUT=1<<9, CONTRACT=1<<10, REACHED=1<<12, FOUND=1<<21};
enum {TOWN_TOP=-1120,TOWN_BOTTOM=2520};
typedef struct {int x,y,width,height,kind;} Parcel;
extern const char *const district_labels[6];
int sky_gate(int n);
enum { NORTH_AVE=-171,SOUTH_AVE=2352,QUAY=1537 };
int local_bridge(int n);
int cross_lane(int n,int side,int col);
Parcel parcel(int n,int idx);
bool town_ground(int n,int x,int y);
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
    // Save v3. One sample mask per route and one state per named set.
    unsigned char cuts[8],contests[33],listened;
    Beat songs[4];
    unsigned short lessons;
    unsigned char single,share;
} Career;
enum { SCOUT=8,CLOSER,SIDE_ACT,ENCORE,LAST_DUEL };
enum { LINE_W=15,LINE_H=7,CELL_W=240,CELL_H=192 };
typedef struct {
    const char *name,*scout,*closer,*guest,*sample[2],*pattern,*intro,*outro,*clue;
    const char *path[LINE_H];
} Passage;
extern const Passage passages[8];
bool line_ground(int n,int x,int y);
char line_cell(int n,int col,int row);
static inline int battle_xp(const Duel *d){return d->kind>=SCOUT&&d->kind<=SIDE_ACT?50:110;}
bool lit(const Career *p,int n,char tile);
int line_face(const Career *p,int n,char c);
int encore_count(const Career *p);
int show_level(const Career *p,int n);
static inline int set_number(int kind,int n){
    return kind==LAST_DUEL?32:(kind-SCOUT)*8+n;
}
static inline unsigned char *meeting_state(Career *p,int id){
    return id<56?p->meetings+id:p->contests+(id-56);
}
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
    Beat draft;
    int bank,column,drill;
    bool audition,unpacked;
    // Render-only transient state; never serialized in Career.
    unsigned char lab_wave[48];
    int lab_cue_tick,lab_cue_step,lab_cue_lane,lab_cue_kind;
    int pad_step,pad_flash,pad_delay;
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
bool lab_input(Game *g,unsigned k);
void lab_enter(Game *g);
void lesson_text(Game *g,const char **prompt,int choices[4],int *answer);
void cut_name(char title[24],const char *name,int slot);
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
