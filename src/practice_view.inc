// SPDX-License-Identifier: GPL-3.0-only
// Bedroom-only instrument camera. No new interaction or playback path.
static const Color practice_colors[]={0xfa646c,0xffa45d,GOLD,0x62bffc,MINT,0xbb84ff,0x71d9ff,0xf197bf};
static int practice_position(Game *g,int cells){
    Sound *s=g->audio;int pos=-1;
    if(s&&s->device){
        SDL_LockAudioDevice(s->device);
        if(s->length>0&&s->pos<s->length)pos=(int)((int64_t)s->pos*cells/s->length);
        SDL_UnlockAudioDevice(s->device);
    }
    return pos;
}
static void practice_wave(Game *g,int x,int y,int w,int h,int cut,int head){
    box(x,y,w,h,0x121829);box(x+5,y+h/2,w-10,1,0x2d3c51);
    for(int i=0;i<4;i++){
        int a=x+6+i*(w-12)/4,b=x+6+(i+1)*(w-12)/4;
        if(i==cut)fill(a,y+3,b-a-1,h-6,0x5d43a7,76);
        if(i)box(a,y+4,1,h-8,0x4a496c);
    }
    for(int i=0;i<48;i++){
        int a=g->lab_wave[i]*(h-10)/510;
        if(a>0)box(x+6+i*(w-12)/48,y+h/2-a,SDL_max(1,(w-12)/64),1+a*2,i/12==cut?MINT:0x547b9b);
    }
    if(head>=0)box(x+6+head*(w-13)/48,y+2,w>250?2:1,h-4,PAPER);
}
static void practice_deck(Game *g,const Beat *b){
    int head=practice_position(g,48);
    if(head<0)return;
    int step=head/3,x=51,y=177;
    // Thick stepped face, inset LCD and slatted case use the game's pixel palette.
    fill(x+3,y+15,444,263,0x080610,163);
    box(x+4,y,428,266,0x29223b);box(x,y+7,436,201,0x1b1829);
    box(x+7,y+8,422,188,0x403851);box(x+10,y+11,416,182,0x2e283e);
    box(x+11,y+15,414,2,0x746487);
    print_at(x+22,y+26,2,PAPER,"FLIP WARS");print_at(x+263,y+26,2,MINT,"CUT %02d",g->bank+1);
    box(x+18,y+51,399,63,0x0e0d1c);
    practice_wave(g,x+22,y+55,391,55,head/12,head);
    print_at(x+22,y+124,2,LILAC,"WAVEFORM");
    print_at(x+253,y+124,2,GOLD,"%03d BPM",b->bpm);
    print_at(x+22,y+157,2,MINT,"PLAYBACK");
    for(int i=0;i<16;i++){
        int tx=x+22+i*23+(i/4)*4,ty=y+192;
        unsigned lanes=0;
        for(int j=0;j<8;j++)if(b->row[j]&(1u<<i))lanes|=1u<<j;
        bool active=i==step;
        int tone=lanes?__builtin_ctz(lanes):0;
        Color c=lanes?practice_colors[tone]:0x554e70;
        if(active)fill(tx-2,ty-4,24,57,c,68);
        box(tx,ty+2,19,49,0x100e1e);
        box(tx,ty+(active?4:0),19,42,active?PAPER:c);
        box(tx+2,ty+(active?6:2),15,3,active?GOLD:0xa49ab1);
        if(lanes)box(tx+7,ty+24,5,8,active?c:0x29223c);
    }
}
static void practice_phrase_strip(Game *g){
    int head=practice_position(g,48);
    if(head<0)return;
    box(75,625,872,38,INK);
    print_at(86,639,2,MINT,"TRACK PREVIEW");
    practice_wave(g,268,628,666,32,head/12,head);
}
static void practice_steps(Game *g,const Beat *b,int cursor){
    int age=g->tick-g->lab_cue_tick;
    bool flash=g->lab_cue_kind==2&&age>=0&&age<14;
    if(cursor<0&&!flash)return;
    box(74,644,875,29,0x141022);
    box(75,644,873,1,0x524765);
    print_at(83,651,2,MINT,"PADS");
    if(flash&&cursor<0){
        bool has_wave=false;for(int j=0;j<48;j++)has_wave|=g->lab_wave[j]!=0;
        if(has_wave){
            int head=practice_position(g,48);
            practice_wave(g,142,647,267,23,head<0?-1:head/12,head);
        }
    }else{
        int x=144+cursor*16;
        for(int i=0;i<16;i++){
            int notes=0;for(int j=0;j<8;j++)notes+=!!(b->row[j]&(1u<<i));
            if(i==cursor)fill(142+i*16,646,16,24,MINT,92);
            box(145+i*16,669-notes*2,9,2+notes*2,i==cursor?PAPER:0x8176a0);
        }
        box(x+1,647,2,22,PAPER);
    }
    int column=flash?g->lab_cue_step:cursor;
    for(int i=0;i<16;i++){
        int x=430+i*30+(i/4)*8;
        unsigned lanes=0;
        for(int j=0;j<8;j++)if(b->row[j]&(1u<<i))lanes|=1u<<j;
        Color c=lanes?practice_colors[__builtin_ctz(lanes)]:0x4f455f;
        if(i==column){
            if(flash)c=practice_colors[g->lab_cue_lane];
            fill(x-2,647,27,24,c,91);
        }
        int drop=i==column?(flash?(14-age)/5:2):0;
        box(x,650+drop,24,16,i==column?PAPER:c);
        if(i==column)box(x+2,652+drop,20,4,c);
        box(x+2,663+drop,20,2,0x292037);
    }
}
