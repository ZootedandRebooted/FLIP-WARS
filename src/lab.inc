// SPDX-License-Identifier: GPL-3.0-only
void cut_name(char title[24],const char *name,int slot){
    snprintf(title,24,"%.10s %s",name,((const char *[]){"CUT","DUST","WAVE","REST"})[slot]);
}
void lab_enter(Game *g){
    if(g->audio&&g->audio->playing)toggle_sound(g->audio);
    if(!g->unpacked)g->bank=g->p.single?g->p.single-1:0;
    g->unpacked=true;page(g,LAB);
}
static bool commit_lab(Game *g,Career prior){
    if(store_game(g))return true;
    g->p=prior;tell(g,"SAVE FAILED / TRY AGAIN");return false;
}
// Each exercise presents real track cards. A clear earns XP only once.
void lesson_text(Game *g,const char **prompt,int choices[4],int *answer){
    static const struct{const char *cue;int track[4];} drills[]={
        {"Low stamina. Heal without having to land a hit.",{3,0,2,1}},
        {"Hit a Fire rig for double damage.",{2,4,5,8}},
        {"They play first. Pick a priority attack.",{9,11,10,5}},
        {"Start an echo that hurts for three turns.",{5,3,4,6}},
        {"Charge now for a heavier hit next turn.",{7,6,8,0}},
        {"Take half their tempo away.",{4,1,2,3}},
        {"Restore stamina by dealing damage.",{13,4,8,12}},
        {"Power up your next three plays.",{8,3,7,1}},
        {"Hit an Earth rig for double damage.",{10,1,6,5}},
        {"Give them a chance to miss their next turn.",{12,3,4,5}},
        {"Hit a Water rig for double damage.",{14,0,7,9}},
        {"Pick the highest power with 95% accuracy or better.",{18,16,19,7}}
    };
    int i=g->drill;
    *prompt=drills[i].cue;*answer=(i*7+2)%4;
    for(int j=0;j<4;j++)choices[(j+*answer)%4]=drills[i].track[j];
}
// Copy a fixed-size envelope from the existing audition buffer. Only called
// on input, never on the audio callback, and never allocates or changes audio.
static void practice_cue(Game *g,int kind,int lane,int step,bool capture){
    if(g->d->room!=HOME)return;
    g->lab_cue_kind=kind; g->lab_cue_tick=g->tick;
    g->lab_cue_lane=lane;g->lab_cue_step=step;
    memset(g->lab_wave,0,sizeof g->lab_wave);
    Sound *s=g->audio;if(!capture||!s||!s->device)return;
    SDL_LockAudioDevice(s->device);
    if(s->phrase&&s->length>0)for(int i=0;i<48;i++){
        int peak=0;
        for(int j=0;j<6;j++){
            int k=(int)((int64_t)(i*6+j)*s->length/288);
            int a=abs((int)s->phrase[k]);if(a>peak)peak=a;
        }
        g->lab_wave[i]=(unsigned char)SDL_min(255,peak/54);
    }
    SDL_UnlockAudioDevice(s->device);
}
static void practice_track(Game *g,unsigned k){
    Career *p=&g->p;
    if(k&RUN){page(g,LAB);g->row=1;return;}
    if(k&(LEFT|RIGHT)){g->drill=step_index(g->drill,12,k);g->row=0;g->notice=0;}
    g->row=step_index(g->row,4,k&(UP|DOWN));
    const char *cue;int choices[4],answer;lesson_text(g,&cue,choices,&answer);
    if(!(k&(LOAD|PLAY)))return;
    phrase(g->audio,phrases[tracks[choices[g->row]].clip],false);
    if(!(k&PLAY)){practice_cue(g,1,g->row,0,true);return;}
    if(g->row!=answer){practice_cue(g,1,g->row,0,true);tell(g,"TRY ANOTHER TRACK / NO XP LOST");return;}
    unsigned flag=1u<<g->drill;
    bool fresh=!(p->lessons&flag);
    int level=p->level;
    if(fresh){
        Career prior=*p;p->lessons|=flag;
        if(p->level<100){
            p->xp+=25;
            if(p->xp>=100){
                p->xp-=100;p->level++;
                if(p->level==100)p->xp=100;
                p->hp=story_artist(p->name,p->machine,p->level,p->gear).max;
                for(int i=4;i<10;i++)if(p->level>=tracks[i].level)unlock(g,i);
            }
        }
        if(!commit_lab(g,prior))return;
    }
    g->drill=(g->drill+1)%12;g->row=0;
    if(p->pending)learn_next(g);
    if(g->page==LESSON)practice_cue(g,1,answer,0,true);
    tell(g,!fresh||level==100?"CLEAN TAKE / PRACTICE":level==p->level?"CLEAN TAKE / PLUS 25 XP":"PLUS 25 XP / LEVEL UP / STAMINA FULL");
}
static void edit_beat(Game *g,unsigned k){
    Beat *draft=&g->draft;Career *p=&g->p;
    if(k&RUN){g->audition=false;page(g,LAB);return;}
    if(k&EXIT){
        if(!has_notes(draft)){tell(g,"ADD A NOTE BEFORE SAVING");return;}
        Career prior=*p;Beat *old=p->songs+g->bank;
        bool reset=p->share&&p->single==g->bank+1&&
            (old->bpm!=draft->bpm||memcmp(old->row,draft->row,sizeof old->row));
        if(reset)p->share=0;
        *old=*draft;if(!commit_lab(g,prior))return;
        g->audition=false;page(g,LAB);
        tell(g,reset?"EDIT SAVED / SHARING TURNED OFF":"CUT %d SAVED",g->bank+1);return;
    }
    g->row=step_index(g->row,9,k&(UP|DOWN));
    bool changed=false;
    if(g->row==8){
        int bpm=draft->bpm+2*!!(k&RIGHT)-2*!!(k&LEFT);
        if(bpm>=76&&bpm<=148&&bpm!=draft->bpm){draft->bpm=bpm;changed=true;}
    }else{
        g->column=step_index(g->column,16,k&(LEFT|RIGHT));
        if(k&PLAY){
            unsigned bit=1u<<g->column;
            draft->row[g->row]^=bit;changed=true;
            bool cue=!g->audition&&(draft->row[g->row]&bit);
            if(cue)hit_pad(g->audio,g->row,draft->bpm);
            practice_cue(g,2,g->row,g->column,cue);
        }
    }
    if(k&LOAD){
        if(g->audition)g->audition=false;
        else if(!(g->audition=preview_beat(g->audio,draft,true)))tell(g,"AUDIO UNAVAILABLE");
    }else if(changed&&g->audition&&!preview_beat(g->audio,draft,false)){
        g->audition=false;tell(g,"PREVIEW STOPPED");
    }
}
bool lab_input(Game *g,unsigned k){
    if(g->page==SEQUENCE){edit_beat(g,k);return true;}
    if(g->page==LESSON){practice_track(g,k);return true;}
    if(g->page!=LAB&&g->page!=PUBLISH_CUT)return false;
    Career *p=&g->p;
    if(g->page==PUBLISH_CUT){
        g->row=step_index(g->row,3,k&(UP|DOWN));
        if(k&RUN){page(g,LAB);g->row=2;}
        else if(k&PLAY){
            if(g->row!=2&&!p->songs[g->bank].bpm){tell(g,"SAVE A BEAT IN THIS SLOT FIRST");return true;}
            Career prior=*p;p->single=g->row==2?0:g->bank+1;p->share=g->row==1;
            if(commit_lab(g,prior)){
                page(g,LAB);g->row=2;tell(g,p->share?"CUT %d / MATCH SHARING ON":"SAVED / SHARING OFF",p->single);
            }
        }
        return true;
    }
    if(k&RUN){page(g,EXPLORE);return true;}
    if(k&15)g->notice=0;
    if(k&(LEFT|RIGHT))g->lab_cue_kind=0;
    g->bank=step_index(g->bank,4,k&(LEFT|RIGHT));
    g->row=step_index(g->row,5,k&(UP|DOWN));
    Beat *b=p->songs+g->bank;
    if(k&LOAD){
        if(b->bpm){play_cut(g->audio,b,NULL,0);practice_cue(g,1,0,0,true);}
        else tell(g,"EMPTY SLOT");
    }
    if(k&PLAY)switch(g->row){
    case 0:
        g->draft=*b;
        if(!b->bpm)g->draft.bpm=((int[]){96,88,132})[p->machine%3];
        g->column=0;g->audition=false;page(g,SEQUENCE);break;
    case 1:
        g->drill=0;
        while(g->drill<11&&(p->lessons&(1u<<g->drill)))g->drill++;
        page(g,LESSON);break;
    case 2:page(g,PUBLISH_CUT);break;
    case 3:{
        if(!p->bag[2]){tell(g,"NEED A SAMPLE PACK FROM THE SHOP");break;}
        Career prior=*p;int pay=p->bag[3]?155:85;
        p->bag[2]--;p->cash+=pay;p->rep+=2;p->sales++;
        if(commit_lab(g,prior)){
            tell(g,"BEAT SOLD / PLUS %d CASH",pay);
            if(b->bpm)play_cut(g->audio,b,NULL,0);else phrase(g->audio,phrases[0],0);
        }
        break;
    }
    case 4:g->unpacked=false;page(g,EXPLORE);break;
    }
    return true;
}
