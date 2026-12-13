// SPDX-License-Identifier: GPL-3.0-only
// The EmulationStation reel uses the game's renderer, no save data or audio.
#include "art.c"
#include <assert.h>
#include <math.h>

enum { STREET_SHOT, RIDE_SHOT, CLUB_SHOT, SET_SHOT, SHOTS };
enum { FPS=30, WIPE=12, LOOP=14*FPS, WIDTH=1024, HEIGHT=768, REEL_TOP=8, FOOT=88 };
static const int length[SHOTS]={3*FPS,3*FPS,3*FPS,5*FPS};
static const double circle=6.283185307179586;
static double ease(double u){
    return u<=0?0:u>=1?1:u*u*(3-2*u);
}
static int nearest(double x){return (int)lround(x);}

static void reel_border(int frame,int scene){
    const char *places[]={"CROSSROADS","RAIL YARD","CROWN ROOM","BEAT BATTLE"};
    box(0,0,WIDTH,REEL_TOP+FOOT,INK);
    box(0,1,WIDTH,4,GOLD);
    box(0,REEL_TOP,WIDTH,4,MINT);
    box(0,REEL_TOP+6,WIDTH,FOOT-12,0x201c34);
    for(int j=0;j<12;j++){
        double beat=frame*circle/FPS;
        int h=nearest(26+13*cos(2*beat-.81*j)+9*sin(beat+1.4*j));
        int x=61+j*14;
        for(int y=0;y<h;y+=6){
            Color c=y<26?MINT:y<38?GOLD:HOT;
            box(x,REEL_TOP+62-y,10,4,c);
            box(WIDTH-10-x,REEL_TOP+62-y,10,4,c);
        }
    }
    print_at(515-(int)strlen(places[scene])*18,REEL_TOP+23,6,PAPER,"%s",places[scene]);
    for(int i=0;i<SHOTS;i++)box(281+118*i,REEL_TOP+77,108,5,scene==i?GOLD:0x584469);
}

// At two steps per second each foot travels 40 world pixels in 15 frames.
static int walk_distance(Actor *a,int frame,int steps){
    int distance=frame>=steps*15?steps*40:frame*40/15;
    a->walk=frame>=steps*15?0:distance%80;
    return distance;
}
static void crossroads(Game *g,int f){
    Actor *a=g->a;
    int distance=walk_distance(a,f,5);
    a->x=766+distance;a->y=895;a->dir=f<84?RIGHT:UP;
    assert(clear_at(g->map,a->x,a->y));
    follow_actor(a);
    // Let the producer move into the middle of the shot as the camera follows.
    a->cx=302+distance/2;
    district_step(g->d,a);
    for(int i=0;i<CARS;i++)if(g->d->fleet[i].on)
        for(int j=0;j<i;j++)if(g->d->fleet[j].on)
            assert(!cars_overlap(g->d->fleet+i,g->d->fleet+j));
    street_scene(rr,a,g->d,true);
}

// The rear wheel is the pivot. Register the two original rider poses at that
// axle, cancelling the angle already drawn into the raised-wheel frame.
static void rider_pass(Game *g,int x,int y,int distance,int f){
    double lift=ease((f-18)/16.)*(1-ease((f-53)/19.));
    double pitch=lift*(26+1.3*sin(circle*(f-32)/30.));
    bool up=lift>.6;
    SDL_Rect src=up?(SDL_Rect){690,47,523,543}:(SDL_Rect){62,60,532,520};
    SDL_Point pivot=up?(SDL_Point){38,129}:(SDL_Point){29,124};
    int ax=x-49,ay=y-25;
    SDL_Rect dest={ax-pivot.x,ay-pivot.y,nearest(src.w*.294),nearest(src.h*.294)};
    blit(rr,shade,ax-31,y-8,156-nearest(46*lift),14);
    SDL_RenderCopyEx(rr,bike_texture(&g->p),&src,&dest,(up?24.5:0)-pitch,&pivot,SDL_FLIP_NONE);
    // Two short spoke highlights revolve with distance, including while braking.
    for(int wheel=0;wheel<2;wheel++){
        double angle=pitch*circle/360.;
        int cx=ax+nearest(wheel*98*cos(angle)),cy=ay-nearest(wheel*98*sin(angle));
        for(int i=0;i<2;i++){
            double spoke=distance/25.+i*circle/2;
            fill(cx+nearest(15*cos(spoke))-1,cy+nearest(15*sin(spoke))-1,3,3,PAPER,157);
        }
    }
}
static void rail_yard(Game *g,int f){
    Actor *a=&g->d->inside;
    // Coast for two seconds, then brake to a stop under the club sign.
    int brake=f<60?0:f>90?30:f-60;
    int distance=f<60?f*10:600+brake*10-nearest(brake*brake/6.);
    a->x=city_door(0)-750+distance;a->dir=RIGHT;
    assert(city_ground(0,a->x,a->y));
    int x=322+nearest(190*ease(f/90.)),y=515;
    box(0,0,1024,768,0x18344d);
    int ox=x-a->x,oy=y-a->y;
    for(int j=0;j<7;j++)for(int i=0;i<12;i++){
        int l=i*96+(ox+f+j*47)%96;
        box(l,oy+880+j*23,37,3,0x346683);
    }
    avenue(g,0,ox,oy);
    rider_pass(g,x,y,distance,f);
}

static void crown_room(Game *g,int f){
    Actor *a=&g->d->inside;
    a->y=628-walk_distance(a,f,6);
    assert(a->y>=FRONT_ROW);
    scenery(0,768);
    double beat=circle*f/15.;
    // Chase the beat down the floor. Keep the open center aisle readable.
    for(int row=0;row<8;row++)for(int col=0;col<12;col++){
        int phase=(f+90-row*3-abs(col*2-11))%30;
        if(phase<12)fill(139+col*62,234+row*55,59,52,
                          ((col+row)%2)?0xf743bd:0x5089fa,56-phase*4);
    }
    // Paired spotlights swing across the outside of the aisle.
    for(int side=-1;side<=1;side+=2){
        int source=512+side*315;
        int target=512+side*nearest(267+122*sin(beat/4.));
        for(int y=23;y<694;y+=6){
            int x=source+(target-source)*(y-23)/671;
            fill(x-y/7,y,6+2*(y/7),6,side<0?MINT:0xf698ff,12+(694-y)/26);
        }
        lamp(rr,target,680,114,nearest(89+42*cos(beat)));
        lamp(rr,source,28,41,190);
    }
    SDL_RenderSetClipRect(rr,&(SDL_Rect){0,0,1024,153});
    person(rr,cast,artists[0],512,183+nearest(4*cos(beat)),132,false);
    SDL_RenderSetClipRect(rr,NULL);
    box(423,152,178,39,INK);
    box(423,151,178,4,GOLD);
    for(int i=0;i<24;i++){
        int bars=nearest(2+1.5*cos(beat-.75*i));
        for(int j=0;j<=bars;j++)box(429+7*i,183-6*j,5,4,j<2?MINT:GOLD);
    }
    rear_machine(462,173,100,venues[0].rig,f/4);
    for(int row=0;row<4;row++)for(int side=0;side<2;side++)for(int j=0;j<3;j++){
        int i=row*6+side*3+j,pose=i*7%20;
        bool guest=pose>=16;
        if(guest)pose-=4;
        double phase=beat-(i%4)*.29;
        int x=401-95*j-19*(row%2)+nearest(7*sin(phase/2+i));
        int bounce=nearest((i%3==1?11:6)*pow(.5+.5*cos(phase),2));
        int y=328+112*row+(j==1?12:0)-bounce;
        standing(guest?cast:party,guest?artists[pose]:dancers[pose],
                 side?1024-x:x,y,108+row*6,side);
    }
    indoor_actor(rr,a,a->x,a->y,130);
    for(int side=-1;side<=1;side+=2){
        int x=512+side*nearest(214+134*sin(beat/4.));
        lamp(rr,x,514,140,nearest(47+20*cos(beat)));
    }
}

static void beat_battle(Game *g,int f){
    Duel *d=&g->match;
    // Play through the actual championship turn. Keep the action on screen
    // instead of flashing controls that can't be used in a launcher video.
    if(f==36){
        assert(d->mode==FACE_OFF);
        fight_input(g,PLAY);fight_input(g,PLAY);
        assert(d->mode==TRACK_LIST);
        d->pos=2; // High Tide goes first against the Crown Room's MPC.
        fight_input(g,PLAY);
        assert(d->mode==PERFORMING&&!d->actor&&!d->miss);
    }
    if(f==94){
        assert(d->mode==REPORT&&d->side[1].shown<d->side[1].max);
        fight_input(g,PLAY);
        assert(d->mode==PERFORMING&&d->actor&&!d->miss);
    }
    for(int tick=0;tick<2;tick++)assert(!game_tick(g,0,0));
    if(f==length[SET_SHOT]-1)assert(d->mode==REPORT&&d->side[0].shown<d->side[0].max);
    arena(g);
}

// Only hold the two overlaps. The final transition uses the opening shot's
// pre-roll, so playback resumes on the next consecutive frame of the street.
typedef struct {Uint32 pixels[HEIGHT][WIDTH];} Picture;
static Picture lead[WIPE],tail[WIPE],current;
static int written;
static void emit(SDL_Surface *s,Picture *shot,int scene){
    reel_border(written++,scene);SDL_RenderPresent(rr);
    Uint8 *top=s->pixels;
    assert(fwrite(top,s->pitch,REEL_TOP,stdout)==REEL_TOP);
    assert(fwrite(shot,sizeof *shot,1,stdout)==1);
    assert(fwrite(top+REEL_TOP*s->pitch,s->pitch,FOOT,stdout)==FOOT);
}
static void transition(SDL_Surface *s,Picture *incoming,int scene,int f){
    Picture *out=&tail[f];
    int edge=nearest(1280*ease(f/(WIPE-1.)))-128;
    for(int y=0;y<HEIGHT;y++){
        int x=edge+(y/32-12)*8;
        int n=x<0?0:x>WIDTH?WIDTH:x;
        memcpy(out->pixels[y],incoming->pixels[y],n*sizeof(Uint32));
        for(int j=0;j<16;j++)if(x+j>=0&&x+j<WIDTH)
            out->pixels[y][x+j]=0xff000000u|(j<4?HOT:j<10?INK:GOLD);
    }
    emit(s,out,f<WIPE/2?(scene+SHOTS-1)%SHOTS:scene);
}
static void start_shot(Game *g,int scene){
    if(scene==RIDE_SHOT){
        arrive(g,0,city_door(0)-750,ROUTE_Y);
        // Start between the two shop walkers, with both moving away from the bike.
        g->tick=270;
        g->p.riding=1;g->notice=0;
    }else if(scene==CLUB_SHOT){
        assert(g->d->inside.x==city_door(0));
        g->d->inside.y=496;g->d->inside.dir=UP;
        assert(visit(g,PLAY)&&g->d->room==CLUB&&!g->p.riding);
    }else if(scene==SET_SHOT){
        assert(visit(g,PLAY)&&g->page==MEET);
        challenge(g,2,0,venues[0].boss,venues[0].level,venues[0].rig,true);
        assert(g->match.official&&!strcmp(g->match.side[1].name,venues[0].boss));
    }
}
int main(void){
    assert(!SDL_Init(SDL_INIT_VIDEO|SDL_INIT_TIMER));
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,WIDTH,HEIGHT,32,SDL_PIXELFORMAT_ARGB8888);
    assert(s&&s->pitch==4096);
    rr=SDL_CreateSoftwareRenderer(s);
    assert(rr&&open_art(rr)&&game_art(rr));
    Map m;District d;Actor a;Game g;
    assert(read_map(&m,"content/street.map")&&open_district(&d,"content/people.tbl"));
    spawn(&a,&m);
    assert(game_open(&g,&a,&d,&m,NULL,"/dev/null"));
    page(&g,EXPLORE);
    strcpy(g.p.name,"ACE");g.p.level=2;g.p.chapter=2;g.p.won=1;
    g.p.bike=1;g.p.machine=0;g.p.machines=1;g.p.outfit[HAIR]=1;
    g.p.resident=1; // Jules is cleared. Nia North is next.
    g.p.hp=story_artist(g.p.name,g.p.machine,g.p.level,0).max;
    active=&g;style_update(&g.p);
    for(int scene=0;scene<SHOTS;scene++){
        start_shot(&g,scene);
        for(int f=0;f<length[scene]+WIPE;f++){
            if(scene!=SET_SHOT)g.tick++;
            if(scene==STREET_SHOT)crossroads(&g,f);
            else if(scene==RIDE_SHOT)rail_yard(&g,f);
            else if(scene==CLUB_SHOT)crown_room(&g,f);
            else beat_battle(&g,f);
            SDL_RenderPresent(rr);
            Picture *target=f>=length[scene]?&tail[f-length[scene]]:
                            !scene&&f<WIPE?&lead[f]:&current;
            memcpy(target->pixels,s->pixels,sizeof *target);
            if(f>=length[scene])continue;
            if(f>=WIPE)emit(s,target,scene);
            else if(scene)transition(s,target,scene,f);
        }
    }
    for(int f=0;f<WIPE;f++)transition(s,&lead[f],0,f);
    assert(written==LOOP);
    active=NULL;
    game_free();close_art();SDL_DestroyRenderer(rr);SDL_FreeSurface(s);SDL_Quit();
    return 0;
}
