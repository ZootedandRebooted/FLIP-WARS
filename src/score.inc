// SPDX-License-Identifier: GPL-3.0-only
// "Corner Store" and "Top Bill". Eight bars each. Build two stereo masters
// once so the audio callback only has to mix, duck and advance the playheads.
enum Voice {KEYS,BASS,LEAD,KICK,SNARE,HAT};
static void voice(Bed *b,int when,int length,int kind,int note,int level,int pan){
    unsigned seed=0xa361du+when;
    double step=TAU*pitch(note)/RATE;
    double decay=1.-(double[]){3.2,1.1,2.7,13,18,74}[kind]/RATE;
    double env=level,phase=0,bend=0.135,prev=0;
    for(int i=0;i<length;i++){
        double x;
        if(kind>=SNARE){
            seed=1664525u*seed+1013904223u;
            double white=((int)(seed>>16)-32768)/32768.;
            x=kind==HAT?(white-prev)*.64:white*.68+sin(phase)*.47;
            prev=white;
        }else if(kind==KICK){
            x=sin(phase);
            phase+=bend;bend*=.9987;
        }else if(kind==BASS)x=sin(phase)+.23*sin(phase*2)+.09*sin(phase*3);
        else if(kind==LEAD)x=asin(sin(phase))*.59+.21*sin(phase*3.01);
        else x=sin(phase)+.21*sin(phase*2.002)+.14*sin(phase*3.99);
        double sample=x*env;
        int attack=kind>=KICK?36:240;
        if(i<attack)sample*=i/(double)attack;
        if(length-i<600)sample*=(length-i)/600.;
        int idx=(when+i)%b->frames*2;
        for(int j=0;j<2;j++){
            int mixed=b->pcm[idx+j]+(int)(sample*(100+(j?pan:-pan))/100.);
            b->pcm[idx+j]=mixed>29000?29000:mixed< -29000?-29000:mixed;
        }
        phase+=step;env*=decay;
    }
}
static bool arrange(Bed *b,int fight){
    int grid=RATE*15/(fight?104:90);
    b->frames=grid*128;
    b->pcm=calloc(b->frames*2,sizeof *b->pcm);
    if(!b->pcm)return false;
    static const int chords[2][4][5]={
        {{38,53,57,60,64},{34,53,57,60,62},{36,55,58,62,64},{33,52,55,60,62}},
        {{36,51,55,58,62},{36,51,55,58,65},{32,51,55,58,60},{31,50,53,56,59}}
    };
    static const int melody[2][8][4]={
        {{69,72,0,76},{74,0,69,65},{67,70,74,0},{0,72,69,64},
         {0,76,79,81},{77,74,0,72},{70,67,64,67},{69,0,0,0}},
        {{72,75,79,0},{0,75,72,70},{68,72,75,79},{77,74,71,0},
         {84,79,75,72},{0,82,79,75},{80,79,75,72},{74,0,71,67}}
    };
    for(int bar=0;bar<8;bar++){
        const int *ch=chords[fight][bar%4];
        for(int j=0;j<16;j++){
            int t=(bar*16+j)*grid+(j%2?grid/7:0);
            bool drop=bar==7&&j>=12;
            bool kick=j==0||j==(bar%2?7:6)||j==(fight?9:10)||(fight&&j==3)||(bar%2&&j==14);
            if(!drop&&kick){
                voice(b,t,RATE/3,KICK,32,12800,0);
                voice(b,t,grid*(fight?2:3),BASS,ch[0]+(j==14?7:0),7000,0);
            }
            if(j==4||j==12||((bar%4==3)&&j==15)){
                voice(b,t+320,RATE/4,SNARE,54,j==15?4700:8800,2);
                voice(b,t+894,RATE/6,SNARE,61,3100,-18);
            }
            if(!drop&&(!(j%2)||j==7||(fight&&j>=12)))
                voice(b,t,grid,HAT,83,j%4==2?3200:1850,j%4?-26:23);
            if(j==0||j==(fight?6:9)||(fight&&j==11))for(int z=1;z<=4;z++)
                voice(b,t+z*100,grid*(fight?3:7),KEYS,ch[z],fight?2040:2530,z*12-30);
            for(int z=0;z<4;z++)if(j==((int[]){2,5,10,13})[z]&&melody[fight][bar][z]){
                int note=melody[fight][bar][z];
                voice(b,t,grid*3,LEAD,note,4140,-9);
                voice(b,t+3*grid,grid*2,LEAD,note,1210,53);
            }
        }
    }
    return true;
}
void soundtrack(Sound *s,int mode){
    if(!s||!s->device||s->score==mode)return;
    SDL_LockAudioDevice(s->device);
    s->score=mode;
    if(mode==BATTLE_MUSIC&&!s->bed[1].gain)s->bed[1].pos=0;
    SDL_UnlockAudioDevice(s->device);
}
static void backing(Sound *s,int *left,int *right){
    for(int i=0;i<3;i++){
        Bed *b=s->bed+i;
        if(!b->pcm)continue;
        int target=s->score==i+1&&!s->playing?(s->pos<s->length?190:2048):0;
        if(!b->gain&&!target)continue;
        int rate=target==190?4:1;
        if(b->gain>target)b->gain=b->gain-target<rate?target:b->gain-rate;
        else if(b->gain<target)b->gain++;
        int j=b->pos*2;
        int gain=b->gain*s->volume;
        int l=(int)((int64_t)b->pcm[j]*gain/204800);
        int r=(int)((int64_t)b->pcm[j+1]*gain/204800);
        *left+=l;*right+=r;
        b->nonzero+=!!(l||r);
        if(++b->pos==b->frames)b->pos=0;
    }
}
