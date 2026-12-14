// SPDX-License-Identifier: GPL-3.0-only
#include "practice_view.inc"
static void lab_view(Game *g){
    Career *p=&g->p;Beat *beat=p->songs+g->bank;
    if(g->page==LAB){
        if(g->d->room==HOME&&g->lab_cue_kind==1&&beat->bpm)practice_deck(g,beat);
        card(531,59,465,553);
        print_at(565,92,4,GOLD,"HOME STUDIO");
        print_at(567,142,2,MINT,"%s",rigs[p->machine].name);
        box(564,182,394,68,INK);
        print_at(577,206,3,PAPER,"< CUT %d >",g->bank+1);
        if(beat->bpm)print_at(790,206,3,GOLD,"%d BPM",beat->bpm);
        else print_at(790,206,3,LILAC,"EMPTY");
        const char *rows[]={beat->bpm?"EDIT BEAT":"MAKE BEAT","BATTLE PRACTICE","BATTLE CUT","SELL BEAT","PACK UP"};
        for(int i=0;i<5;i++)select_bar(564,272+i*49,394,rows[i],g->row==i);
        print_at(568,530,2,MINT,p->single?"CUT %d  /  %s":"STOCK TRACK  /  PRIVATE",p->single,p->share?"MATCH SHARING ON":"PRIVATE");
        if(g->row==3)print_at(568,565,2,GOLD,"1 SAMPLE PACK FOR $%d",p->bag[3]?155:85);
        else print_at(568,565,2,LILAC,"L/R  SLOT    Y  LISTEN    B  BACK");
        return;
    }
    card(28,35,968,699);
    if(g->page==PUBLISH_CUT){
        print_at(79,87,5,GOLD,"BATTLE CUT %d",g->bank+1);
        print_at(80,156,3,MINT,"SLOT 1 / %s",tracks[p->kit[0]].name);
        para(80,209,3,46,PAPER,"Change the sound of your first move. Its power and effects stay the same.");
        const char *options[]={"STORY ONLY","SHARE IN MATCHES","USE STOCK TRACK"};
        for(int i=0;i<3;i++)select_bar(80,313+58*i,858,options[i],g->row==i);
        const char *tips[]={"Use this cut in Story. Online players hear your signature set. Sharing stays off.",
            "Send this cut's notes and tempo to the relay for battle opponents. Editing the cut turns sharing off.",
            "Clear the battle cut and turn off sharing. All four home slots stay saved."};
        para(82,508,3,46,LILAC,tips[g->row]);
        print_at(81,670,2,MINT,"A  CONFIRM AND SAVE          B  BACK");
        return;
    }
    if(g->page==LESSON){
        const char *prompt;int choices[4],correct;
        lesson_text(g,&prompt,choices,&correct);
        print_at(75,81,4,GOLD,"BATTLE PRACTICE");
        print_at(685,86,3,MINT,"TAKE %02d / 12",g->drill+1);
        print_at(76,138,2,PAPER,"LV %d     XP %d/100       %s",p->level,p->xp,p->lessons&(1<<g->drill)||p->level==100?"PRACTICE":"FIRST CLEAR  +25 XP");
        para(75,187,3,46,PAPER,prompt);
        for(int i=0;i<4;i++){
            Track *t=tracks+choices[i];bool on=g->row==i;int y=265+i*91;
            char buf[64];box(73,y,873,79,on?GOLD:0x171224);
            print_at(91,y+13,3,on?INK:PAPER,"%s",t->name);
            print_at(91,y+49,2,on?INK:type_ink(t->type),"%s   %s",types[t->type],track_class(t));
            print_at(467,y+16,2,on?INK:LILAC,"PWR %d   ACC %d%%   PRIORITY %d",t->power,t->accuracy,t->priority);
            print_at(467,y+49,2,on?INK:MINT,"%s",effect_line(t,buf));
        }
        if(g->d->room==HOME&&g->lab_cue_kind==1)practice_phrase_strip(g);
        print_at(76,678,2,MINT,"L/R  LESSON     Y  LISTEN     A  PLAY TRACK     B  BACK");
        return;
    }
    Beat *b=&g->draft;int cursor=g->audition?beat_head(g->audio):-1;
    print_at(73,80,4,GOLD,"CUT %d",g->bank+1);
    print_at(300,86,3,PAPER,"%s",rigs[p->machine].name);
    print_at(786,89,2,g->audition?MINT:LILAC,g->audition?"LOOPING":"STOPPED");
    const char *lanes[]={"KICK","SNARE","HAT","C","EB","F","G","BB"};
    for(int i=0;i<16;i++){
        int x=194+i*46+i/4*8;
        print_at(x+6,145,2,i==cursor?GOLD:i%4?LILAC:PAPER,"%02d",i+1);
        if(i==cursor)box(x,165,39,5,GOLD);
        for(int j=0;j<8;j++){
            int y=181+j*50+(j>=3?10:0);
            bool on=b->row[j]&(1u<<i),sel=g->row==j&&g->column==i;
            Color color=j==0?0xfa646c:j==1?0xffa45d:j==2?GOLD:j%2?MINT:0x62bffc;
            if(!i)print_at(74,y+10,3,g->row==j?GOLD:color,"%s",lanes[j]);
            if(sel)box(x-4,y-4,47,47,PAPER);
            box(x,y,39,39,sel?INK:i==cursor?0x6c5d84:i/4%2?0x3b3354:0x312940);
            if(on){box(x+3,y+3,33,33,color);box(x+3,y+33,33,3,INK);}
            else if(sel)box(x+15,y+15,9,9,PAPER);
        }
    }
    if(g->row==8)box(68,598,343,44,GOLD);
    print_at(75,610,3,g->row==8?INK:MINT,"TEMPO < %3d BPM >",b->bpm);
    print_at(474,615,2,LILAC,"D-PAD  MOVE     A  ADD OR REMOVE");
    if(g->d->room==HOME)practice_steps(g,b,cursor);
    print_at(74,680,2,PAPER,"Y  %s       START  SAVE AND EXIT       B  DISCARD",g->audition?"STOP":"LOOP");
}
