// SPDX-License-Identifier: GPL-3.0-only
#ifndef FW_PAD_H
#define FW_PAD_H
#include <SDL.h>
#include "world.h"

typedef struct {
    SDL_Joystick *device;
    unsigned hat,buttons,stick_mask,stick;
    bool has_stick;
} Pad;

// The Brick Pro exposes ABS_X and ABS_Y as raw SDL axes 0 and 1.
// Hold one cardinal at a time. A lower release threshold filters drift,
// and a lead over the current axis prevents jitter near a diagonal.
static inline unsigned left_stick(unsigned previous,Sint16 x,Sint16 y){
    enum { ENGAGE=11000, RELEASE=7500, LEAD=3000 };
    int ax=x<0?-(int)x:x,ay=y<0?-(int)y:y;
    unsigned horizontal=x<0?SDL_HAT_LEFT:SDL_HAT_RIGHT;
    unsigned vertical=y<0?SDL_HAT_UP:SDL_HAT_DOWN;
    if(previous==horizontal&&ax>=RELEASE&&(ay<ENGAGE||ay<=ax+LEAD))return previous;
    if(previous==vertical&&ay>=RELEASE&&(ax<ENGAGE||ax<=ay+LEAD))return previous;
    if(ax<ENGAGE&&ay<ENGAGE)return SDL_HAT_CENTERED;
    return ax>=ay?horizontal:vertical;
}
static inline unsigned decode(Pad *p,const Config *c,unsigned hat,uint32_t keys,Sint16 x,Sint16 y){
    p->stick=left_stick(p->stick,x,y);
    p->stick_mask|=p->stick;
    p->hat|=hat;
    unsigned h=hat?hat:p->stick;
    unsigned u=0;
    if(h&SDL_HAT_LEFT)u|=LEFT;
    if(h&SDL_HAT_RIGHT)u|=RIGHT;
    if(h&SDL_HAT_UP)u|=UP;
    if(h&SDL_HAT_DOWN)u|=DOWN;
    if(keys&(1u<<c->sound))u|=PLAY;
    if(keys&(1u<<c->dash))u|=RUN;
    // Button 7 (X) is deliberately unbound, including in menus.
    if(keys&(1u<<c->load))u|=LOAD;
    if(keys&(1u<<c->exit))u|=EXIT;
    p->buttons|=u&~15u;
    return u;
}
static inline unsigned read_pad(Pad *p,const Config *c,uint32_t down){
    SDL_Joystick *d=p->device;
    if(!d||!SDL_JoystickGetAttached(d)){p->stick=0;return 0;}
    int n=SDL_JoystickNumButtons(d);
    for(int i=0;i<n&&i<32;i++)if(SDL_JoystickGetButton(d,i))down|=1u<<i;
    Sint16 x=p->has_stick?SDL_JoystickGetAxis(d,0):0;
    Sint16 y=p->has_stick?SDL_JoystickGetAxis(d,1):0;
    return decode(p,c,SDL_JoystickGetHat(d,0),down,x,y);
}
#endif
