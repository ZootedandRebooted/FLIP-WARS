// SPDX-License-Identifier: GPL-3.0-only
#include "act.h"
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <poll.h>
#include <spawn.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
extern char **environ;
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

void link_begin(Link *l,bool muted){
    *l=(Link){.fd=-1,.muted=muted,.step=LINK_RIG};
}
void link_close(Link *l){
    if(l->pid>0){
        // Let the helper send BYE over TLS before terminating it. A waiting
        // peer should hear about an intentional exit without a ping timeout.
        // Only wait on the local socket, and bound the wait on an offline link.
        if(l->step>=LINK_HUB&&l->step<=LINK_CITY&&shutdown(l->fd,SHUT_WR)==0){
            uint32_t start=SDL_GetTicks();
            struct pollfd p={.fd=l->fd,.events=POLLIN};
            char line[128];int used=0;
            for(;;){
                int left=240-(int)(SDL_GetTicks()-start);
                if(left<=0||poll(&p,1,left)<=0)break;
                char byte;
                if(recv(l->fd,&byte,1,0)!=1)break;
                if(byte=='\n'){
                    if(used==3&&!memcmp(line,"BYE",3))break;
                    used=0;
                }else if(used<(int)sizeof line)line[used++]=byte;
            }
        }
        close(l->fd);
        // The only child is our own transport. Never signal an unrelated PID.
        int status;
        if(waitpid(l->pid,&status,WNOHANG)==0){
            kill(l->pid,SIGTERM);
            while(waitpid(l->pid,&status,0)<0&&errno==EINTR){}
        }
    }
    l->fd=-1;l->pid=0;
}
static void fail(Link *l,const char *reason){
    link_close(l);l->step=LINK_ERROR;l->leave=false;
    snprintf(l->problem,sizeof l->problem,"%s",reason);
}
static void queue(Link *l,const char *fmt,...){
    va_list ap;va_start(ap,fmt);
    int room=(int)sizeof l->outgoing-l->queued;
    int len=vsnprintf(l->outgoing+l->queued,room,fmt,ap);
    va_end(ap);
    if(len<0||len>=room)fail(l,"Connection stalled. Try again.");
    else l->queued+=len;
}
static unsigned mix(unsigned h,unsigned n){return (h^n)*16777619u;}
static unsigned signature(void){
    const char *files[]={"content/machines.tbl","content/tracks.tbl","content/types.tbl","content/phrases.tbl","content/tour.tbl"};
    unsigned h=2166136261u;
    // Keep the matchmaking namespace stable for cosmetic-only revisions.
    // Bump when changing duel rules or transport compatibility.
    for(const char *s="0.8.2-modes";*s;s++)h=mix(h,*s);
    for(int i=0;i<5;i++){
        FILE *f=fopen(files[i],"rb");if(!f)return 0;
        int c;while((c=fgetc(f))!=EOF)h=mix(h,c);
        fclose(f);
    }
    return 1+h%999999999;
}
static void dial(Link *l,const char *dir,const int *outfit){
    int sp[2];unsigned sig=signature();
    if(!sig||socketpair(AF_UNIX,SOCK_STREAM,0,sp)<0){fail(l,"Cannot open Online Hub.");return;}
    posix_spawn_file_actions_t a;
    pid_t pid;
    char *args[]={"python3","-B","-u","content/online.py",(char *)dir,NULL};
    int error=posix_spawn_file_actions_init(&a);
    if(!error){
        error=fcntl(sp[0],F_SETFD,FD_CLOEXEC)<0||fcntl(sp[0],F_SETFL,O_NONBLOCK)<0||
              posix_spawn_file_actions_addclose(&a,sp[0])||
              posix_spawn_file_actions_adddup2(&a,sp[1],STDIN_FILENO)||
              posix_spawn_file_actions_adddup2(&a,sp[1],STDOUT_FILENO)||
              (sp[1]>1&&posix_spawn_file_actions_addclose(&a,sp[1]))||
              posix_spawnp(&pid,args[0],&a,NULL,args,environ);
        posix_spawn_file_actions_destroy(&a);
    }
    close(sp[1]);
    if(error){close(sp[0]);fail(l,"Could not start Python 3.");return;}
#ifdef SO_NOSIGPIPE
    int yes=1;setsockopt(sp[0],SOL_SOCKET,SO_NOSIGPIPE,&yes,sizeof yes);
#endif
    l->fd=sp[0];l->pid=pid;l->step=LINK_CONNECT;l->connected=SDL_GetTicks();
    // Only public asset indices cross the pipe. The private sprite maps to Twists.
    char look[PARTS+1]={0};
    for(int i=0;i<PARTS;i++){
        int v=outfit[i];
        look[i]=(char)('0'+(v>=0&&v<=3?v:(i==HAIR)));
    }
    char cut[35]="0";
    if(l->own_cut.bpm){
        snprintf(cut,sizeof cut,"%02X",(unsigned)l->own_cut.bpm);
        for(int i=0;i<8;i++)snprintf(cut+2+4*i,5,"%04X",(unsigned)l->own_cut.row[i]);
    }
    queue(l,"ENTER %u %d %s %s\n",sig,l->rig,look,cut);
}

static unsigned digest(const Duel *d){
    unsigned h=mix(d->rng,d->turn);
    for(int i=0;i<2;i++){
        const Producer *p=&d->side[i];
        int fields[]={p->rig,p->hp,p->boost,p->slow,p->stun,p->echo,p->charge,p->focus};
        for(unsigned j=0;j<sizeof fields/sizeof *fields;j++)h=mix(h,fields[j]);
        for(int j=0;j<4;j++)h=mix(h,p->left[j]);
    }
    return 1+h%999999999;
}
static void cue(Game *g,int who){
    Link *l=&g->link;Duel *d=&l->duel;
    for(int i=0;i<2;i++)d->before[i]=d->side[i].hp;
    if(!perform(d,who,l->action[who])){fail(l,"Invalid move. Match stopped.");return;}
    d->mode=PERFORMING;l->step=LINK_PLAY;
    if(d->clip>=0){
        int slot=l->action[who];
        const Beat *cut=slot?NULL:who==l->seat?&l->own_cut:&l->peer_cut;
        const char *name=d->side[who].name;
        char title[24];cut_name(title,name,slot);
        snprintf(d->announce,sizeof d->announce,"%s / %s",title,tracks[d->clip].name);
        play_cut(g->audio,cut,name,slot);
        d->timer=d->duration=14400/(cut&&cut->bpm?cut->bpm:104+7*slot);
    }else{
        snprintf(d->announce,sizeof d->announce,"%s lost the beat!",d->side[who].name);
        d->timer=d->duration=30;
    }
}
static void animate(Game *g,unsigned k){
    Link *l=&g->link;Duel *d=&l->duel;
    int left=--d->timer;
    if(l->step==LINK_PLAY){
        int span=d->duration-d->duration/3;
        if(left<span)for(int i=0;i<2;i++){
            Producer *p=&d->side[i];
            p->shown=p->hp+(d->before[i]-p->hp)*left/span;
        }
        if(left>0&&!(k&PLAY))return;
        for(int i=0;i<2;i++)d->side[i].shown=d->side[i].hp;
        l->step=LINK_REPORT;d->mode=REPORT;d->timer=78;
    }else if(left<=0||(k&PLAY)){
        if(d->second>=0&&d->side[0].hp&&d->side[1].hp){
            int next=d->second;d->second=-1;cue(g,next);
        }else{
            l->step=LINK_SYNC;
            queue(l,"DONE %d %d %d %u\n",d->turn,d->side[0].hp,d->side[1].hp,digest(d));
        }
    }
}
static void resolve(Game *g,int a,int b,int seed){
    Link *l=&g->link;Duel *d=&l->duel;
    Producer *p=d->side,*q=p+1;
    if(l->action[l->seat]!=(l->seat?b:a)||!p->left[a]||!q->left[b]){
        fail(l,"Move mismatch. Match stopped.");return;
    }
    l->action[0]=a;l->action[1]=b;d->rng=seed;
    int lp=tracks[p->moves[a]].priority,rp=tracks[q->moves[b]].priority;
    int x=p->tempo/(p->slow?2:1),y=q->tempo/(q->slow?2:1);
    bool first=lp>rp||(lp==rp&&(x>y||(x==y&&roll(d,2))));
    d->second=first?1:0;
    cue(g,!first);
}
static void enter_city(Game *g,int area){
    Link *l=&g->link;
    l->step=LINK_CITY;l->area=area;l->smooth=l->age=l->jam_clock=0;
    if(!area&&!open_district(&l->street,"content/people.tbl")){
        fail(l,"Cannot open Crossroads.");return;
    }
    for(int i=0;i<2;i++){
        Actor *p=i==l->seat?&l->me:&l->peer;
        int offset=i?59:-59;
        if(!area){
            spawn(p,g->map);
            if(clear_at(g->map,p->x+offset,p->y))p->x+=offset;
            follow_actor(p);
        }else *p=(Actor){.x=city_door(area-1)+offset,.y=ROUTE_Y,.dir=DOWN};
    }
    l->target=l->peer;l->last=(Actor){0};l->last_tx=SDL_GetTicks()-100;
}
static void roam(Game *g,unsigned held){
    Link *l=&g->link;Actor *p=&l->me;
    l->age++;
    if(l->jam_clock)l->jam_clock--;
    if(!l->area){
        district_step(&l->street,p);
        district_walk(&l->street,p,g->map,held);
    }
    else{
        int dx=!!(held&RIGHT)-!!(held&LEFT),dy=!!(held&DOWN)-!!(held&UP);
        if(dx)dy=0;
        if(!dx&&!dy)p->walk=0;
        else{
            p->dir=dx?(dx>0?RIGHT:LEFT):(dy>0?DOWN:UP);
            for(int i=0;i<(held&RUN?6:4);i++){
                if(!city_ground(l->area-1,p->x+dx,p->y+dy)){p->walk=0;break;}
                p->x+=dx;p->y+=dy;p->walk=(p->walk+1)%80;
            }
        }
    }
    if(g->audio){
        Ambience ambience=l->area?(Ambience){.crowd=p->y>1110?44:20,.train=p->y<705?28:0}:
                                   levels(&l->street,p);
        ambience.studio=0;
        if(g->dry)ambience.rain=0;
        set_ambience(g->audio,g->quiet?(Ambience){0}:ambience);
    }
    for(int i=0;l->hub.plaza&&i<CROWD;i++){
        Visitor *v=&l->hub.visitors[i];
        if(!v->smooth)continue;
        v->actor.x+=(v->target.x-v->actor.x)/v->smooth;
        v->actor.y+=(v->target.y-v->actor.y)/v->smooth;
        v->actor.walk=v->target.walk;v->actor.dir=v->target.dir;
        v->smooth--;
    }
    if(l->smooth){
        Actor *v=&l->peer,*t=&l->target;
        v->x+=(t->x-v->x)/l->smooth;v->y+=(t->y-v->y)/l->smooth;
        v->dir=t->dir;v->walk=t->walk;
        l->smooth--;
    }
    uint32_t now=SDL_GetTicks();
    if(now-l->last_tx>=100&&(p->x!=l->last.x||p->y!=l->last.y||p->dir!=l->last.dir||
       p->walk!=l->last.walk||now-l->last_tx>=1000)){
        if(l->hub.plaza)queue(l,"MOVE %d %d %d %d\n",p->x,p->y,p->dir,p->walk);
        else queue(l,"POS %d %d %d %d %d\n",l->area,p->x,p->y,p->dir,p->walk);
        l->last_tx=now;l->last=*p;
    }
}
static void reset_room(Game *g);
#include "hub.inc"
static bool event(Game *g,const char *line){
    int result=hub_event(g,line);
    if(result)return result>0;
    Link *l=&g->link;Duel *d=&l->duel;
    char op[12],extra;int a=0,b=0,c=0,e=0,f=0;
    int n=sscanf(line,"%11[A-Z] %9d %9d %9d %9d %9d %c",op,&a,&b,&c,&e,&f,&extra)-1;
    if(n<0||n>5||a<0||b<0||c<0||e<0||f<0)return false;
#define IS(s,count) (n==(count)&&!strcmp(op,s))
    if(IS("LEFT",0))fail(l,"Your friend left the room.");
    else if(IS("ERR",1)){
        const char *reasons[]={"Room closed.","This session is no longer open.","Both players need the same build.","Relay is busy. Try again.","Turn results differed. Match stopped.",
            "Check the server address in the Online Hub guide.",
            "Server certificate failed. Check date, time and relay.",
            "Cannot find server. Check Wi-Fi and relay address.",
            "Relay timed out. Try again.","Connection to relay lost. Check Wi-Fi.",
            "This name is active on another device. Wait and try again.",
            "Cannot open your online profile. Check the save card."};
        fail(l,reasons[a>11?0:a]);
    }else if(IS("GO",3)&&(l->step==LINK_APPROVE||l->step==LINK_CITY||l->step==LINK_END)&&
             a<2&&b==l->rigs[0]&&c==l->rigs[1]){
        if(l->step==LINK_APPROVE){
            if(l->mode!=a)return false;
        }else if(l->votes[0]!=a+1||l->votes[1]!=a+1)return false;
        else l->hub.ranked=false;
        if(g->audio)set_ambience(g->audio,(Ambience){0});
        title_music(g->audio,false);
        l->votes[0]=l->votes[1]=0;l->mode=a;l->last_vote=l->last_map=0;
        if(a)enter_city(g,0);
        else{
            *d=(Duel){.mode=TRACK_LIST,.clip=-1,.turn=1};
            d->side[0]=artist(l->hub.players[0],b,10,0);
            d->side[1]=artist(l->hub.players[1],c,10,0);
            l->step=LINK_PICK;
        }
    }else if(IS("TURN",4)&&l->step==LINK_LOCK&&a==d->turn&&b<4&&c<4&&e>0)resolve(g,b,c,e);
    else if(IS("NEXT",1)&&l->step==LINK_SYNC&&a==d->turn+1&&a<=16&&d->side[0].hp&&d->side[1].hp){
        d->turn=a;d->mode=TRACK_LIST;d->message[0]=0;l->step=LINK_PICK;
    }else if(IS("END",1)&&l->step==LINK_SYNC&&(!d->side[0].hp||!d->side[1].hp||d->turn==16)){
        int diff=d->side[0].hp-d->side[1].hp;
        if(a!=(diff>0?0:diff<0?1:2))return false;
        l->winner=a;l->step=LINK_END;
    }else if(IS("VOTES",2)&&(l->step==LINK_CITY||l->step==LINK_END)&&a<3&&b<3){
        l->votes[0]=a;l->votes[1]=b;
    }else if(IS("POS",5)&&l->step==LINK_CITY&&a==l->area&&(e==LEFT||e==RIGHT||e==UP||e==DOWN)&&f<80&&
             (a?city_ground(a-1,b,c):clear_at(g->map,b,c))){
        l->target=(Actor){.x=b,.y=c,.dir=e,.walk=f};l->smooth=6;
    }else if(IS("JAM",1)&&a<2&&l->step==LINK_CITY){
        l->jammer=a;l->jam_clock=80;
        play_cut(g->audio,NULL,l->hub.players[a],l->rigs[a]);
    }else if(IS("MAP",1)&&l->step==LINK_CITY&&a<=8)enter_city(g,a);
    else return false;
#undef IS
    return true;
}
static void pump(Game *g){
    Link *l=&g->link;
    if(l->step==LINK_CONNECT&&SDL_GetTicks()-l->connected>110000){fail(l,"Relay timed out. Check Wi-Fi.");return;}
    if(l->queued){
        ssize_t sent=send(l->fd,l->outgoing,l->queued,MSG_NOSIGNAL);
        if(sent>0){
            l->queued-=sent;
            memmove(l->outgoing,l->outgoing+sent,l->queued);
        }else if(sent<0&&errno!=EINTR&&errno!=EWOULDBLOCK&&errno!=EAGAIN){
            fail(l,"Lost connection to relay.");return;
        }
    }
    char data[512];
    ssize_t count=recv(l->fd,data,sizeof data,0);
    if(count<0&&(errno==EINTR||errno==EAGAIN||errno==EWOULDBLOCK))return;
    if(count<=0){
        fail(l,l->step==LINK_CONNECT?"Cannot reach relay. Check Wi-Fi and server.":"Connection closed or session expired.");return;
    }
    for(int i=0;i<count&&l->fd>=0;i++){
        if(data[i]=='\n'){
            l->incoming[l->received]=0;l->received=0;
            if(!event(g,l->incoming))fail(l,"Session out of sync. Reconnect.");
        }else if(l->received<(int)sizeof l->incoming-1&&
            ((data[i]>='A'&&data[i]<='Z')||(data[i]>='0'&&data[i]<='9')||data[i]==' ')){
            l->incoming[l->received++]=data[i];
        }else fail(l,"Invalid relay data.");
    }
}
static void reset_room(Game *g){
    Link *l=&g->link;
    link_close(l);link_begin(l,l->muted);
    if(g->audio)set_ambience(g->audio,(Ambience){0});
    title_music(g->audio,!l->muted);
}
void link_tick(Game *g,unsigned k,unsigned held){
    Link *l=&g->link;Duel *d=&l->duel;
    enum LinkStep was=l->step;
    Social *h=&l->hub;int nonce=h->nonce;
    if(h->timer)h->timer--;
    if(l->fd>=0)pump(g);
    if(was!=l->step||nonce!=h->nonce)k=0; // No carrying a menu confirm into the next screen.
    if(l->step==LINK_HUB||(l->step==LINK_CITY&&h->plaza)){hub_input(g,k,held);return;}
    if(l->leave){
        if(k&PLAY){queue(l,"LEAVE\n");l->leave=false;h->busy=true;return;}
        if(k&(EXIT|RUN))l->leave=false;
        held=k=0;
    }else if(l->step>=LINK_PICK&&l->step<=LINK_CITY&&((k&EXIT)||((k&RUN)&&l->step!=LINK_CITY))){
        l->leave=true;held=k=0;
    }
    if(h->busy&&l->step!=LINK_ERROR)return;
    uint32_t now=SDL_GetTicks();
    switch(l->step){
    case LINK_RIG:
        if(k&RUN){page(g,TITLE);return;}
        l->rig=step_index(l->rig,3,k);
        if(k&PLAY)dial(l,g->dir,g->online_outfit);
        break;
    case LINK_CONNECT:
        if(k&RUN)reset_room(g);
        break;
    case LINK_NAME:{
        const char *letters="ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
        int n=(int)strlen(h->name);
        if(k&LEFT)h->key=h->key/9*9+(h->key+8)%9;
        if(k&RIGHT)h->key=h->key/9*9+(h->key+1)%9;
        if(k&UP)h->key=(h->key+27)%36;
        if(k&DOWN)h->key=(h->key+9)%36;
        if(k&PLAY){
            if(!n&&h->key>=26)hub_note(h,11);
            else if(n<10){h->name[n]=letters[h->key];h->name[n+1]=0;h->timer=0;}
        }else if(k&RUN){
            if(n)h->name[n-1]=0;else reset_room(g);
        }else if(k&EXIT){
            if(n<3)hub_note(h,11);
            else{queue(l,"NAME %s\n",h->name);l->step=LINK_CONNECT;l->connected=now;}
        }
        break;
    }
    case LINK_PICK:
        if(k&(LEFT|RIGHT))d->pos^=1;
        if(k&(UP|DOWN))d->pos^=2;
        if(k&15)d->message[0]=0;
        if(k&PLAY){
            if(d->side[l->seat].left[d->pos]){
                l->step=LINK_LOCK;l->action[l->seat]=d->pos;
                queue(l,"PICK %d %d\n",d->turn,d->pos);
            }else strcpy(d->message,"Empty");
        }
        break;
    case LINK_PLAY:case LINK_REPORT:animate(g,k);break;
    case LINK_END:case LINK_CITY:
        if(l->step==LINK_CITY){
            roam(g,held);
            if((k&LOAD)&&(held&RUN)&&(!l->last_jam||now-l->last_jam>=1500)){
                queue(l,"JAM\n");l->last_jam=now;
            }
            if(!l->seat&&(k&LOAD)&&!(held&RUN)&&(!l->last_map||now-l->last_map>=300)){
                queue(l,"MAP %d\n",(l->area+1)%9);l->last_map=now;
            }
        }
        // A new invitation requires meeting face to face. Pending replies remain accessible.
        if(l->step==LINK_CITY&&(k&PLAY)&&!l->votes[0]&&!l->votes[1]&&
           !facing_person(&l->me,l->peer.x,l->peer.y,148))break;
        if(((k&PLAY)||(l->step==LINK_END&&(k&LOAD)))&&(!l->last_vote||now-l->last_vote>=250)){
            int request=k&PLAY?1:2;
            queue(l,"VOTE %d\n",request==l->votes[l->seat]?0:request);
            l->last_vote=now;
        }
        break;
    case LINK_ERROR:if(k&(PLAY|RUN))reset_room(g);break;
    default:break;
    }
}
