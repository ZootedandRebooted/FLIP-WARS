// SPDX-License-Identifier: GPL-3.0-only
#include "menu.h"
int decide(Menu *m,unsigned pressed,const District *d,const Actor *a){
    if(pressed&EXIT){
        m->active=!m->active;m->detail=false;m->choice=0;return NOTHING;
    }
    if(!m->active){
        if(pressed&PLAY){
            int door=doorway(d,a);
            if(door)return door<0?STEP_OUT:ENTER_ROOM;
            if(at_console(d))return TOGGLE;
            if(talk(d,a))return CHAT;
            return NOTHING;
        }
        return NOTHING;
    }
    if(pressed&RUN){
        if(m->detail)m->detail=false;else m->active=false;
        return NOTHING;
    }
    if(!m->detail){
        if(pressed&UP)m->row=(m->row+MENU_SIZE-1)%MENU_SIZE;
        if(pressed&DOWN)m->row=(m->row+1)%MENU_SIZE;
        if(pressed&PLAY){m->detail=true;m->choice=m->row==QUIT||m->row==NEW_STORY||m->row==RESTORE?1:0;}
        return NOTHING;
    }
    bool arrow=pressed&(UP|DOWN|LEFT|RIGHT);
    if(m->row==OPTIONS){
        if(pressed&(UP|DOWN))m->choice=(m->choice+(pressed&UP?2:1))%3;
        if(pressed&(LEFT|RIGHT|PLAY)){
            if(m->choice==2)m->mute_score=!m->mute_score;
            else if(m->choice)m->no_weather=!m->no_weather;else m->quiet=!m->quiet;
        }
    }else if(m->row==TRACKS&&(pressed&PLAY))return TOGGLE;
    else if(m->row==NEW_STORY||m->row==QUIT||m->row==SLOT||m->row==RESTORE){
        if(arrow)m->choice^=1;
        if(pressed&PLAY){
            m->detail=false;
            if(m->choice)return NOTHING;
            m->active=false;
            return m->row==NEW_STORY?BEGIN_STORY:m->row==SLOT?WRITE_SLOT:m->row==RESTORE?READ_SLOT:LEAVE;
        }
    }
    return NOTHING;
}
