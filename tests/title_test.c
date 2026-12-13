// SPDX-License-Identifier: GPL-3.0-only
// Drive the real callback without waiting for wall-clock playback.
#include "../src/sound.c"
#include <assert.h>
int main(void){
    assert(SDL_Init(SDL_INIT_AUDIO)==0);
    Sound s;
    assert(open_sound(&s,50,"content/check.beat"));
    SDL_PauseAudioDevice(s.device,1);
    assert(s.title&&s.title_frames==RATE*40);
    int16_t pcm[1024];
    int bars[11],high=0;
    title_music(&s,true);
    for(int frame=0;frame<s.title_frames;frame+=512){
        stream(&s,(Uint8 *)pcm,sizeof pcm);
        for(int i=0;i<1024;i++){
            if(frame>=FADE)assert(pcm[i]==s.title[frame*2+i]/2);
            if(abs(pcm[i])>high)high=abs(pcm[i]);
        }
    }
    assert(s.title_pos==0&&s.title_emitted>RATE*39&&high>8000&&high<12500);
    stream(&s,(Uint8 *)pcm,sizeof pcm);
    for(int i=0;i<1024;i++)assert(pcm[i]==s.title[i]/2);
    title_bars(&s,bars);
    int sum=0;
    for(int i=0;i<11;i++)sum+=bars[i];
    assert(sum>0);
    assert(toggle_sound(&s)==0);
    for(int j=0;j<3;j++)stream(&s,(Uint8 *)pcm,sizeof pcm);
    assert(s.title_pos==0&&s.title_gain==0);
    for(int i=0;i<1024;i++)assert(!pcm[i]);
    title_bars(&s,bars);
    for(int i=0;i<11;i++)assert(!bars[i]);
    assert(toggle_sound(&s)==1);
    stream(&s,(Uint8 *)pcm,sizeof pcm);
    assert(s.title_pos==512);
    title_music(&s,false);
    for(int j=0;j<3;j++)stream(&s,(Uint8 *)pcm,sizeof pcm);
    assert(!s.playing&&!s.title_gain);
    assert(toggle_sound(&s)==1);
    stream(&s,(Uint8 *)pcm,sizeof pcm);
    assert(memcmp(s.samples,pcm,sizeof pcm)==0);
    assert(!toggle_sound(&s));
    for(int mode=1;mode<=2;mode++){
        soundtrack(&s,mode);
        Bed *b=s.bed+mode-1;
        int peak=0;
        for(int j=0;j<b->frames;j+=512){
            stream(&s,(Uint8 *)pcm,sizeof pcm);
            for(int k=0;k<1024;k++)if(abs(pcm[k])>peak)peak=abs(pcm[k]);
        }
        assert(b->nonzero>(unsigned)b->frames*9/10&&peak>4500&&peak<16000);
        printf("PASS score %d stereo peak=%d nonzero=%llu\n",mode,peak,b->nonzero);
        phrase(&s,(int[]){99,35,0,2,4,6,2,1,3,0},0);
        stream(&s,(Uint8 *)pcm,sizeof pcm);assert(b->gain==190);
        for(int j=0;j<200;j++)stream(&s,(Uint8 *)pcm,sizeof pcm);
        assert(b->gain==2048);
    }
    soundtrack(&s,0);
    for(int j=0;j<6;j++)stream(&s,(Uint8 *)pcm,sizeof pcm);
    for(int i=0;i<1024;i++)assert(!pcm[i]);
    Beat home={.bpm=92,.row={0x4101,0x1010,0x5555,0x1002}};
    for(int i=0;i<8;i++){
        hit_pad(&s,i,92);int peak=0;
        for(int k=0;k<s.length;k++)if(abs(s.phrase[k])>peak)peak=abs(s.phrase[k]);
        assert(peak>300);
    }
    assert(preview_beat(&s,&home,true));soundtrack(&s,LAB_MUSIC);
    for(int i=0;i<127;i++)stream(&s,(Uint8 *)pcm,sizeof pcm);
    assert(s.bed[2].nonzero>0&&beat_head(&s)>0);
    int column=beat_head(&s);home.bpm=148;
    assert(preview_beat(&s,&home,false)&&abs(beat_head(&s)-column)<=1);
    for(int i=0;i<4;i++){
        play_cut(&s,&home,"PRODUCER1A",i);
        int n=s.length;int16_t *first=malloc(sizeof *first*n);assert(first);
        memcpy(first,s.phrase,sizeof *first*n);
        play_cut(&s,&home,"PRODUCER1B",i);
        assert(s.length==n&&memcmp(first,s.phrase,sizeof *first*n));
        play_cut(&s,&home,"PRODUCER1A",i);
        assert(s.length==n&&!memcmp(first,s.phrase,sizeof *first*n));free(first);
    }
    puts("PASS eight audible pads, seamless tempo position and distinct repeatable signatures on all four moves");
    close_sound(&s);
    SDL_Quit();
    puts("PASS Last Train stereo loop, meter, mute, resume, fade and Curbside isolation");
    return 0;
}
