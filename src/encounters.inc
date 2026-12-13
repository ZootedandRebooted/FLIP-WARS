// SPDX-License-Identifier: GPL-3.0-only
// Street conversations never trigger a fight. Talk to the nearest person
// in front of you, and stop their route until the player leaves the dialogue.
static void conversation(Game *g){
    int id=nearby_local(g->d,g->a);
    if(id<0)return;
    Local *q=g->d->people+id;
    static const char *lines[][2]={
        {"I can hear Len counting change from here. Four coins, then the drawer slams. That's your snare.",
         "I tried sampling the register. All I caught was Len yelling my name."},
        {"I kept my wristband from the block party. Look. Same logo as that bootleg.",
         "Vee lent us those speakers. She still hasn't got the left one back."},
        {"Hear that train? Count four after the doors shut. That's where I drop the bass.",
         "I play the late set. Come by after the crowd thins out."},
        {"The short cut runs under the tracks. Keep going up and you'll hit Uptown.",
         "That blue door east of here is Needle Drop. June keeps the good records under the counter."},
        {"Hold up. My headphones just cut out. Did the light change?",
         "Those drivers stop when the walk sign comes on. I wait for the last cab."},
        {"I carried two crates here from West Market. Next time I'm taking your bike.",
         "Go left past the bodega. Sol's selling the jacket from the video."},
        {"That court's got the best acoustics on the block. The fence rattles in tune.",
         "We run a set here every weekend. Loser buys drinks."},
        {"I need a clean version for the kids on the court. You got one?",
         "Hear that double bounce? That's my brother teaching the little ones."}
    };
    Career *p=&g->p;
    int visit=p->neighbors[id%32]++;
    const char *msg=lines[id%8][visit%2];
    if(visit%3==0){
        if(p->champion)msg="I heard my own voice on your broadcast. My mom made me play it twice.";
        else if(p->job&&!p->bike)msg="That pressing for June? Take it north under the train. Needle Drop is on the right.";
        else if(p->medals>=4)msg="Four clubs signed for you? That label can't pretend it was a solo record anymore.";
        else if(p->bike&&id%2)msg="Ride west for the market, north for Uptown, east for Rail Yard. Watch the turns.";
        else if(g->d->rain>40)msg="Don't let that sleeve get wet. Here, take my bag.";
    }
    q->facing=q->x>g->a->x;q->pose=1;q->pause=40;
    g->speaker=id;g->talker=talk(g->d,g->a);g->speech=msg;g->a->walk=0;
    page(g,CONVERSE);
}
const char *road_names[]={"BEX","KNOX","DENI","SOLAR","NYX","ELM","JUNO","VAL","TREY","MINA","ZEE","LOU"};
static const char *road_lines[]={
    "I made a kick out of that train door. Think you can top it?",
    "You got a minute? I flipped the same record three ways. Pick your best four.",
    "My last set cleared this whole corner. Give me a reason to stay.",
    "I hear you know Miss Vee. Let's see what she taught you.",
    "First one to lose the crowd packs up the speakers. You in?",
    "I caught your set on the block. Been saving this loop for you."
};
static unsigned encounter_roll(Game *g,unsigned n){
    g->encounter_seed=g->encounter_seed*1664525u+1013904223u;
    return (g->encounter_seed>>8)%n;
}
static void reset_trip(Game *g){
    g->distance_left=0;g->rest_steps=10;g->p.steps=0;
}
// A step is distance travelled, independent of frame rate or bike speed.
// The sidewalk running parallel to each marked lane stays clear.
static int cypher(int room,int x,int y,int station){
    if(room==STREET&&y>=565&&y<=604&&x>=735&&x<=1040)return 1;
    if(room==PLAZA&&x>=350&&x<=2200&&y>=623&&y<=695)return station%3;
    if(room>=WEST_MARKET&&room<=UPTOWN&&x>=280&&x<=1620&&y>=578&&y<=660)return room==UPTOWN?1:0;
    return -1;
}
static void road_encounter(Game *g,const Actor *before,int room){
    District *d=g->d;Career *p=&g->p;
    if(g->page!=EXPLORE||g->menu.active||!p->won||p->machine<0||room!=d->room)return;
    Actor *a=room?&d->inside:g->a;
    int delta=abs(before->x-a->x)+abs(before->y-a->y);
    if(!delta||delta>12||(room&&room<PLAZA)||room==CLUB)return;
    int z=cypher(room,a->x,a->y,p->station);
    p->steps+=delta;
    if(p->steps<32)return;
    p->steps-=32;
    bool safe=p->pass||g->rest_steps;
    if(p->pass&&!--p->pass)tell(g,"QUIET PASS EXPIRED");
    if(g->rest_steps)g->rest_steps--;
    if(safe||z<0||entrance(g)||(!room&&talk(d,a)))return;
    if(g->distance_left>0){g->distance_left-=32;return;}
    if(encounter_roll(g,100)>=7)return;
    reset_trip(g);
    g->zone=z;g->rare=!encounter_roll(g,9);
    int id=z*4+(g->rare?3:(int)encounter_roll(g,3));
    if(!g->rare&&id==g->last_road)id=z*4+(id%4+1)%3;
    g->last_road=id;g->road_rig=z;g->flip=20+z+(g->rare?3:0);
    g->speech=g->rare?"Only copy of this flip in town. Got a blank tape?":road_lines[encounter_roll(g,6)];
    g->spin=0;a->walk=0;page(g,CALL_OUT);
}
static void street_challenge(Game *g){
    int level=g->p.level-(int)encounter_roll(g,3);
    if(level<1)level=1;
    challenge(g,7,g->last_road,road_names[g->last_road],level,g->road_rig,false);
}
void studio_return(Game *g){
    Career *p=&g->p;
    p->riding=0;g->spin=0;g->new_medal=false;
    p->hp=story_artist(p->name,p->machine,p->level,p->gear).max;
    *g->a=(Actor){.x=p->studio?965:508,.y=p->studio?904:906,.dir=RIGHT};follow_actor(g->a);
    switch_room(g->d,p->studio?STUDIO:HOME);g->d->inside.y=529;g->d->inside.dir=DOWN;
    if(p->studio>1)arrive(g,p->studio-2,470,1150);
    reset_trip(g);
}
void speak(Game *g,const char *name,const char *line){
    g->talker=name;g->speech=line;g->speaker=-1;
    g->spin=0;g->d->inside.walk=g->a->walk=0;page(g,CONVERSE);
}
