// SPDX-License-Identifier: GPL-3.0-only
// Shared SDL atlas, HUD and dialogue. All coordinates are native 1024 by 768.
enum { MINT=0x76ede0, LILAC=0xc1b4e1, HOT=0xff6060, PLUM=0x231d36 };

static const Color tint[]={PAPER,0x3ab2ff,0xff5770,GOLD};
static void fill(int x,int y,int w,int h,Color c,int alpha){
    SDL_SetRenderDrawBlendMode(rr,SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(rr,c>>16,c>>8,c,alpha);
    SDL_RenderFillRect(rr,&(SDL_Rect){x,y,w,h});
}
static void box(int x,int y,int w,int h,Color c){fill(x,y,w,h,c,255);}
static void card(int x,int y,int w,int h){
    fill(x+5,y+6,w,h,0x080614,210);
    box(x,y,w,h,INK);box(x+3,y+3,w-6,h-6,PAPER);box(x+6,y+6,w-12,h-12,INK);
    box(x+10,y+10,w-20,h-20,PLUM);
}
static void print_at(int x,int y,int s,Color c,const char *fmt,...){
    char buf[300];va_list ap;va_start(ap,fmt);vsnprintf(buf,sizeof buf,fmt,ap);va_end(ap);
    SDL_SetTextureColorMod(font_atlas,c>>16,c>>8,c);
    for(char *p=buf;*p;p++,x+=6*s){
        int i=toupper((unsigned char)*p);
        if(i<33||i>126)continue;
        SDL_RenderCopy(rr,font_atlas,&(SDL_Rect){(i-32)*6,0,5,7},&(SDL_Rect){x,y,s*5,s*7});
    }
}
static void para(int x,int y,int s,int cols,Color c,const char *str){
    char buf[106];size_t len=strlen(str);
    while(len){
        int n=len>(unsigned)cols?cols:(int)len;
        if(len>(unsigned)n)while(n>1&&str[n]!=' ')n--;
        if(n==1&&len>1)n=cols;
        memcpy(buf,str,n);buf[n]=0;print_at(x,y,s,c,"%s",buf);
        str+=n;while(*str==' ')str++;
        len=strlen(str);y+=s*10;
    }
}
static void select_bar(int x,int y,int w,const char *name,bool on){
    if(on)box(x,y,w,40,GOLD);
    print_at(x+13,y+10,3,on?INK:PAPER,"%s",name);
}
#include "wear.inc"
static SDL_Texture *showroom,*objects,*facades;
// Dark indigo atlas key. Keep outlines and all interior near-blacks opaque.
static SDL_Texture *tiles(SDL_Renderer *r,const char *file,int w,int h){
    SDL_Surface *img=read_image(file);
    if(!img)return NULL;
    SDL_Surface *s=SDL_ConvertSurfaceFormat(img,SDL_PIXELFORMAT_RGBA32,0);
    SDL_FreeSurface(img);
    if(!s||s->w!=w||s->h!=h){SDL_FreeSurface(s);return NULL;}
    for(int y=0;y<h;y++)for(int x=0;x<w;x++){
        Uint8 *v=(Uint8*)s->pixels+y*s->pitch+4*x;
        if(v[0]<=30&&v[1]<=26&&v[2]>=24&&v[2]<53&&v[2]>v[0]+9&&v[2]>v[1]+12)v[3]=0;
    }
    // SDL2_image can preserve the original RGB surface's opaque copy mode
    // across conversion. Enable the alpha written above on both SDL paths.
    SDL_SetSurfaceBlendMode(s,SDL_BLENDMODE_BLEND);
    SDL_Texture *t=SDL_CreateTextureFromSurface(r,s);
    SDL_FreeSurface(s);
    if(t&&(SDL_SetTextureBlendMode(t,SDL_BLENDMODE_BLEND)<0||SDL_SetTextureScaleMode(t,SDL_ScaleModeNearest)<0)){
        SDL_DestroyTexture(t);return NULL;
    }
    return t;
}
bool game_art(SDL_Renderer *r){
    showroom=asset(r,"content/shop.png",1448,1086,NULL);
    objects=tiles(r,"content/objects.png",1247,1261);
    facades=tiles(r,"content/cities.png",1448,1086);
    if(!showroom||!objects||!facades)return false;
    rr=r;
    flex=people_sheet(r,"content/alternate.png",walks[0],3);
    apartment=asset(r,"content/home.png",1448,1086,NULL);
    records=asset(r,"content/records.png",1448,1086,NULL);
    squares=asset(r,"content/districts.png",1448,1086,NULL);
    floor_art=asset(r,"content/floor.png",1448,1086,NULL);
    show1=asset(r,"content/venues1.png",1448,1086,NULL);
    show2=asset(r,"content/block.png",1448,1086,NULL);
    if(!squares||!floor_art||!show1||!show2)return false;
    rider=asset(r,"content/rider.png",1254,1254,NULL);
    stage=asset(r,"content/club.png",1448,1086,NULL);
    performer=asset(r,"content/perform.png",1254,1254,NULL);
    cast=people_sheet(r,"content/cast.png",artists,4);
    party=people_sheet(r,"content/party.png",dancers,4);
    fade=people_sheet(r,"content/fade.png",walks[2],3);
    bob=people_sheet(r,"content/bob.png",walks[3],3);
    if(!rider||!stage||!performer||!cast||!party||!fade||!bob)return false;
    if(!flex||!apartment||!records||!begin(96*6,7))return false;
    for(int a=32;a<=126;a++){
        char b[]={(char)a,0};int x=(a-32)*6;
        text(x,0,b,1,0xffffff);
        if(a=='.'||a=='!'||a=='?'||a==',')rect(x+2,6,1,1,0xffffff);
        if(a=='<'||a=='>')for(int j=-3;j<=3;j++)rect(x+(a=='<'?abs(j):4-abs(j)),3+j,1,1,0xffffff);
        if(a=='!')rect(x+2,0,1,5,0xffffff);
        if(a==','||a=='\'')rect(x+3,a==','?5:0,1,2,0xffffff);
        if(a=='?'){rect(x+1,0,3,1,0xffffff);rect(x+4,1,1,2,0xffffff);rect(x+2,3,2,1,0xffffff);rect(x+2,4,1,1,0xffffff);}
    }
    font_atlas=finish(r);return font_atlas!=NULL;
}
void game_free(void){
    SDL_Texture *extra[]={objects,facades,showroom,squares,floor_art,show1,show2,rider,stage,performer,cast,party,private_perf,private_walk,fade,bob};
    for(size_t i=0;i<sizeof extra/sizeof *extra;i++)SDL_DestroyTexture(extra[i]);
    release_looks();
    SDL_DestroyTexture(flex);SDL_DestroyTexture(apartment);SDL_DestroyTexture(records);SDL_DestroyTexture(font_atlas);
}
#include "rigs.inc"
static void typed(Game *g,int x,int y,int s,int width,const char *words){
    char visible[256];int n=letters(g);
    snprintf(visible,sizeof visible,"%.*s",n,words);para(x,y,s,width,PAPER,visible);
}
static void dialogue(const char *speaker,const char *words){
    card(31,527,962,216);print_at(60,553,3,GOLD,"%s",speaker);
    if(active&&active->page==WORDS)typed(active,60,598,3,49,words);
    else para(60,598,3,49,PAPER,words);
    print_at(877,706,2,MINT,"A  NEXT");
}
static void title(Game *g){
    street_scene(rr,g->a,g->d,true);
    fill(0,0,1024,768,0x0b081b,78);
    int y=73+abs(g->tick%116-58)/9;
    fill(39,y-23,500,284,INK,222);
    for(int j=3;j>=0;j--){
        print_at(69+j*3,y+j*4,18,j==0?PAPER:j==1?HOT:INK,"FLIP");
        print_at(69+j*3,y+132+j*4,18,j==0?GOLD:j==1?HOT:INK,"WARS");
    }
    int bars[11];
    title_bars(g->audio,bars);
    for(int i=0;i<11;i++)box(68+i*39,y+285-bars[i],32,6+bars[i],MINT);
    bool story=g->page==STORY_MENU;
    card(47,390,400,315);
    if(story){
        print_at(85,423,4,MINT,"STORY MODE");
        box(79,470,334,4,0x5b5071);
        const char *items[]={"START NEW GAME","CONTINUE","BACK"};
        for(int i=0;i<3;i++)select_bar(72,499+i*58,350,items[i],i==g->row);
    }else{
        const char *items[]={"STORY MODE","MULTIPLAYER","SETTINGS","CREDITS","EXIT"};
        for(int i=0;i<5;i++){
            int y=414+52*i+(i>1?19:0);
            select_bar(72,y,350,items[i],g->row==i);
            if(i<2){
                Color c=g->row==i?INK:MINT;
                // One producer for solo play, two for the online hub.
                for(int j=0;j<=i;j++){
                    int x=387-j*22;
                    box(x+4,y+8,12,12,c);box(x,y+23,20,9,c);
                }
            }
        }
        box(79,524,334,4,0x5b5071);
    }
    fill(47,713,400,38,INK,234);
    print_at(78,725,2,MINT,story?"A  SELECT          B  BACK":"A  SELECT     D-PAD  MOVE");
}
static const SDL_Rect vee_pose={402,331,138,281};
static void prologue(Game *g){
    // Vee has the only tape of the block party. No machine has been chosen yet.
    blit(rr,showroom,0,0,1024,768);
    SDL_RenderSetClipRect(rr,&(SDL_Rect){0,0,1024,285});
    person(rr,locals,vee_pose,512,352,ROOM_HEIGHT,true);
    SDL_RenderSetClipRect(rr,NULL);
    card(24,21,253,65);print_at(51,43,3,GOLD,"NEW GAME");
    card(700,21,300,65);print_at(732,43,3,PAPER,"CROSSROADS");
    // The cassette on the front counter.
    blit(rr,shade,416,360,192,20);
    box(420,296,184,74,INK);box(424,300,176,65,0x414053);
    box(430,304,164,46,PAPER);box(430,335,164,15,HOT);
    box(461,311,102,32,INK);box(491,317,42,20,0x7e5350);
    for(int j=0;j<2;j++){
        int x=476+72*j,s=(g->clock/8)%2;
        box(x-10,317,20,20,0xbbb9c9);box(x-5,322,10,10,INK);
        box(x-2+s*8,317+s*8,4,4,PAPER);
    }
    box(463,354,98,6,INK);
    fill(263,411,498,47,INK,240);
    for(int i=0;i<40;i++){
        int h=3+abs(((i*17+g->clock/3)%31)-15);
        box(275+i*12,435-h,7,h*2,i<=g->clock/4%40?MINT:0x73668b);
    }
    card(31,481,962,260);
    print_at(61,512,3,GOLD,"MISS VEE / VOICE MAIL");
    para(61,557,3,49,PAPER,lines[0][1]);
    if(g->saved)print_at(61,660,2,LILAC,"YOUR OLD STORY STAYS UNTIL YOU SAVE AGAIN.");
    print_at(61,699,2,MINT,"A  BEGIN JOURNEY       B  BACK");
}
static void avatar(Game *g){
    Actor b={.dir=DOWN,.walk=(g->tick/14%4)*20};
    hero(rr,&b,259,505,300);
}
static void fan(SDL_Texture *,int,int,int,int,int);
static Color type_ink(int id){
    return (Color[]){0xff857b,0xe3ce80,0x6ed8ff,0xb8f2ca,0xb0a4fe,0x63e0ae,0xffb5e0,0xe1efee}[id%8];
}
#include "track_view.inc"
#include "panels.inc"
#include "lab_view.inc"
static void editor(Game *g){
    card(67,75,890,605);print_at(111,114,4,GOLD,g->page==NAME?"YOUR PRODUCER NAME":"NAME YOUR RIVAL");
    const char *input=g->page==NAME?g->p.name:g->p.rival;
    print_at(114,188,4,MINT,"%s",input);
    if(strlen(input)<16&&g->tick%54<36)box(114+24*(int)strlen(input),218,20,4,MINT);
    for(int j=0;j<40;j++){
        int x=111+j%10*80,y=269+j/10*64;
        if(j==g->row)box(x,y,72,50,GOLD);
        Color c=j==g->row?INK:PAPER;
        if(j>=36)print_at(x+10,y+18,2,c,"%s",((const char *[]){"DEL","CLR","OK","OK"})[j-36]);
        else print_at(x+28,y+14,3,c,"%c","ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"[j]);
    }
    print_at(110,565,3,PAPER,"A  TYPE    B  ERASE    START  ACCEPT");
    print_at(110,615,2,LILAC,g->page==NAME?"NEW GAME   /   CHOOSE YOUR LOOK NEXT":"FIRST LETTER REPLACES DEFAULT / 16 CHARACTERS");
}
static void setup_screen(Game *g){
    card(148,172,728,405);
    if(g->page==SETTINGS){
        print_at(193,213,4,GOLD,"SETTINGS");
        for(int i=0;i<4;i++){
            select_bar(191,281+52*i,640,((const char *[]){"TITLE BEAT","STREET AUDIO","WEATHER","BATTLE SPEED"})[i],g->row==i);
            bool on=i==0?g->audio&&g->audio->playing:i==1?!g->quiet:!g->dry;
            print_at(651,291+i*52,3,i==g->row?INK:MINT,"%s",i==3?((const char *[]){"NORMAL","FAST","SKIP"})[g->speed]:on?"ON":"OFF");
        }
        print_at(204,515,2,LILAC,"LEFT / RIGHT  CHANGE                 B  BACK");
    }else{
        print_at(195,222,4,GOLD,"CREDITS");
        print_at(195,301,3,PAPER,"FLIP WARS / THE SOUND FACTORY NJ");
        print_at(195,344,3,PAPER,"TITLE THEME / LAST TRAIN");
        print_at(195,387,3,PAPER,"STORY / CORNER STORE");
        print_at(195,430,3,PAPER,"BATTLES / TOP BILL");
        print_at(195,470,2,LILAC,"TRACKS / CURBSIDE       CODE / GPL-3.0");
        print_at(194,508,2,MINT,"A  CONTINUE       B  BACK");
    }
}
static void desk(Game *g){
    card(54,132,916,485);print_at(98,171,4,PAPER,"VEE / PICK YOUR MACHINE");
    for(int i=0;i<3;i++){
        int x=89+i*286;
        Color led=(Color[]){0x88d8ff,0xeeeef6,0xff7133}[i];
        if(g->row==i){box(x,244,273,194,0x403951);box(x,435,273,4,led);}
        machine(x+42,267,192,i,g->row==i?g->tick/6:1);
        print_at(x+(273-12*(int)strlen(rigs[i].name))/2,401,2,g->row==i?led:PAPER,"%s",rigs[i].name);
    }
    Machine *m=&rigs[g->row];
    print_at(95,477,3,MINT,"%s / %s",m->type,m->hint);
    print_at(95,550,3,GOLD,g->page==CONFIRM?"A  TAKE IT        B  KEEP LOOKING":"LEFT / RIGHT  INSPECT     A  CHOOSE");
}
static void field(Game *g){
    Career *p=&g->p;District *d=g->d;
    Hud h={.menu=g->menu,.music=g->audio&&g->audio->playing,.pad=true};
    if(d->room==STUDIO&&(p->chapter==-2||(g->page==WORDS&&g->line==4))){
        blit(rr,showroom,0,0,1024,768);
        SDL_RenderSetClipRect(rr,&(SDL_Rect){0,0,1024,285});
        person(rr,locals,vee_pose,512,352,ROOM_HEIGHT,true);
        SDL_RenderSetClipRect(rr,NULL);
        for(int i=0;i<3;i++){
            int x=291+i*183;
            fill(x,354,81,8,INK,129);machine(x,284,78,i,g->tick/8+i);
        }
        indoor_actor(rr,&d->inside,399,507,ROOM_HEIGHT);
        standing(cast,artists[p->opponent],625,507,ROOM_HEIGHT,false);
        return;
    }
    draw_scene(rr,g->a,&h,d);
    if(g->page==APPROACH||g->page==INVITE||g->page==ESCORT){
        Actor *v=&g->mentor;int pose=g->page==INVITE?1:g->clock/7%4;
        Local guest={.x=v->x,.y=v->y,.look=4,.pose=pose,.facing=v->dir==LEFT};
        pedestrian(rr,g->a,&guest,d->tick);
        if(g->page==APPROACH)print_at(vx(g->a,v->x)-9,vy(g->a,v->y)-154,5,GOLD,"!");
        if(g->page==INVITE){
            card(24,21,951,196);
            print_at(53,44,3,GOLD,"MISS VEE");typed(g,53,88,3,49,lines[g->line][1]);
            print_at(858,181,2,MINT,"A  NEXT");
        }
        return;
    }
    if(d->room==HOME&&p->machine>=0&&g->unpacked)machine(381,234,64,p->machine,g->tick/7);
    if(g->menu.active&&g->menu.detail&&g->menu.row==PRODUCER){
        card(45,178,571,380);
        print_at(80,214,4,GOLD,"%s",p->name);
        print_at(80,288,3,PAPER,"LEVEL %d    REP %d",p->level,p->rep);
        print_at(80,341,3,MINT,"%s",p->machine<0?"VISIT THE EAST STUDIO":rigs[p->machine].name);
        print_at(80,400,3,PAPER,"XP %d     CASH %d",p->xp,p->cash);
    }
    if(g->menu.active)return;
    card(17,15,379,84);
    print_at(38,35,3,PAPER,"%s",*p->name?p->name:d->room==HOME?"HOME":"CROSSROADS");
    print_at(39,68,2,MINT,"LV %d   STAMINA %d",p->level,p->hp);
    if(g->page!=EXPLORE)return;
    const char *msg=NULL;
    int door=entrance(g);
    if(talk(d,g->a))msg="A  TALK";
    else if(door)msg=door<0?"A  TO STREET":door==HOME?"A  APARTMENT":door==STUDIO?"A  STUDIO":door==WAX?"A  RECORD STORE":"A  BODEGA";
    else if(d->room==HOME&&d->inside.dir==UP&&d->inside.y<460&&abs(d->inside.x-438)<148)msg=p->machine<0?"A  VOICE MAIL":g->unpacked?"A  USE MACHINE":"A  PLACE MACHINE";
    else if(beside_customer(d))msg=d->room==WAX?"A  TALK TO DEZ":"A  TALK TO TAM";
    else if(by_counter(d))msg=d->room==WAX?(p->job?"A  GIVE JUNE THE PRESSING":"A  TALK TO JUNE"):(p->bag[6]&&!p->extra?"A  TRADE VINYL WITH LEN":"A  TALK TO LEN");
    else if(at_console(d))msg=p->won?"A  ASK MISS VEE":"A  TALK TO MISS VEE";
    if(p->chapter==-1&&d->room==HOME&&!msg)msg="WALK DOWN TO THE DOOR";
    if(p->chapter==-1&&!d->room&&!msg)msg="HEAD RIGHT ALONG THE BLOCK";
    if(!msg&&!d->room&&p->job)msg="PRESSING / RECORD STORE NORTH";
    if(!msg&&!d->room&&p->machine<0)msg="STUDIO / LOWER SIDEWALK EAST";
    if(d->room>=PLAZA)msg=tour_prompt(g);
    else if(p->bike&&!d->room&&(!msg||door==WAX)){
        if(p->medals==8&&(p->flags&(REACHED<<8))&&g->a->dir==LEFT&&g->a->x>=476&&g->a->x<610&&g->a->y>=875)msg="A  THE STOOP / FINALS";
        else if(g->a->y<=537)msg=door==WAX?"A  RECORDS   /   UP  UPTOWN   /   RIGHT  RAIL YARD":"< WEST MARKET   /   UP  UPTOWN   /   RAIL YARD >";
        else if(g->a->x<540&&g->a->y<=697&&!door)msg="< WEST MARKET";
        else if(!msg)msg=p->medals==8?(p->flags&(REACHED<<8)?"FINALS / WEST STEPS":"MAP / MIDNIGHT LINK"):"NORTH THEN EAST / ROUTE 01";
    }
    if(!d->room&&p->won&&!roaming()){
        int left=vx(g->a,735),right=vx(g->a,1040);
        if(left<1024&&right>0){
            int y=vy(g->a,565);
            for(int j=left;j<right;j+=41){box(j,y,18,3,GOLD);box(j,vy(g->a,604),18,3,GOLD);}
            fill(left+44,y-36,181,30,INK,224);print_at(left+54,y-28,2,GOLD,"DRILL CYPHER");
        }
    }
    if(msg&&!g->notice){int y=(!d->room&&g->a->y>777)||(d->room&&d->room!=PLAZA&&d->room!=PASSAGE&&d->inside.y>=686)?115:695;
        int w=(int)strlen(msg)*12+40;fill(512-w/2,y,w,42,INK,240);print_at(532-w/2,y+13,2,GOLD,"%s",msg);}
}
#include "city.inc"
#include "badges.inc"
#include "line_art.inc"
#include "venue.inc"
#include "match.inc"
#include "link_view.inc"
void game_draw(SDL_Renderer *r,Game *g){
    if(g->page!=LINK_ROOM||g->link.step<LINK_PICK||g->link.step==LINK_ERROR)clear_guests();
    active=g;rr=r;SDL_SetRenderDrawColor(rr,14,10,24,255);SDL_RenderClear(rr);
    if(g->page==LINK_ROOM){link_view(g);active=NULL;return;}
    style_update(&g->p);
    if(g->page==FIGHT||g->page==RESULT){arena(g);active=NULL;return;}
    if(g->page==CALL_OUT){
        // Snap the camera toward the traveller, then draw the call-out at native scale.
        SDL_Rect prior;float sx,sy;
        SDL_RenderGetViewport(r,&prior);SDL_RenderGetScale(r,&sx,&sy);
        float z=1.f+0.0125f*(g->clock<12?g->clock:12);
        SDL_RenderSetScale(r,sx*z,sy*z);
        SDL_RenderSetViewport(r,&(SDL_Rect){(int)(512/z)-512,(int)(422/z)-422,1024,768});
        field(g);
        SDL_RenderSetScale(r,sx,sy);SDL_RenderSetViewport(r,&prior);
    }else if(g->page==LAB||g->page==CHECK_IN||g->page==COUNTER||g->page==SUPPLIES||g->page==POUCH||g->page==CONVERSE||g->page==RECOVERY||g->page==APPROACH||g->page==INVITE||g->page==ESCORT||g->page==CHAPTER||g->page==BADGE_WIN||g->p.chapter==-2||g->page==MEET||g->page==FINALE||g->page==EXPLORE||g->page==WORDS||g->page==DESK||g->page==CONFIRM||g->page==READY)field(g);
    else if(g->page==TITLE||g->page==STORY_MENU)title(g);
    else if(g->page==PROLOGUE)prologue(g);
    else if(g->page==SHOP||g->page==MARKET||(g->page==CHANGE&&g->sub)){shop_view(g);active=NULL;return;}
    else{street_scene(r,g->a,g->d,true);fill(0,0,1024,768,INK,155);}
    switch(g->page){
    case BADGE_CASE:case BADGE_WIN:badge_screen(g);break;
    case TOWN_PLAN:town_plan(g);break;
    case SPLICE:splice_view(g);break;
    case TOUR:case MEET:case CHAPTER:case FINALE:tour_ui(g);break;
    case PACK:case LIBRARY:case LEARN:case PROFILE:case JOB:panels(g);break;
    case CHANGE:case LOOK:fitting_view(g);active=NULL;return;
    case CHECK_IN:case COUNTER:case SUPPLIES:case POUCH:supply_view(g);break;
    case CONVERSE:{
        const char *name=g->talker;
        card(26,114,968,188);
        print_at(57,139,3,GOLD,"%s",name?name:"NEIGHBOR");
        typed(g,58,182,3,50,g->speech);print_at(849,265,2,MINT,"A  CLOSE");
        break;
    }
    case RECOVERY:
        fill(0,0,1024,768,INK,g->clock<30?224-7*g->clock:14);
        dialogue("MISS VEE / FULL STAMINA",g->p.won?
            "Take a breath. Your set is safe. Use the map to get back out there.":
            "You're back at full stamina. Meet me by the studio console for a rematch.");
        break;
    case CALL_OUT:{
        int id=g->last_road;
        fill(0,0,1024,768,INK,97);
        int x=g->clock<16?125+(16-g->clock)*25:125;
        card(32,92,960,258);
        standing(cast,artists[id],x,324,192,false);
        print_at(232,126,3,GOLD,"%s / %s%s",road_names[id],g->rare?"RARE ":"",((const char *[]){"BOOM BAP","DRILL","JERSEY CLUB"})[g->zone]);
        typed(g,231,179,3,40,g->speech);
        print_at(234,292,2,MINT,"FLIP / %s      A  NEXT",tracks[g->flip].name);
        if(g->clock<36)print_at(x-8,105,3,GOLD,"!");
        break;
    }
    case NAME:case RIVAL:editor(g);break;
    case CREDITS:case SETTINGS:setup_screen(g);break;
    case WORDS:
        if(g->line==4){
            char msg[160];snprintf(msg,sizeof msg,"%s takes the %s. %s against your %s. Ready for the first round?",g->p.rival,rigs[g->p.enemy].name,rigs[g->p.enemy].type,rigs[g->p.machine].type);
            dialogue(lines[4][0],msg);
        }else dialogue(lines[g->line][0],lines[g->line][1]);
        break;
    case LAB:case SEQUENCE:case LESSON:case PUBLISH_CUT:lab_view(g);break;
    case DESK:case CONFIRM:desk(g);break;
    default:break;
    }
    if(g->notice){
        int w=(int)strlen(g->toast)*12+38;
        int y=g->page==EXPLORE&&g->d->room&&g->d->room!=PLAZA&&g->d->room!=PASSAGE&&g->d->inside.y>=640?115:645;
        fill(512-w/2,y,w,45,INK,251);print_at(531-w/2,y+16,2,GOLD,"%s",g->toast);
    }
    active=NULL;
}

// Compare only the figure, on a fixed background. A label changing while the
// sprite stays identical must fail this test. No custom sprite is written out.
static unsigned fitting_hash(SDL_Renderer *r,SDL_Surface *target){
    SDL_Rect src={0,0,target->w,target->h};
    if(SDL_RenderReadPixels(r,&src,target->format->format,target->pixels,target->pitch))return 0;
    unsigned sum=2166136261u;
    for(int y=0;y<target->h;y++){
        const Uint32 *p=(Uint32*)((Uint8*)target->pixels+y*target->pitch);
        for(int x=0;x<target->w;x++)sum=(sum^p[x])*16777619u;
    }
    return sum;
}
bool online_look_test(SDL_Renderer *r,const Game *game){
    Game g=*game;Link *l=&g.link;
    if(!open_district(&l->street,"content/people.tbl"))return false;
    spawn(&l->me,g.map);l->me.dir=DOWN;l->peer=l->me;l->peer.x+=120;
    strcpy(l->hub.name,"NOVA");
    for(int i=0;i<CROWD;i++){
        l->step=LINK_CITY;l->hub.plaza=true;l->hub.slot=i;
        game_draw(r,&g);
        if(memcmp(fitted,g.online_outfit,sizeof fitted)||!streetwear.ready)return false;
    }
    l->hub.plaza=false;
    for(int seat=0;seat<2;seat++){
        l->seat=seat;l->step=LINK_CITY;l->area=1;
        l->me=(Actor){.x=1250,.y=ROUTE_Y,.dir=DOWN};l->peer=l->me;l->peer.x+=130;
        game_draw(r,&g);
        if(memcmp(fitted,g.online_outfit,sizeof fitted)||!streetwear.ready)return false;
        l->step=LINK_PICK;l->duel=(Duel){.mode=TRACK_LIST,.clip=-1,.turn=1};
        l->duel.side[seat]=artist("NOVA",0,10,0);
        l->duel.side[!seat]=artist("ECHO",1,10,0);
        game_draw(r,&g);
        if(memcmp(fitted,g.online_outfit,sizeof fitted)||!stagewear.ready)return false;
    }
    return true;
}
bool wardrobe_test(SDL_Renderer *r,const Game *game){
    SDL_Surface *plate=SDL_CreateRGBSurfaceWithFormat(0,420,212,32,SDL_PIXELFORMAT_ARGB8888);
    if(!plate)return false;
    Game g=*game;active=&g;rr=r;bool ok=true;
    int count=owner_available()?5:4;
    for(int n=0;n<count&&ok;n++){
        int *v=g.p.outfit;memset(v,0,sizeof g.p.outfit);v[HAIR]=n;
        for(int part=CAP;part<PARTS&&ok;part++){
            unsigned hashes[4]={0};
            for(int i=0;i<4&&ok;i++){
                v[part]=i;style_update(&g.p);
                box(0,0,420,212,PLUM);
                for(int j=0;j<3;j++){
                    Actor b={.dir=((int[]){DOWN,RIGHT,UP})[j]};
                    indoor_actor(r,&b,70+140*j,207,194);
                }
                hashes[i]=fitting_hash(r,plate);
                if(!hashes[i])ok=false;
                for(int k=0;k<i;k++)if(hashes[i]==hashes[k])ok=false;
                if(!ok)printf("wardrobe mismatch model=%d part=%d option=%d\n",n,part,i);
            }
            v[part]=0;
        }
        for(int j=CAP;j<PARTS;j++)v[j]=1+j%3;
        style_update(&g.p);
        if(!walk_texture(&g.p)||!streetwear.ready)ok=false;
        unsigned prev=0;
        for(int t=0;t<2;t++){
            box(0,0,420,212,PLUM);stage_player(0,0,202,t);ride(r,321,204,178,RIGHT,t);
            unsigned curr=fitting_hash(r,plate);
            if(!curr||prev==curr||!stagewear.ready||!roadwear.ready||!streetwear.ready)ok=false;
            prev=curr;
        }
    }
    SDL_FreeSurface(plate);active=NULL;
    if(ok)printf("PASS wardrobe / %d playable looks, 11 categories with 4 distinct choices, stage and rider\n",count);
    return ok;
}
