// SPDX-License-Identifier: GPL-3.0-only
// A pair of field recordings and a hand-played pattern rebuild each reel.
// S and F guard the transmission. P is an optional B-side set.
const Passage passages[8]={
    {"RAIN VIADUCT","MICA","QUARTZ","FRIDAY",{"RAIN CLAP","ROLL CALL"},"LUR",
     "I ran the party mic. Win this set and you can dig for both halves of my tape.",
     "You found the roll call? Play me the mix. I'll patch it through to Switch End.",
     "A hundred people clap. Then a kid says her name into the mic. The record fades before she can finish.",
     {"###############",
      "##A...#########",
      "##.##.#########",
      ".S.....M..##.F.",
      "####.####.##.##",
      "####..P##...B##",
      "###############"}},
    {"SWITCHBACK","BRASS",NULL,"BEX",{"DOOR KICK","LAST CALL"},"UDRL",
     "The train stopped at midnight. That door slam puts us here a day before the label's session.",
     "You still chasing old tapes? Beat me with what you found. Maybe I'll listen.",
     "An announcement dates the party to Friday. The rival pressing says Sunday. Someone changed the log.",
     {"###############",
      "#####.P#...B###",
      "#####.##.##.###",
      ".S..#..M.....F.",
      "###.##.########",
      "###A...########",
      "###############"}},
    {"LANTERN CUT","YUNA","ELLIS","DOVE",{"NEEDLE POP","JUNE'S TAG"},"RULL",
     "June showed me how to hide a voice between two grooves. Got a steady hand?",
     "That's my sister in the runout. If you can keep her voice clear, I'll open the lane.",
     "June says all eight club names in a whisper. A second voice tells her to wipe the take.",
     {"#####A#########",
      "#####.####..P##",
      "##....####.#.##",
      ".S....#M.....F.",
      "#####.##.######",
      "#####...B######",
      "###############"}},
    {"GLASS ARCADE","PATCH",NULL,"SUMMER",{"ROOM TONE","GUIDE VOCAL"},"DLLUR",
     "Glasshouse paid me to cut the chatter. I left a copy in the arcade. Earn it.",
     "They offered me a deal today. There's no space for your name on it. Talk me out of signing.",
     "The guide vocal and the room tone line up. Both recordings came from the block party.",
     {"###############",
      "######...B#####",
      "######.##.#####",
      ".S.#...M.....F.",
      "##.#.######.#.#",
      "##.#.######.#.#",
      "##..A######..P#"}},
    {"TIDE LOCKS","BUOY","HALO","EZRA",{"SHIP BELL","ALTO LINE"},"URDLU",
     "The night crew sang that hook to stay awake. I'll take you to the tapes if you hold the beat.",
     "My mother sang it first. She wants the whole city to know. Show me you can carry it.",
     "The ferry bell rings twice. A woman sings the entire hook in one breath. The crew calls her Alma.",
     {"##A...#####..P#",
      "##.##.#####.#.#",
      "##.##...###.#.#",
      ".S.#...M.....F.",
      "#####.##...####",
      "#####.##.######",
      "#####...B######"}},
    {"FOUL LINE","SKIP",NULL,"PEARL",{"BACKBOARD","BLEACHERS"},"LLDRUU",
     "Rose hid two live takes at opposite ends of the court. The echo is your count-in.",
     "I tore up the deal. My little brother's in that crowd. One set, then I'll help you run the wire.",
     "The bounce was hiding a countdown. Each club has one piece of the same eight-bar break.",
     {"##########..B##",
      "####.....#.#.##",
      "####.###.#.#.##",
      ".S.#...M.....F.",
      "##.##.#.###.###",
      "##A...#.###.###",
      "#######P....###"}},
    {"FOUNDRY NINE","COBALT","TALA","VIC",{"STEAM HISS","TALKBACK"},"DRUURDL",
     "The presses were still hot when Vale came down here. See if you can pull him out of the noise.",
     "My shift ends in two minutes. Get that beat past me and this transmitter is yours.",
     "The engineer left the talkback on. Vale wants every credit gone before the morning pressing.",
     {"########.....B#",
      "##....##.#..#.#",
      "##.##.##.##.#.#",
      ".S..#..M.....F.",
      "###.#..###.####",
      "###A...###.####",
      "######....P####"}},
    {"MIDNIGHT LINK","SATIN",NULL,"NICO",{"COUNT IN","LIVE FEED"},"ULDRRULD",
     "The label truck is outside your apartment. We get one shot at the broadcast. Let's hear the tape.",
     "Remember our first set? I only wanted to win. Now I want the block to hear us both. One last sound check.",
     "All eight reels lock together. Your rival takes the second mic. The cable runs straight to the Stoop.",
     {"#####....#..B##",
      "###...##.###.##",
      "###.#.##...#.##",
      ".S..#..M.....F.",
      "##.##.#..#.##.#",
      "##.##.#.P#.##.#",
      "##A...####....#"}}
};
int encore_count(const Career *p){
    int count=0;
    for(int i=0;i<8;i++)count+=p->contests[24+i]==BEATEN;
    return count;
}
int show_level(const Career *p,int n){
    int lv=venues[n].level;
    for(int i=0;i<n;i++)lv+=p->contests[8+i]==BEATEN;
    return lv;
}
char line_cell(int n,int col,int row){
    if(n<0||n>=8||col<0||col>=LINE_W||row<0||row>=LINE_H)return '#';
    return passages[n].path[row][col];
}
bool lit(const Career *p,int n,char tile){
    if(tile=='A'||tile=='B'||tile=='M')return !!(p->cuts[n]&(tile=='A'?1:tile=='B'?2:4));
    return p->contests[n+(tile=='S'?0:tile=='F'?8:16)]==BEATEN;
}
static const char *stage_name(Career *p,int n,char c){
    const Passage *v=passages+n;
    return c=='S'?v->scout:c=='P'?v->guest:v->closer?v->closer:p->rival;
}
int line_face(const Career *p,int n,char c){
    return c=='S'?(n+3)%12:c=='P'?(n+7)%12:passages[n].closer?(n+10)%12:p->opponent;
}
bool line_ground(int n,int x,int y){
    if(x<0||y<0)return false;
    char c=line_cell(n,x/CELL_W,y/CELL_H);
    if(c=='#')return false;
    return c=='.'||abs(x%CELL_W-120)>47||abs(y%CELL_H-55)>47;
}
static char facing_node(Game *g){
    Actor *a=&g->d->inside;
    char c=line_cell(g->p.station,a->x/CELL_W,a->y/CELL_H);
    return facing_person(a,a->x/CELL_W*CELL_W+120,a->y/CELL_H*CELL_H+55,112)?c:'.';
}
static const char *line_hint(Game *g){
    Career *p=&g->p;int n=p->station;
    char c=facing_node(g);
    if(c=='A'||c=='B')return lit(p,n,c)?"A  LISTEN AGAIN":"A  TAKE SAMPLE";
    if(c=='M')return lit(p,n,c)?"A  REPLAY REEL":"A  MIX BOTH SAMPLES";
    if(c=='S'||c=='F'||c=='P')return c=='P'?"A  OPTIONAL B-SIDE SET":"A  TALK";
    if(!lit(p,n,'S'))return "FACE THE GOLD OPENER / A TO TALK";
    if((p->cuts[n]&3)!=3)return "FIND BOTH BLUE CRATES / FACE THEM AND PRESS A";
    if(!lit(p,n,'M'))return "BOTH CUTS FOUND / RETURN TO THE PINK MIXER";
    if(!lit(p,n,'F'))return "TAKE THE MIX TO THE EAST SET";
    return "EAST EXIT OPEN  >";
}
static void line_meet(Game *g,int kind,bool approach){
    Career *p=&g->p;int n=p->station;
    const Passage *v=passages+(n%8);
    int id=set_number(kind,n);
    int state=p->contests[id];
    const char *name=kind==LAST_DUEL?p->rival:kind==ENCORE?venues[n].boss:stage_name(p,n,kind==SCOUT?'S':kind==SIDE_ACT?'P':'F');
    if(state==BEATEN){
        speak(g,name,kind==SCOUT?"Follow the blue dots for both samples. The pink deck is in the middle.":
            kind==SIDE_ACT?"You took the B-side. Keep a blank tape for a rare cypher.":
            kind==CLOSER?"The line is live. Head east. I'll keep the signal clean.":
            kind==ENCORE?"We sold out the encore. Collect all eight and meet your rival on the Stoop.":
            "Our first joint record is in every shop. Both names. Right there on the sleeve.");return;
    }
    g->approach=approach;g->from=kind;g->contact=56+id;g->talker=name;
    g->speech=state==LOST?"I've kept your channel open. Ready to run it back?":
        state==DECLINED?"Done digging? Let's play that set.":
        state?"Pick up where we left off?":
        kind==SCOUT?v->intro:kind==CLOSER?v->outro:
        kind==SIDE_ACT?"Fancy a B-side battle? Win and take two blank tapes for your next cypher.":
        kind==ENCORE?"You got the names back on the sleeve. Let's press a live album. Beat my new set to cut a side.":
        "Eight live cuts. One empty spot on the sleeve. Winner picks the title. You in?";
    if(!state)p->contests[id]=INTRODUCED;
    g->spin=0;g->d->inside.walk=0;page(g,MEET);
    if(approach&&!store_game(g))tell(g,"COULD NOT SAVE INTRO");
}
static void line_match(Game *g){
    Career *p=&g->p;int n=p->station,kind=g->from;
    bool rival=kind==LAST_DUEL||(kind==CLOSER&&!passages[n].closer);
    int face=rival?p->opponent:kind==ENCORE?n:line_face(p,n,kind==SCOUT?'S':kind==SIDE_ACT?'P':'F');
    int rig=rival?p->enemy:kind==ENCORE?venues[n].rig:(n+kind)%3;
    int level=show_level(p,n)+(kind==SCOUT?0:kind==CLOSER?1:2);
    if(kind>=ENCORE)level=p->level+(kind==LAST_DUEL?3:1);
    challenge(g,kind,face,g->talker,level>100?100:level,rig,true);
}
static void line_reward(Game *g){
    Career *p=&g->p;Duel *d=&g->match;
    if(d->kind==SIDE_ACT){
        int *stock=amount(p,BLANK),gift=*stock>997?999-*stock:2;
        *stock+=gift;
        snprintf(d->message,144,"B-side won! You got %d blank tapes. Look for rare flips in cyphers.",gift);
    }else if(d->kind==SCOUT)snprintf(d->message,144,"Opening set won! Take both blue samples to the pink mixer. Check Map for your route.");
    else if(d->kind==CLOSER)snprintf(d->message,144,"Reel %d is live. The road east to %s is open!",p->station+1,venues[p->station+1].area);
    else if(d->kind==ENCORE)snprintf(d->message,144,"Live album / %d of 8. %s",encore_count(p),encore_count(p)==8?"Meet your rival at the Stoop for the last track!":"Find the other leaders for their encore sets.");
    else snprintf(d->message,144,"You call it Lost Lines. Eight live cuts and a duet with %s. The whole block gets a credit.",p->rival);
}
static void enter_line(Game *g,int n,bool east){
    switch_room(g->d,PASSAGE);g->p.station=n;
    g->d->inside=(Actor){.x=east?LINE_W*CELL_W-90:90,.y=3*CELL_H+144,.dir=east?LEFT:RIGHT};
    page(g,EXPLORE);tell(g,"LINE %02d / %s",n+1,passages[n].name);
}
static void line_step(Game *g,int x,int y,int speed){
    Actor *a=&g->d->inside;Career *p=&g->p;int n=p->station;
    if(x<0||x>=LINE_W*CELL_W){
        if(y/CELL_H!=3)return;
        if(x<0)arrive(g,n,CITY_W-12,ROUTE_Y);
        else if(lit(p,n,'F')){
            arrive(g,n+1,8,ROUTE_Y);
            if(!store_game(g))tell(g,"SAVE FAILED / USE START TO RETRY");
        }else tell(g,"%s",line_hint(g));
        return;
    }
    if(!line_ground(n,x,y)){a->walk=0;return;}
    a->x=x;a->y=y;a->walk=(a->walk+speed)%80;
    if(x>=225&&x<480&&!p->contests[n])line_meet(g,SCOUT,true);
    else if(x>=13*CELL_W&&y/CELL_H==3&&lit(p,n,'M')&&!p->contests[8+n])line_meet(g,CLOSER,true);
}
static void line_stop(Game *g){
    Career *p=&g->p;int n=p->station;char c=facing_node(g);
    const Passage *v=passages+n;
    if(c=='S'||c=='P')line_meet(g,c=='S'?SCOUT:SIDE_ACT,false);
    else if(c=='F'){
        if(!lit(p,n,'M'))speak(g,stage_name(p,n,c),"Bring me a finished reel first. Take both samples to the pink mixer.");
        else line_meet(g,CLOSER,false);
    }else if(c=='A'||c=='B'){
        int which=c-'A';
        p->cuts[n]|=1<<which;
        if(!g->muted)phrase(g->audio,phrases[2*n+which],0);
        speak(g,v->sample[which],(p->cuts[n]&3)==3?"Both samples are in the bag. Find the pink mixer.":"First sample found. Check your map for the other blue crate.");
        if(!store_game(g))tell(g,"USE START TO SAVE");
    }else if(c=='M'){
        if(!lit(p,n,'S'))speak(g,"MIX DESK","Win the opening set at the west end first.");
        else if((p->cuts[n]&3)!=3)speak(g,"MIX DESK","Two empty channels. Find both blue sample crates.");
        else if(lit(p,n,c))speak(g,v->name,v->clue);
        else{g->spin=g->pad_step=g->pad_delay=g->pad_flash=0;page(g,SPLICE);}
    }
}
static void splice_input(Game *g,unsigned k){
    int n=g->p.station;const Passage *v=passages+n;
    const char *pat=v->pattern;int count=(int)strlen(pat);
    if(k&RUN){page(g,EXPLORE);return;}
    if(k&PLAY){g->pad_delay=count*16;g->pad_step=0;}
    if(g->pad_flash)g->pad_flash--;
    if(g->pad_delay){
        if(g->pad_delay%16==0&&!g->muted)pad_note(g->audio,pat[count-g->pad_delay/16],n);
        g->pad_delay--;return;
    }
    if(!(k&15))return;
    char key=k&LEFT?'L':k&RIGHT?'R':k&UP?'U':'D';
    if(!g->muted)pad_note(g->audio,key,n);
    bool reverse=n==3||n==6;
    if(key!=pat[reverse?count-1-g->pad_step:g->pad_step]){
        g->pad_step=0;g->pad_flash=32;return;
    }
    g->pad_flash=0;
    if(++g->pad_step==count){
        g->p.cuts[n]=7;
        speak(g,v->name,v->clue);
        if(!store_game(g))tell(g,"USE START TO SAVE");
    }
}
