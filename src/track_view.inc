// SPDX-License-Identifier: GPL-3.0-only
// The library, replacement screen and battle read the same live track data.
static const char *track_class(const Track *t){
    return ((const char *[]){"STYLE","CREATIVE","STATUS"})[t->kind];
}
static const char *effect_line(const Track *t,char buf[64]){
    static const char *effect[]={"DIRECT HIT","HEAL 1/3 MAX","POWER UP / 3 PLAYS","HALF TEMPO / 3","ECHO 10% / 3","SKIP 1 TURN","CHARGE THEN HIT","DRAIN 1/3 DAMAGE"};
    if(t->chance&&t->chance!=100){
        snprintf(buf,64,"%d%% %s",t->chance,effect[t->effect]);return buf;
    }
    return effect[t->effect];
}
static void track_panel(Career *p,int id,int other,int x,int y,int w,const char *tag){
    Track *t=tracks+id,*u=other<0?t:tracks+other;
    char buff[64];Color color=type_ink(t->type);
    bool same=t->power&&p->machine>=0&&t->type==rigs[p->machine].stat[5];
    box(x,y,w,359,0x161325);box(x,y,w,4,color);
    print_at(x+17,y+18,2,LILAC,"%s",tag);
    print_at(x+17,y+48,3,PAPER,"%s",t->name);
    print_at(x+17,y+86,2,color,"%s / %s%s",types[t->type],track_class(t),same?" / 1.5X RIG":"");
    const char *label[]={"POWER","ACCURACY","PLAYS","CRIT","PRIORITY"};
    int val[]={t->power,t->accuracy,t->limit,t->crit,t->priority};
    int prev[]={u->power,u->accuracy,u->limit,u->crit,u->priority};
    int max[]={140,100,24,40,1};
    for(int j=0;j<5;j++){
        int yy=y+125+29*j;
        int delta=val[j]-prev[j];
        Color ink=delta>0?MINT:delta<0?HOT:PAPER;
        print_at(x+17,yy,2,LILAC,"%s",label[j]);
        int len=w-254;
        box(x+131,yy+3,len,9,0x39314d);
        if(val[j])box(x+131,yy+3,len*(val[j]>max[j]?max[j]:val[j])/max[j],9,delta?ink:color);
        print_at(x+w-110,yy,2,ink,"%3d%s",val[j],j==1||j==3?"%":"");
        if(delta)print_at(x+w-59,yy,2,ink,"%+d",delta);
    }
    box(x+16,y+276,w-32,2,0x473967);
    print_at(x+17,y+291,2,GOLD,"%s",effect_line(t,buff));
    const char *fields[]={"","LIGHTS","HOME","CACHE","BLOCK","CACHE","STUDIO","CACHE"};
    if(t->field)print_at(x+17,y+323,2,LILAC,"FIELD / %s / %d BADGES",fields[t->field],t->field-1);
    else print_at(x+17,y+323,2,LILAC,"BATTLE ONLY");
}
static void compare_tracks(Game *g){
    Career *p=&g->p;int i=g->row;
    card(31,29,962,708);
    print_at(68,68,4,GOLD,"COMPARE TRACKS");
    print_at(614,79,2,MINT,"SLOT %d / %s",i+1,p->machine<0?"NO RIG":rigs[p->machine].name);
    track_panel(p,p->kit[i],-1,66,126,434,"EQUIPPED");
    int from=-1;
    for(int j=0;j<4;j++)if(p->kit[j]==g->selected)from=j;
    track_panel(p,g->selected,p->kit[i],522,126,434,from<0?"NEW TRACK":from==i?"SAME TRACK":"SWAP FROM ANOTHER SLOT");
    for(int j=0;j<4;j++){
        int x=67+j%2*456,y=506+j/2*53;
        box(x,y,433,46,j==i?GOLD:0x372e50);
        print_at(x+16,y+13,3,j==i?INK:PAPER,"%d  %s",j+1,tracks[p->kit[j]].name);
    }
    print_at(70,632,2,LILAC,"ALL TRACKS STAY IN YOUR LIBRARY. HOLD ONTO A FAVORITE OR SWAP IT BACK.");
    print_at(70,681,2,MINT,"UP / DOWN  SLOT     LEFT / RIGHT  HEAR BOTH     A  %s     B  KEEP",from<0?"EQUIP":"SWAP");
}
