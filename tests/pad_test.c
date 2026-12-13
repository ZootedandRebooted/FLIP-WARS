// SPDX-License-Identifier: GPL-3.0-only
#include "pad.h"
#include <assert.h>
#include <stdio.h>

static const Config config={6,5,7,8,14,50};
static unsigned position(Pad *pad,int x,int y){
    return decode(pad,&config,0,0,(Sint16)x,(Sint16)y);
}
static void directions(void){
    Pad p={0},hat={0};
    for(int v=-10000;v<=10000;v+=100)assert(!position(&p,v,1000));
    assert(position(&p,0,-32768)==UP);
    assert(position(&p,0,-8000)==UP);
    assert(!position(&p,0,-7000));
    assert(position(&p,32000,0)==RIGHT);
    assert(position(&p,23000,-23800)==RIGHT);
    assert(position(&p,19100,-25000)==UP);
    assert(position(&p,0,32767)==DOWN);
    assert(position(&p,-32768,500)==LEFT);
    assert(!decode(&p,&config,0,1u<<7,0,0));
    assert(decode(&p,&config,SDL_HAT_DOWN,1u<<5,-32768,0)==(DOWN|RUN));
    assert(!position(&p,0,0));
    assert(p.hat==SDL_HAT_DOWN&&p.stick_mask==15);
    int axes[][3]={{-22000,0,SDL_HAT_LEFT},{22000,0,SDL_HAT_RIGHT},
                   {0,-22000,SDL_HAT_UP},{0,22000,SDL_HAT_DOWN}};
    for(int i=0;i<4;i++)for(int mask=0;mask<32;mask++){
        unsigned keys=((mask&15)<<5)|((mask&16)<<10);
        assert(decode(&p,&config,0,keys,axes[i][0],axes[i][1])==
               decode(&hat,&config,axes[i][2],keys,0,0));
    }
    unsigned old=0,presses=0;
    for(int i=0;i<100;i++){
        unsigned current=position(&p,300,(i==60)?0:(i%20?14100:12700));
        if(current&~old)presses++;
        old=current;
    }
    assert(presses==2);
    puts("PASS left stick, D-pad parity, buttons, dead zone, diagonal stability and release");
}
int main(void){
    directions();
    // This virtual joystick lives only in SDL's desktop test process.
    assert(SDL_Init(SDL_INIT_JOYSTICK)==0);
    int id=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,4,18,1);
    if(id<0){printf("SKIP SDL virtual joystick unavailable: %s\n",SDL_GetError());SDL_Quit();return 0;}
    Pad p={.device=SDL_JoystickOpen(id),.has_stick=true};
    assert(p.device);
    assert(!SDL_JoystickSetVirtualAxis(p.device,2,-32768));
    assert(!SDL_JoystickSetVirtualAxis(p.device,3,32767));
    SDL_JoystickUpdate();assert(!read_pad(&p,&config,0));
    assert(!SDL_JoystickSetVirtualAxis(p.device,0,25000));
    assert(!SDL_JoystickSetVirtualButton(p.device,5,1));
    SDL_JoystickUpdate();
    assert(read_pad(&p,&config,1u<<6)==(RIGHT|RUN|PLAY));
    assert(!SDL_JoystickSetVirtualHat(p.device,0,SDL_HAT_UP));
    SDL_JoystickUpdate();assert(read_pad(&p,&config,0)==(UP|RUN));
    assert(!SDL_JoystickSetVirtualHat(p.device,0,0));
    assert(!SDL_JoystickSetVirtualAxis(p.device,0,0));
    assert(!SDL_JoystickSetVirtualAxis(p.device,1,-26000));
    SDL_JoystickUpdate();assert(read_pad(&p,&config,0)==(UP|RUN));
    assert(!SDL_JoystickDetachVirtual(id));SDL_JoystickUpdate();
    assert(!read_pad(&p,&config,0)&&!p.stick);
    SDL_JoystickClose(p.device);SDL_Quit();
    puts("PASS SDL joystick poll, left axes only, D-pad override, buttons and disconnect");
    return 0;
}
