// SPDX-License-Identifier: GPL-3.0-only
// Original eight-bar arrangements. Each club has a chord progression,
// drum pocket and lead hook. The performer changes the key, phrasing,
// responses, fills and instrumentation. The audio thread only reads PCM.
typedef struct {
    int bpm,root,swing;
    int changes[4],hook[8];
    const char *kick,*clap,*hats,*stabs;
} SetChart;
static const SetChart charts[]={
    {96,36,13,{0,5,0,7},{3,7,10,12,7,3,2,0},"x..x..x...x...x.","....x.......x...","x.x.x.xx..x.x.x.",".x....x....x...."},
    {134,34,6,{0,0,7,5},{12,7,10,3,5,3,2,0},"x.....x.x..x....","....x....x..x...","x.xxxx..x.xx..xx","x..x......x..x.."},
    {83,38,19,{0,8,3,5},{7,10,12,15,14,10,7,5},"x......x..x..x..","....x.......x...","x.x.x.x.x.x.xx..","x........x......"},
    {119,32,0,{0,3,8,7},{0,12,7,3,0,12,10,2},"x...x...x...x...","....x.......x...","..x...x...x...xx","..x...x...x...x."},
    {76,35,9,{0,5,8,5},{5,3,0,7,3,5,10,7},"x.........x....x","........x.......","x.xx..x.x.x...x.","..x...x...x...x."},
    {102,37,21,{0,5,3,8},{10,14,15,7,5,3,2,7},"x..x...x..x.....","....x.......x..x","x.xxx.x.x.xxx.x.","x.....x......x.."},
    {143,33,4,{0,0,1,7},{0,7,1,0,12,7,1,3},"x....x.x...x..x.","........x.......","x.xx..x.x.x.xxx.","x....x......x..."},
    {110,36,3,{0,8,5,7},{0,3,7,12,10,7,5,2},"x.....x.x.....x.","....x.......x...","x.x.x.x.x.xx..x.","x.......x..x...."},
    {108,38,11,{0,3,5,7},{12,10,7,3,5,7,10,12},"x..x..x..x....x.","....x.......x...","x.x.xx..x.x.x.xx","x.....x....x...."}
};
static unsigned signature(int n,int kind,int id,const char *name){
    unsigned key=2166136261u;
    for(;*name;name++)key=(key^(unsigned char)*name)*16777619u;
    return ((key^(unsigned)(kind*347+id*97))&0xffffff00u)|((unsigned)n+1);
}
static int tempo(unsigned sig){
    return charts[(sig&255)-1].bpm+(int)((sig>>8)%9)-4;
}
int set_bpm(int n,int kind,int id,const char *name){
    return tempo(signature(n,kind,id,name));
}
// Table oscillators keep the cost of building a fresh mix bounded on the Brick.
typedef struct {int wave[4][2048];} Osc;
static void mix_hit(Bed *b,const Osc *osc,int at,int len,int part,int midi,int vol,int pan){
    unsigned step=(unsigned)(pitch(midi)*4294967296./RATE),phase=0,random=at+18u;
    unsigned bend=14700000;
    int channel[2]={100-pan,100+pan},prev=0;
    int decay=(int[]){7,3,6,30,37,158,8,5}[part];
    int pos=at%b->frames;
    int amp=vol*65536;
    for(int i=0;i<len;i++){
        int a=amp>>16;
        if(!a)break;
        if(i<160)a=a*i/160;
        if(len-i<540)a=a*(len-i)/540;
        int x;
        if(part==HAT||part==SNARE){
            random=random*1664525u+1013904223u;
            int noise=(int)(random>>16)-32768;
            x=part==HAT?(noise-prev)/2:(noise*2+osc->wave[0][phase>>21])/3;
            prev=noise;
        }else if(part==KICK){
            x=osc->wave[0][phase>>21];phase+=bend;bend-=bend>>9;
        }else x=osc->wave[part==KEYS?1:part==BASS?0:part==LEAD?2:part==6?3:1][phase>>21];
        int v=x*a/32768;
        for(int j=0;j<2;j++){
            int k=pos*2+j,val=b->pcm[k]+v*channel[j]/100;
            b->pcm[k]=(int16_t)(val>29800?29800:val< -29800?-29800:val);
        }
        if(++pos==b->frames)pos=0;
        phase+=step; amp-=(amp>>16)*decay;
    }
}
static bool cut_set(Bed *b,unsigned sig){
    int n=(sig&255)-1;
    const SetChart *c=charts+n;
    int grid=RATE*15/tempo(sig),shift=(int)((sig>>15)%5)-2;
    int timbre=(sig>>17)%3;
    b->frames=grid*128;b->pcm=calloc(2*b->frames,sizeof *b->pcm);
    if(!b->pcm)return false;
    Osc bank;
    for(int i=0;i<2048;i++){
        double t=TAU*i/2048;
        bank.wave[0][i]=(int)(27100*sin(t)+4300*sin(2*t));
        bank.wave[1][i]=(int)(21500*sin(t)+7300*sin(2*t)+2900*sin(5*t));
        bank.wave[2][i]=(int)(17100*asin(sin(t))+4200*sin(3*t));
        bank.wave[3][i]=(int)(13200*sin(t)+11100*sin(3*t)+6400*sin(4*t));
    }
    for(int bar=0;bar<8;bar++){
        int root=c->root+shift,chord=c->changes[bar%4];
        bool major=chord==8||chord==3||chord==1;
        int tones[]={0,major?4:3,7,major?11:10};
        for(int j=0;j<16;j++){
            int t=(16*bar+j)*grid+(j%2?grid*c->swing/100:0);
            bool fillbar=bar%4==3,breakdown=bar==7&&j>=12;
            if(!breakdown&&(c->kick[j]=='x'||(bar%2&&j==((sig>>11)%2?11:7)))){
                mix_hit(b,&bank,t,RATE/3,KICK,29,13100,0);
                mix_hit(b,&bank,t+106,grid*(n==4?6:3),BASS,root+chord+(j==14?7:0),8200,0);
            }
            if(c->clap[j]=='x'||(fillbar&&j>12&&j%2)){
                mix_hit(b,&bank,t+164,RATE/4,SNARE,51+n,j>12?4600:10200,4);
                mix_hit(b,&bank,t+741,RATE/5,SNARE,62,4200,-28);
            }
            if(!breakdown&&(c->hats[j]=='x'||(bar==5&&j>9)))
                mix_hit(b,&bank,t,grid,HAT,78,j%4==2?4500:2650,j%3?25:-29);
            if(c->stabs[j]=='x')for(int z=0;z<4;z++)
                mix_hit(b,&bank,t+z*113,grid*(n==2||n==7?7:3),KEYS,root+chord+12+tones[z],2460,-30+20*z);
            int k=j/4;
            if(j%4==(int)((sig>>(8+k*3))&3)&&!(bar==3&&k>1)){
                int index=(k+4*(bar%2)+(bar>=4?2:0)+(int)(sig>>29))%8;
                int note=root+36+c->hook[index]-(bar==6?12:0);
                if(bar==7&&k==3)note=root+36;
                int voice=timbre==0?LEAD:timbre==1?6:KEYS;
                mix_hit(b,&bank,t,grid*(bar%2?3:2),voice,note,4890,-13);
                mix_hit(b,&bank,t+grid*3,grid*2,voice,note,n==4?2370:1470,57);
                if(bar>=4&&k%2)mix_hit(b,&bank,t+grid,grid*2,LEAD,note-12,2580,16);
            }
        }
    }
    return true;
}
void producer_set(Sound *s,int n,int kind,int id,const char *name){
    if(!s||!s->device||n<0||n>8)return;
    unsigned sig=signature(n,kind,id,name);
    if(sig==s->arrangement)return;
    Bed next={0};
    if(!cut_set(&next,sig))return;
    SDL_LockAudioDevice(s->device);
    Bed old=s->bed[1];next.nonzero=old.nonzero;
    // Keep a short tail of the outgoing track if two sets are back to back.
    if(old.gain)for(int i=0;i<2048;i++)for(int j=0;j<2;j++){
        int idx=(old.pos+i)%old.frames*2+j;
        next.pcm[i*2+j]=(next.pcm[i*2+j]*i+old.pcm[idx]*(2048-i))/2048;
    }
    next.gain=old.gain;
    s->bed[1]=next;s->arrangement=sig;
    SDL_UnlockAudioDevice(s->device);free(old.pcm);
}
void pad_note(Sound *s,char key,int n){
    if(!s||!s->device)return;
    int frames=RATE/5;
    int16_t *wave=malloc(frames*sizeof *wave);if(!wave)return;
    double freq=pitch(24+charts[n].root+(key=='L'?0:key=='U'?3:key=='R'?7:10));
    for(int i=0;i<frames;i++){
        double t=i/(double)RATE,p=TAU*freq*t;
        wave[i]=(int16_t)(s->volume*137*(sin(p)+.28*sin(2*p))*edge(t,.2)*exp(-12*t));
    }
    SDL_LockAudioDevice(s->device);
    int16_t *old=s->phrase;s->phrase=wave;s->pos=0;s->length=frames;
    SDL_UnlockAudioDevice(s->device);free(old);
}
