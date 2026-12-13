// SPDX-License-Identifier: GPL-3.0-only
// One 16-step bar, three drums and five pitched pads. No audio uploads.
static bool bounce(Bed *out,const Beat *b,const char *name,int slot){
    if(b->bpm<76||b->bpm>148)return false;
    int step=RATE*15/b->bpm;
    out->frames=step*16;out->pcm=calloc(out->frames*2,sizeof *out->pcm);
    if(!out->pcm)return false;
    Osc bank;
    for(int i=0;i<2048;i++){
        double t=TAU*i/2048;
        bank.wave[0][i]=(int)(26800*sin(t)+5200*sin(t*2));
        bank.wave[1][i]=(int)(20700*sin(t)+7300*sin(t*2)+3040*sin(t*4));
        bank.wave[2][i]=(int)(18700*asin(sin(t)));
    }
    for(int i=0;i<16;i++){
        int time=i*step;
        for(int row=0;row<8;row++)if(b->row[row]&(1u<<i)){
            if(row<3)mix_hit(out,&bank,time,row==2?step:step*2,KICK+row,
                29+row*23,row==0?13600:row==1?10900:4150,row==2?-21:0);
            else{
                int note=36+((int[]){0,3,5,7,10})[row-3];
                mix_hit(out,&bank,time,step*2,BASS,note,5570,1);
                mix_hit(out,&bank,time,step*2,KEYS,note+24,5250,row*9-44);
            }
        }
    }
    // A registered ID is a sequence of up to ten distinct base-36 symbols.
    // One note per symbol, six scale degrees by six timing offsets. Different
    // names keep different musical signatures even on identical patterns.
    if(name)for(int k=0;k<10&&name[k];k++){
        int key=name[k]>='A'?name[k]-'A':26+name[k]-'0';
        int note=60+(int[]){0,3,5,7,10,12}[key%6];
        int t=(k+k/2)*step+step*(key/6)/7;
        mix_hit(out,&bank,t,step,slot%2?KEYS:LEAD,note,slot==0&&b->row[3]?3100:5490,k%2?-22:22);
    }
    return true;
}
bool preview_beat(Sound *s,const Beat *b,bool restart){
    if(!s||!s->device)return false;
    Bed rendered={0};if(!bounce(&rendered,b,NULL,0))return false;
    SDL_LockAudioDevice(s->device);
    Bed prior=s->bed[2];
    if(!restart&&prior.frames){
        rendered.pos=(int)((int64_t)prior.pos*rendered.frames/prior.frames);
        rendered.gain=prior.gain;
        for(int i=0;i<480;i++)for(int j=0;j<2;j++){
            int now=(rendered.pos+i)%rendered.frames*2+j;
            int then=(prior.pos+i)%prior.frames*2+j;
            rendered.pcm[now]=(rendered.pcm[now]*i+prior.pcm[then]*(480-i))/480;
        }
    }
    if(restart&&s->pos<s->length){
        int left=s->length-s->pos;
        for(int i=0;i<left&&i<240;i++)
            s->phrase[s->pos+i]=(int16_t)(s->phrase[s->pos+i]*(240-i)/240);
        if(left>240)s->length=s->pos+240;
    }
    s->bed[2]=rendered;SDL_UnlockAudioDevice(s->device);free(prior.pcm);return true;
}
int beat_head(Sound *s){
    if(!s||!s->device)return -1;
    SDL_LockAudioDevice(s->device);
    Bed *b=s->bed+2;int pos=b->frames?b->pos*16/b->frames:-1;
    SDL_UnlockAudioDevice(s->device);return pos;
}
// Cue the exact drum or key being written while the transport is stopped.
void hit_pad(Sound *s,int row,int bpm){
    if(!s||!s->device||row<0||row>=8)return;
    Beat hit={.bpm=bpm};hit.row[row]=1;
    Bed b={0};if(!bounce(&b,&hit,NULL,0))return;
    int frames=b.frames/8;
    for(int i=0;i<frames;i++)b.pcm[i]=(int16_t)((b.pcm[2*i]+b.pcm[2*i+1])*s->volume/200);
    SDL_LockAudioDevice(s->device);
    int16_t *prior=s->phrase;
    int tail=s->length-s->pos;
    for(int i=0;i<tail&&i<240;i++)
        b.pcm[i]=(int16_t)((b.pcm[i]*i+prior[s->pos+i]*(240-i))/240);
    s->phrase=b.pcm;s->length=frames;s->pos=0;
    SDL_UnlockAudioDevice(s->device);free(prior);
}
void play_cut(Sound *s,const Beat *beat,const char *name,int slot){
    if(!s||!s->device)return;
    unsigned seed=941u;
    if(name)for(const char *c=name;*c;c++)seed=seed*31u+(unsigned char)*c;
    Beat choice={.bpm=104+slot*7,.row={0x4241,0x1010,0x5555}};
    if(!beat||!beat->bpm){
        choice.row[0]|=1u<<((seed+slot*3)%14+1);
        choice.row[2]^=(seed>>(5*slot))&0xaaaau;
        for(int i=0;i<4;i++)choice.row[3+((seed>>(5*i))+slot)%5]|=1u<<(i*4+(slot%2));
        beat=&choice;
    }
    Bed b={0};if(!bounce(&b,beat,name,slot))return;
    for(int i=0;i<b.frames;i++){
        int v=(b.pcm[2*i]+b.pcm[2*i+1])*s->volume/200;
        if(i<192)v=v*i/192;
        if(b.frames-i<576)v=v*(b.frames-i)/576;
        b.pcm[i]=(int16_t)v;
    }
    SDL_LockAudioDevice(s->device);int16_t *prior=s->phrase;
    s->phrase=b.pcm;s->length=b.frames;s->pos=0;
    SDL_UnlockAudioDevice(s->device);free(prior);
}
