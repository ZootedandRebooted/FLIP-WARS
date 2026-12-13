// SPDX-License-Identifier: GPL-3.0-only
#ifndef FW_MENU_H
#define FW_MENU_H
#include "district.h"
enum { PRODUCER,TRACKS,BAG,MAP,BADGES,SLOT,RESTORE,OPTIONS,NEW_STORY,QUIT,MENU_SIZE };
enum { NOTHING,TOGGLE,WRITE_SLOT,READ_SLOT,LEAVE,ENTER_ROOM,STEP_OUT,CHAT,BEGIN_STORY };
typedef struct {
    bool active,detail,quiet,no_weather,mute_score;
    int row,choice;
} Menu;
int decide(Menu *m,unsigned pressed,const District *d,const Actor *a);
#endif
