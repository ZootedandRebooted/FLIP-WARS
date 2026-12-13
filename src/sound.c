// SPDX-License-Identifier: GPL-3.0-only
#include "sound.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RATE 48000
#define FADE 960
#define TAU 6.28318530718
static double pitch(int n) {return 440.0*exp2((n-69)/12.0);}
static double edge(double t,double d) {return fmin(1.,t*320)*fmin(1.,(d-t)*120);}
// An original swung two-bar loop. Render once, then the callback only copies PCM.
static bool synth(Sound *s,int volume,const char *path) {
    int bpm,notes[64]; FILE *f=fopen(path,"r");
    if(!f) return false;
    bool ok=fscanf(f,"%3d",&bpm)==1&&bpm>=65&&bpm<=150;
    for(int i=0;i<64&&ok;i++) ok=fscanf(f,"%3d",&notes[i])==1&&notes[i]>=0&&notes[i]<=96;
    fclose(f);
    if(!ok) return false;
    int beat=(RATE*60/bpm)/4;
    s->frames=32*beat;
    s->samples=calloc((size_t)s->frames*2,sizeof(int16_t));
    if(!s->samples) return false;
    unsigned seed=3;
    double prev=0;
    for(int j=0;j<32;j++){
        int start=j*beat+(j%2?beat/6:0);
        int kick=notes[j], key=notes[32+j];
        for(int k=0;k<beat*6;k++){
            double t=k/(double)RATE, a=t*TAU;
            seed=1664525u*seed+1013904223u;
            double noise=((seed>>8)/8388608.)-1.0;
            double hat=(noise-prev)*exp(-t*(j%8==6?22:86))*(j%2?.027:.060);
            prev=noise;
            double snare=(j%8==4)?(.24*noise+.14*sin(179*a))*exp(-t*18):0;
            double drum=kick?.48*sin(51*a+28*(1-exp(-43*t)))*exp(-t*12):0;
            double bass=kick?.195*sin(pitch(kick)*a)*exp(-t*5)*edge(t,beat*6./RATE):0;
            double p=pitch(key)*a;
            double keys=key?.09*(sin(p)+.45*sin(p*1.499)+.38*sin(p*1.1892)+.23*sin(2.006*p))
                            *exp(-t*4.6)*edge(t,beat*6./RATE):0;
            double mix=(drum+bass+snare)*volume*230.;
            for(int c=0;c<2;c++){
                int idx=((start+k)%s->frames)*2+c;
                double v=s->samples[idx]+mix+(keys*(c?1:.83)+hat*(c?.8:1))*volume*230.;
                s->samples[idx]=(int16_t)fmax(-32000,fmin(32000,v));
            }
        }
    }
    return true;
}
#include "score.inc"
static void stream(void *ctx,Uint8 *out,int len) {
    Sound *s=ctx;
    int16_t *dst=(int16_t *)out;
    Ambience a=s->targets;
    int levels[]={a.studio,a.train,a.road_l,a.road_r,a.rain,a.crowd};
    int peak=0;
    for(int k=0;k<6;k++)s->gain[k]+=(levels[k]-s->gain[k]>2?2:levels[k]-s->gain[k]<-2?-2:levels[k]-s->gain[k]);
    int *g=s->gain;
    for(int i=0;i<len/4;i++){
        int l=0,r=0;
        // The menu has its own clock. Keep the room and street on Curbside.
        if(s->title&&(s->title_gain||(s->title_mode&&s->playing))){
            if(s->title_mode&&s->playing){
                if(s->title_gain<FADE)s->title_gain++;
            }else s->title_gain--;
            int gain=s->title_gain*s->volume;
            int j=s->title_pos*2;
            l=(int)((int64_t)s->title[j]*gain/(FADE*100));
            r=(int)((int64_t)s->title[j+1]*gain/(FADE*100));
            if(!s->title_gain||++s->title_pos==s->title_frames)s->title_pos=0;
            if(abs(l)>peak)peak=abs(l);
            s->title_emitted+=!!(l||r);
        }
        if(s->playing&&(!s->title_mode||!s->title)){
            l+=s->samples[s->index*2];r+=s->samples[s->index*2+1];
            if(abs(l)>peak)peak=abs(l);
            s->emitted++;s->nonzero+=!!(l||r);
            if(++s->index==s->frames)s->index=0;
        }
        backing(s,&l,&r);
        if(s->pos<s->length){
            int sample=s->phrase[s->pos++];
            l+=sample;r+=sample;
            if(abs(sample)>peak)peak=abs(sample);
        }
        // The interior bass bleeds through a one-pole filter. Engine noise follows passing traffic.
        int n=s->phase;
        s->seed=1664525u*s->seed+1013904223u;
        int hiss=(int)(s->seed>>16)-32768;
        s->noise+=(hiss-s->noise)/9;
        s->rumble+=(s->noise-s->rumble)/115;
        s->studio_filter+=(s->samples[n*2]-s->studio_filter)/28;
        int street=s->rumble*g[1]/168+s->noise*g[4]/1950+s->noise*g[5]/2500;
        int ambient=s->studio_filter*g[0]/540;
        int car=s->rumble+s->noise/12;
        l+=ambient+(street+car*g[2]/215)*s->volume/84;
        r+=ambient+(street+car*g[3]/215)*s->volume/84;
        dst[i*2]=l>32000?32000:l< -32000?-32000:l;
        dst[i*2+1]=r>32000?32000:r< -32000?-32000:r;
        if(++s->phase==s->frames)s->phase=0;
    }
    s->meter=peak;
}
void set_ambience(Sound *s,Ambience v){
    if(!s->device)return;
    SDL_LockAudioDevice(s->device);s->targets=v;SDL_UnlockAudioDevice(s->device);
}
bool open_sound(Sound *s,int volume,const char *score) {
    *s=(Sound){.seed=956,.volume=volume};
    if(!synth(s,volume,score)){SDL_SetError("Cannot render check.beat");return false;}
    if(!arrange(s->bed,0)||!arrange(s->bed+1,1)){
        close_sound(s);SDL_SetError("Cannot allocate music");return false;
    }
    SDL_AudioSpec wav;
    Uint8 *data=NULL;
    Uint32 bytes=0;
    if(SDL_LoadWAV("content/title.wav",&wav,&data,&bytes)){
        if(wav.format==AUDIO_S16SYS&&wav.channels==2&&wav.freq==RATE&&bytes%4==0&&bytes>=4096){
            s->title=(int16_t *)data;
            s->title_frames=(int)(bytes/4);
        }else SDL_FreeWAV(data);
    }
    if(!s->title)fprintf(stderr,"Title audio unavailable, using Curbside\n");
    SDL_AudioSpec spec={.freq=RATE,.format=AUDIO_S16SYS,.channels=2,.samples=512,
                        .callback=stream,.userdata=s};
    s->device=SDL_OpenAudioDevice(NULL,0,&spec,NULL,0);
    if(!s->device) return false;
    SDL_PauseAudioDevice(s->device,0);
    return true;
}
void title_music(Sound *s,bool enabled){
    if(!s||!s->device)return;
    SDL_LockAudioDevice(s->device);
    s->title_mode=enabled;
    s->playing=enabled;
    s->index=0;
    if(enabled)s->title_pos=s->title_gain=0;
    SDL_UnlockAudioDevice(s->device);
}
// Sample eleven frequency bands around the actual playhead. The song is
// immutable after loading, so all analysis can run outside the audio lock.
void title_bars(Sound *s,int bars[11]){
    memset(bars,0,11*sizeof *bars);
    if(!s||!s->device||!s->title||!s->volume)return;
    SDL_LockAudioDevice(s->device);
    int pos=s->title_pos;
    bool on=s->title_mode&&s->playing;
    SDL_UnlockAudioDevice(s->device);
    if(!on)return;
    static const int freq[11]={65,110,165,215,330,445,620,880,1280,2400,4500};
    for(int b=0;b<11;b++){
        double coeff=2*cos(TAU*freq[b]/RATE),p=0,q=0;
        int j=pos;
        for(int k=0;k<1024;k++){
            if(!j)j=s->title_frames;
            double v=s->title[2*--j]/32768.+coeff*p-q;
            q=p;p=v;
        }
        bars[b]=(int)fmin(24,5.7*log1p(sqrt(fmax(0,p*p+q*q-coeff*p*q))*(.46+b*.18)));
    }
}
int toggle_sound(Sound *s){
    if(!s->device) return -1;
    SDL_LockAudioDevice(s->device);
    int value=s->playing=!s->playing;
    if(!value) s->index=0;
    SDL_UnlockAudioDevice(s->device);
    return value;
}
int sound_meter(Sound *s) {
    if(!s->device) return 0;
    SDL_LockAudioDevice(s->device); int n=s->meter; SDL_UnlockAudioDevice(s->device);
    return n;
}
void close_sound(Sound *s){
    if(s->device) SDL_CloseAudioDevice(s->device);
    if(s->title)SDL_FreeWAV((Uint8 *)s->title);
    for(int i=0;i<2;i++){free(s->bed[i].pcm);s->bed[i].pcm=NULL;}
    free(s->samples);free(s->phrase);
    s->device=0;s->title=s->samples=s->phrase=NULL;
}
// Original half-bar arrangements. Prepare the new voice before swapping buffers.
void phrase(Sound *s,const int *notes,int accent){
    if(!s||!s->device)return;
    int step=RATE*15/notes[0],len=step*8;
    int16_t *pcm=calloc((size_t)len,sizeof *pcm);if(!pcm)return;
    unsigned seed=617u;
    for(int j=0;j<8;j++){
        double key=pitch(notes[1]+notes[j+2]+24),bass=pitch(notes[1]+notes[j+2]%7);
        for(int n=0;n<step;n++){
            double t=(double)n/RATE,u=t*TAU;
            seed=seed*1664525u+1013904223u;
            double noise=(int)(seed>>16)/32768.-1;
            double v=.18*(sin(key*u)+.3*sin(key*1.498*u))*exp(-t*15)+.19*sin(bass*u);
            if(j==0||j==3||j==6)v+=.43*sin(58*u+15*(1-exp(-60*t)))*exp(-t*17);
            v+=noise*((j==4?.34:.07)+accent*.06)*exp(-t*(j==4?18:75));
            v*=edge(t,(double)step/RATE)*s->volume*(accent?320:240);
            pcm[j*step+n]=(int16_t)fmax(-30000,fmin(30000,v));
        }
    }
    SDL_LockAudioDevice(s->device);
    int16_t *old=s->phrase;s->phrase=pcm;s->pos=0;s->length=len;
    SDL_UnlockAudioDevice(s->device);free(old);
}
