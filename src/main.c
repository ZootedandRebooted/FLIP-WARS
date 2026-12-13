// SPDX-License-Identifier: GPL-3.0-only
#include <SDL.h>
#include "act.h"
#include "pad.h"
#include "sound.h"
#include "world.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

static double draw_ticks,swap_ticks;
static int join(char *p,const char *dir,const char *file){
    int n=snprintf(p,1024,"%s/%s",dir,file);return n>0&&n<1024;
}
static int capture(SDL_Renderer *r,const char *dir,const char *name){
    int w,h; char path[1024];
    if(SDL_GetRendererOutputSize(r,&w,&h)||!join(path,dir,name)) return 0;
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,w,h,32,SDL_PIXELFORMAT_ARGB8888);
    if(!s)return 0;
    int ok=!SDL_RenderReadPixels(r,NULL,s->format->format,s->pixels,s->pitch);
    if(ok){
        int light=0,dark=0;
        for(int j=0;j<s->h;j+=5)for(int i=0;i<s->w;i+=5){
            Uint32 c=*(Uint32*)((char*)s->pixels+s->pitch*j+i*4);
            light+=((c>>16)&255)>180;dark+=((c>>16)&255)<60;
        }
        // In Rail Yard the top corners of the hydrant cell should reveal
        // blue pavement. Catch an opaque indigo background in GPU readbacks.
        if(!strcmp(name,"rail-yard.bmp")&&w==1024&&h==768){
            int pavement=0;
            for(int y=570;y<581;y++)for(int x=475;x<485;x++){
                Uint32 c=*(Uint32*)((char*)s->pixels+s->pitch*y+x*4);
                if((c&255)>68&&((c>>8)&255)>40)pavement++;
            }
            printf("hydrant transparent corner pavement=%d / 110\n",pavement);
            if(pavement<80)light=0;
        }
        ok=light>120&&dark>120&&!SDL_SaveBMP(s,path);
        printf("capture=%s output=%dx%d light=%d dark=%d ok=%d\n",name,w,h,light,dark,ok);
    }
    SDL_FreeSurface(s);
    return ok;
}
static unsigned keyboard(void){
    const Uint8 *k=SDL_GetKeyboardState(NULL);
    return (k[SDL_SCANCODE_LEFT]?LEFT:0)|(k[SDL_SCANCODE_RIGHT]?RIGHT:0)|
        (k[SDL_SCANCODE_UP]?UP:0)|(k[SDL_SCANCODE_DOWN]?DOWN:0)|
        (k[SDL_SCANCODE_Z]?RUN:0)|(k[SDL_SCANCODE_C]?PLAY:0)|
        (k[SDL_SCANCODE_L]?LOAD:0)|
        (k[SDL_SCANCODE_ESCAPE]?EXIT:0);
}
static void open_pad(Pad *p){
    if(p->device&&SDL_JoystickGetAttached(p->device))return;
    if(p->device){SDL_JoystickClose(p->device);p->device=NULL;}
    p->stick=0;p->has_stick=false;
    for(int i=0;i<SDL_NumJoysticks();i++){
        if(SDL_JoystickIsVirtual(i))continue;
        SDL_Joystick *d=SDL_JoystickOpen(i);
        if(!d)continue;
        if(SDL_JoystickNumHats(d)<1){SDL_JoystickClose(d);continue;}
        p->device=d;p->has_stick=SDL_JoystickNumAxes(d)>=2;
        printf("left_stick=%s\n",p->has_stick?"axes 0,1":"unavailable");
        printf("physical=%s axes=%d hats=%d buttons=%d attached=%d\n",
            SDL_JoystickName(d),SDL_JoystickNumAxes(d),SDL_JoystickNumHats(d),
            SDL_JoystickNumButtons(d),SDL_JoystickGetAttached(d));
        break;
    }
}
// Knulli compiles out virtual joysticks. Keep replay events inside this process.
// No keystrokes or controller events are sent to the OS or another application.
enum { REPLAY_ID=-801 };
static bool play_test(const Config *c,int n){
    int hat=n<14?SDL_HAT_CENTERED:n<95?SDL_HAT_UP:n<161?SDL_HAT_RIGHT:n<221?SDL_HAT_DOWN:
            n<272?SDL_HAT_LEFT:n<300?SDL_HAT_DOWN:SDL_HAT_CENTERED;
    SDL_Event e={0};
    e.type=SDL_USEREVENT;e.user.code=REPLAY_ID;e.user.windowID=(Uint32)hat;
    uint32_t mask=0;
    if(n==2||n==12)mask|=1u<<c->exit;
    if(n==4) e.user.windowID=SDL_HAT_DOWN;
    if(n==6||n==8)mask|=1u<<c->sound;
    if(n==10)mask|=1u<<c->dash;
    if(n>=95&&n<161)mask|=1u<<c->dash;
    if(n==219)mask|=1u<<c->save;
    if(n==302)mask|=1u<<c->load;
    if(n>=320&&n<412)mask|=1u<<c->exit;
    if(n==414)e.user.windowID=SDL_HAT_LEFT;
    if(n==416)mask|=1u<<c->sound;
    e.user.data1=(void *)(uintptr_t)mask;
    return SDL_PushEvent(&e)==1;
}
// Run outside the timed replay. Never move or save the player's real actor.
static bool location_checks(SDL_Renderer *r,const Map *m,const char *data){
    District d;Actor b;Hud ui={.pad=true};
    if(!open_district(&d,"content/people.tbl"))return false;
    spawn(&b,m);
    for(int i=DELI;i<=STUDIO;i++){
        b.x=i==DELI?449:1024;b.y=i==DELI?584:894;
        if(!clear_at(m,b.x,b.y)||decide(&ui.menu,LOAD,&d,&b)!=ENTER_ROOM)return false;
        switch_room(&d,doorway(&d,&b));
        if(d.room!=i)return false;
        for(int j=0;j<26;j++)district_walk(&d,&b,m,UP);
        if(doorway(&d,&b)||draw_scene(r,&b,&ui,&d)||
           !capture(r,data,i==DELI?"bodega.bmp":"studio.bmp"))return false;
        for(int j=0;j<26;j++)district_walk(&d,&b,m,DOWN);
        if(decide(&ui.menu,LOAD,&d,&b)!=STEP_OUT)return false;
        switch_room(&d,STREET);
    }
    spawn(&b,m);
    bool turn=false,walk=false;
    for(int j=0;j<3300;j++){
        district_step(&d,&b);
        for(int z=0;z<CARS;z++)if(d.fleet[z].on){
            Car *c=&d.fleet[z];
            for(int k=0;k<z;k++)if(d.fleet[k].on&&cars_overlap(c,&d.fleet[k]))return false;
            if(!turn&&c->kind==FRONT&&c->y>618&&c->y<643){
                if(draw_scene(r,&b,&ui,&d)||!capture(r,data,"turn.bmp"))return false;
                turn=true;
            }
        }
        if(!walk&&d.signal==WALK&&d.tick%900==723){
            if(draw_scene(r,&b,&ui,&d)||!capture(r,data,"walk.bmp"))return false;
            walk=true;
        }
    }
    if(!turn||!walk)return false;
    puts("PASS 3300 traffic ticks, protected turn and pedestrian crossing");
    if(!d.night||!d.rain||draw_scene(r,&b,&ui,&d)||!capture(r,data,"night.bmp"))return false;
    ui.menu=(Menu){.active=true,.row=OPTIONS,.detail=true};
    return !draw_scene(r,&b,&ui,&d)&&capture(r,data,"options.bmp");
}
int main(int argc,char **argv){
    setvbuf(stdout,NULL,_IOLBF,0);
    const char *data="local",*cfg="content/brick.cfg";
    bool verify=false,reload=false,benchmark=false;
    for(int i=1;i<argc;i++){
        if(!strcmp(argv[i],"--data")&&i+1<argc)data=argv[++i];
        else if(!strcmp(argv[i],"--config")&&i+1<argc)cfg=argv[++i];
        else if(!strcmp(argv[i],"--verify"))verify=true;
        else if(!strcmp(argv[i],"--reload"))reload=true;
        else if(!strcmp(argv[i],"--benchmark"))benchmark=true;
        else return 2;
    }
    if(verify+reload+benchmark>1)return 2;
    char test_dir[1024];
    if(verify||reload||benchmark){
        if(!join(test_dir,data,"qa"))return 2;
        if(mkdir(data,0755)&&errno!=EEXIST)return 2;
        data=test_dir;
    }
    if(mkdir(data,0755)&&errno!=EEXIST){perror("FLIP WARS storage");return 2;}
    Map m;Actor a;Config c;
    if(!read_map(&m,"content/street.map")||!read_config(&c,cfg)){
        fprintf(stderr,"Bad map or controls. Launch from the game directory.\n");return 2;
    }
    District city;
    if(!open_district(&city,"content/people.tbl")){fprintf(stderr,"Invalid NPC schedule\n");return 2;}
    spawn(&a,&m);
    bool restored=reload&&load_game(&m,&a,data);
    printf("FLIP WARS %s mode=%s map=%08x loaded=%d x=%d y=%d dir=%d\n",
           FW_VERSION,verify?"verify":reload?"reload":benchmark?"benchmark":"play",m.id,restored,a.x,a.y,a.dir);
    if(reload&&!restored)return 2;
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY,"0");
    // A loaded control is a real device only. Test events use a separate queue code.
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS,"1");
    if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK|SDL_INIT_TIMER)){
        fprintf(stderr,"SDL init: %s\n",SDL_GetError());return 3;
    }
    int result=3;
    SDL_Window *window=NULL;SDL_Renderer *renderer=NULL;
    Sound sound={0};Pad real={0},test={0},analog={0};Hud ui={0};
    Uint32 flags=SDL_WINDOW_SHOWN;
#ifdef __linux__
    if(strcmp(SDL_GetCurrentVideoDriver(),"dummy")!=0)flags|=SDL_WINDOW_FULLSCREEN_DESKTOP;
#endif
    window=SDL_CreateWindow("FLIP WARS",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1024,768,flags);
    if(!window)goto done;
    SDL_ShowCursor(0);
    renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC);
    if(!renderer)renderer=SDL_CreateRenderer(window,-1,SDL_RENDERER_SOFTWARE);
    if(!renderer)goto done;
    if(!open_art(renderer)||!game_art(renderer))goto done;
    int tw,th;
    if(SDL_GetRendererOutputSize(renderer,&tw,&th))goto done;
    if(tw!=1024||th!=768){SDL_SetError("Expected 1024 x 768");goto done;}
    SDL_RendererInfo ri;SDL_version ver;
    SDL_GetRendererInfo(renderer,&ri);SDL_GetVersion(&ver);
    printf("SDL=%d.%d.%d video=%s renderer=%s vsync=%d output=%dx%d\n",
           ver.major,ver.minor,ver.patch,SDL_GetCurrentVideoDriver(),ri.name,
           !!(ri.flags&SDL_RENDERER_PRESENTVSYNC),tw,th);
    open_pad(&real);
    bool attached=real.device&&SDL_JoystickGetAttached(real.device)&&
        SDL_JoystickNumButtons(real.device)>=15;
    bool audio_ok=!SDL_InitSubSystem(SDL_INIT_AUDIO)&&open_sound(&sound,c.volume,"content/check.beat");
    if(audio_ok)printf("audio=%s rate=48000 channels=2 format=S16 buffer=1024\n",SDL_GetCurrentAudioDriver());
    else fprintf(stderr,"Audio unavailable: %s\n",SDL_GetError());
    Game story={0};
    bool normal=!verify&&!benchmark&&!reload;
    if(normal&&!game_open(&story,&a,&city,&m,&sound,data)){SDL_SetError("Story data invalid");goto done;}
    // Keep seeded replays deterministic. Give every live session fresh traffic.
    if(normal)city.traffic_seed=(unsigned)SDL_GetPerformanceCounter()|1u;
    // A button held to open the port must not also choose a title item.
    bool title_wait=normal;
    const char *note=restored?"POSITION LOADED":NULL;
    int ttl=restored?90:0;
    unsigned old=0,loops=0,frames=0,readings=0;
    int save_x=-1,save_y=-1,snapshots=0,max_pan=0,max_vertical=0;
    bool collided=false,saved=false,loaded=false,walked=false,quit=false;
    bool cancel_held=false,quit_prompt=false;
    double hz=(double)SDL_GetPerformanceFrequency(),interval=hz/60.;
    double begin=SDL_GetPerformanceCounter(),last=begin,stamp=begin,next=begin,accum=interval,steady=begin;
    while(!quit){
        uint32_t test_keys=0,down=0;
        unsigned test_hat=0;
        if(verify&&!play_test(&c,(int)loops))goto done;
        SDL_Event e;
        while(SDL_PollEvent(&e)){
            if(e.type==SDL_USEREVENT&&e.user.code==REPLAY_ID){
                test_hat=e.user.windowID;test_keys=(uint32_t)(uintptr_t)e.user.data1;
            }
            if(e.type==SDL_JOYBUTTONDOWN&&e.jbutton.button<32){
                if(real.device&&e.jbutton.which==SDL_JoystickInstanceID(real.device))
                    down|=1u<<e.jbutton.button;
            }
            if(e.type==SDL_QUIT)quit=true;
            if(e.type==SDL_JOYDEVICEADDED||e.type==SDL_JOYDEVICEREMOVED)open_pad(&real);
        }
        if(quit)break;
        unsigned physical=read_pad(&real,&c,down);
        if(real.device&&SDL_JoystickGetAttached(real.device))readings++;
        unsigned held=reload?0:physical|keyboard();
        if(verify){
            // Drive the replay with the left stick. Cross-check the original
            // hat path on every frame, including changes while buttons are down.
            Sint16 x=test_hat&SDL_HAT_LEFT?-25000:test_hat&SDL_HAT_RIGHT?25000:0;
            Sint16 y=test_hat&SDL_HAT_UP?-25000:test_hat&SDL_HAT_DOWN?25000:0;
            held=decode(&analog,&c,0,test_keys,x,y);
            if(held!=decode(&test,&c,test_hat,test_keys,0,0)){
                SDL_SetError("Stick and hat mismatch at frame %u",loops);goto done;
            }
        }
        if(benchmark){
            unsigned n=loops%344;
            held=(n<45?UP:n<115?RIGHT:n<255?LEFT:n<325?RIGHT:DOWN);
            if(loops==2)held|=PLAY;
        }
        ui.pad=real.device||verify;
        unsigned pressed=held&~old;old=held;
        if(title_wait){
            if(!held)title_wait=false;
            pressed=0;
        }
        bool in_menu=ui.menu.active;
        if(!(held&RUN))cancel_held=false;
        if((pressed&RUN)&&(in_menu||ttl>0)){
            cancel_held=in_menu;
            ttl=0;
        }
        int action=normal?NOTHING:decide(&ui.menu,pressed,&city,&a);
        // The validation pad still exercises the unused X and Y on empty ground.
        // Use the real Start menu path to exercise the isolated test slot.
        if(verify&&(loops==219||loops==302)){
            if(action!=NOTHING||(loops==219?(pressed&SAVE)!=0:!(pressed&LOAD)))goto done;
            int item=loops==219?SLOT:RESTORE;
            Menu menu={0};
            decide(&menu,EXIT,&city,&a);
            for(int i=0;i<item;i++)decide(&menu,DOWN,&city,&a);
            decide(&menu,PLAY,&city,&a);
            if(menu.choice)decide(&menu,LEFT,&city,&a);
            action=decide(&menu,PLAY,&city,&a);
            if(action!=(item==SLOT?WRITE_SLOT:READ_SLOT))goto done;
            if(item==RESTORE)puts("PASS Start menu save and load only / X unbound, Y contextual");
        }
        if(benchmark&&loops==2)action=TOGGLE;
        if(action==ENTER_ROOM){
            int which=doorway(&city,&a);
            switch_room(&city,which);note=which==DELI?"BODEGA":"RECORDING STUDIO";ttl=75;
        }else if(action==STEP_OUT){switch_room(&city,STREET);ttl=0;}
        else if(action==CHAT){note=talk(&city,&a);ttl=136;}
        else if(action==LEAVE){quit=true;break;}
        if(!verify&&!benchmark&&!reload&&physical&&pressed&&loops<3600){
            printf("pad action=%u x=%d y=%d\n",physical,a.x,a.y);
        }
        if(action==TOGGLE){
            int on=toggle_sound(&sound);ui.music=on>0;
            note=on<0?"AUDIO UNAVAILABLE":on?"CURBSIDE PLAYING":"PLAYBACK STOPPED";ttl=65;
        }
        if(action==WRITE_SLOT){
            saved=save_game(&m,&a,data);save_x=a.x;save_y=a.y;
            printf("save=%d x=%d y=%d\n",saved,a.x,a.y);
            note=saved?(city.room?"ENTRANCE SAVED":"POSITION SAVED"):"SAVE FAILED";ttl=80;
        }else if(action==READ_SLOT){
            int x=a.x,y=a.y;
            loaded=load_game(&m,&a,data);walked=(x!=a.x||y!=a.y);
            printf("load=%d moved_from=%d,%d x=%d y=%d\n",loaded,x,y,a.x,a.y);
            if(loaded)switch_room(&city,STREET);
            note=loaded?"POSITION LOADED":"NO VALID SAVE";ttl=80;
        }
        double now=SDL_GetPerformanceCounter();
        accum+=now-last;last=now;
        if(accum>interval*5)accum=interval*5;
        if(verify||benchmark)accum=interval;
        if(normal&&accum<interval&&pressed)accum=interval;
        while(accum>=interval){
            if(normal){
                quit=game_tick(&story,pressed,held);pressed=0;accum-=interval;
                if(quit)break;
                continue;
            }
            district_step(&city,&a);
            if(!ui.menu.active&&!in_menu&&!cancel_held)district_walk(&city,&a,&m,held);
            if(!(held&EXIT)||!ui.menu.active)ui.exit_progress=0;
            else if(ui.exit_progress<90&&++ui.exit_progress==90){
                ui.menu.row=QUIT;ui.menu.detail=true;ui.menu.choice=1;quit_prompt=true;
            }
            if(ttl>0)ttl--;
            accum-=interval;
        }
        if(a.cx-(m.start_x-500)>max_pan)max_pan=a.cx-(m.start_x-500);
        if(a.cy>max_vertical)max_vertical=a.cy;
        if(a.collisions)collided=true;
        if(a.collisions&&verify&&loops==93)printf("collision_count=%u blocked_y=%d\n",a.collisions,a.y);
        Ambience ambience=levels(&city,&a);
        if(ui.menu.no_weather)ambience.rain=0;
        if(ui.menu.quiet)ambience=(Ambience){0};
        if(ui.music)ambience.studio=0;
        if(!normal)set_ambience(&sound,ambience);
        ui.level=sound_meter(&sound)/260;
        ui.notice=ttl?note:NULL;
        if(now-stamp>=hz){
            ui.fps=(int)(frames*hz/(now-stamp)+.5);frames=0;stamp=now;
        }
        double draw_begin=SDL_GetPerformanceCounter();
        if(normal)game_draw(renderer,&story);
        else if(draw_scene(renderer,&a,&ui,&city))goto done;
        draw_ticks+=SDL_GetPerformanceCounter()-draw_begin;
        if(verify&&(loops==2||loops==9)){
            if(capture(renderer,data,loops==2?"menu.bmp":"tracks.bmp"))snapshots++;
        }
        if(verify&&(loops==0||loops==154)){
            if(capture(renderer,data,loops?"pan.bmp":"street.bmp"))snapshots++;
        }
        double swap_begin=SDL_GetPerformanceCounter();
        SDL_RenderPresent(renderer);
        if(normal&&!loops)printf("startup screen=%s selected=%s saved_story=%d\n",
            story.page==TITLE?"title":"other",story.page==TITLE&&story.row==0?"story_mode":"other",story.saved);
        swap_ticks+=SDL_GetPerformanceCounter()-swap_begin;
        frames++;loops++;
        if(loops==75)steady=SDL_GetPerformanceCounter();
        if(!verify&&!benchmark&&!reload&&loops%600==0&&loops<=3600){
            printf("live frames=%u fps=%.2f physical_hat_mask=%u physical_actions=%u x=%d y=%d physical_stick_mask=%u title_story_mode=%d\n",
                loops,(loops-75)*hz/(SDL_GetPerformanceCounter()-steady),real.hat,real.buttons,a.x,a.y,real.stick_mask,
                story.page==TITLE&&story.row==0);
        }
        if(reload&&loops>=30)quit=true;
        if(benchmark&&loops>=675)quit=true;
        if(verify&&loops>430)break;
        next+=interval;
        double clock=SDL_GetPerformanceCounter();
        if(next<clock-interval*4)next=clock;
        if(next>clock){
            double ms=(next-clock)*1000./hz;
            if(ms>1)SDL_Delay((Uint32)(ms-0.4));
        }
    }
    {
        if(normal&&story.page==LINK_ROOM)link_close(&story.link);
        double end=SDL_GetPerformanceCounter();
        bool campaign=!verify||campaign_test(renderer,&sound,&m,data,capture);
        close_sound(&sound);
        printf("music story_nonzero=%llu battle_nonzero=%llu\n",sound.bed[0].nonzero,sound.bed[1].nonzero);
        printf("title_frames=%d title_nonzero=%llu\n",sound.title_frames,sound.title_emitted);
        printf("frames=%u elapsed=%.3f fps=%.2f steady_fps=%.2f camera_dx=%d camera_dy=%d\n",
            loops,(end-begin)/hz,loops*hz/(end-begin),loops>75?(loops-75)*hz/(end-steady):0.,max_pan,max_vertical);
        if(loops){
            double ms=1000./(hz*loops);
            printf("mean_ms draw=%.3f swap=%.3f\n",
                draw_ticks*ms,swap_ticks*ms);
        }
        printf("physical_ready=%d polls=%u physical_hat_mask=%u physical_actions=%u scripted_hat_mask=%u scripted_actions=%u\n",
            attached,readings,real.hat,real.buttons,test.hat,test.buttons);
        printf("physical_stick_mask=%u scripted_stick_mask=%u\n",real.stick_mask,analog.stick_mask);
        printf("pcm_frames=%llu nonzero_frames=%llu\n",sound.emitted,sound.nonzero);
        bool venues=!verify||location_checks(renderer,&m,data);
        bool passed=campaign&&venues&&collided&&saved&&loaded&&walked&&a.x==save_x&&a.y==save_y&&
                   max_pan>150&&max_vertical>20&&snapshots==4&&test.hat==15&&test.buttons==432&&analog.stick_mask==15&&analog.buttons==test.buttons&&
                   audio_ok&&sound.bed[0].nonzero>0&&sound.bed[1].nonzero>0&&sound.nonzero>48000&&quit_prompt&&loops==416&&quit;
        result=verify&&!passed?4:0;
        if(verify)printf("automated=%s\n",passed?"PASS":"FAIL");
    }
done:
    if(result==3)fprintf(stderr,"SDL: %s\n",SDL_GetError());
    if(real.device)SDL_JoystickClose(real.device);
    close_sound(&sound);
    close_art();
    if(renderer)SDL_DestroyRenderer(renderer);
    if(window)SDL_DestroyWindow(window);
    SDL_Quit();
    return result;
}
