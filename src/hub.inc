// SPDX-License-Identifier: GPL-3.0-only
// Live presence and contacts are deliberately separate from Career.
int hub_lookup(const Social *h,const char *name){
    for(int i=0;i<HUB_MAX;i++)if(!strcmp(name,h->people[i].name))return i;
    return -1;
}
static Contact *contact(Social *h,const char *name){
    int i=hub_lookup(h,name);
    if(i<0){
        i=hub_lookup(h,"");
        if(i<0)return NULL;
        h->people[i]=(Contact){.state=OFFLINE};
        strcpy(h->people[i].name,name);
    }
    return &h->people[i];
}
int hub_list(const Social *h,int *indices){
    int n=0;
    for(int i=0;i<HUB_MAX;i++){
        const Contact *p=&h->people[i];
        if(!p->name[0])continue;
        if(h->page==HUB_FRIENDS?!p->pal:h->page==HUB_PUBLIC?
            (p->state!=OPEN_BEATS&&p->state!=OPEN_WALK):p->state==OFFLINE)continue;
        int j=n++;
        while(j>0){
            const Contact *q=&h->people[indices[j-1]];
            if((q->state==OFFLINE)==(p->state==OFFLINE)?strcmp(q->name,p->name)<0:p->state==OFFLINE)break;
            indices[j]=indices[j-1];j--;
        }
        indices[j]=i;
    }
    return n;
}
int hub_near(const Link *l){
    int distance=190*190,best=-1;
    for(int i=0;i<CROWD;i++){
        const Visitor *v=&l->hub.visitors[i];
        int x=v->actor.x-l->me.x,y=v->actor.y-l->me.y;
        if(v->name[0]&&x*x+y*y<distance){distance=x*x+y*y;best=i;}
    }
    return best;
}
static void hub_note(Social *h,int n){
    static const char *notes[]={"","Your partner left.","Invite closed.","You are now friends.",
       "Producer unavailable.","Give them a moment.","Friends list full.","Friend removed.",
       "Invite expired.","Could not record this win.","Walk closer to a producer.",
       "Start with a letter. Use 3 to 10 characters.","That producer is offline.","You joined the plaza."};
    if(n>0&&n<(int)(sizeof notes/sizeof *notes)){
        snprintf(h->notice,sizeof h->notice,"%s",notes[n]);h->timer=168;
    }
}
static int hub_event(Game *g,const char *line){
    Link *l=&g->link;Social *h=&l->hub;
    char n[11],m[11],z,encoded[35],code[PARTS+1];int a,b,c,d,f;
    if(!strcmp(line,"CHOOSE")&&l->step==LINK_CONNECT){
        l->step=LINK_NAME;h->key=0;
    }else if(!strcmp(line,"TAKEN")){
        fail(l,"That name is in use. Choose another producer name.");
    }else if(sscanf(line,"WELCOME %10[A-Z0-9] %9d%c",n,&a,&z)==2&&l->step==LINK_CONNECT){
        strcpy(h->name,n);h->wins=a;l->step=LINK_HUB;h->timer=0;
    }else if(sscanf(line,"USER %10[A-Z0-9] %1d %1d %9d%c",n,&a,&b,&c,&z)==4&&a<3&&b<=OFFLINE){
        if(!strcmp(n,h->name)){h->status=b;h->wins=c;h->busy=false;}
        else{
            Contact *p=contact(h,n);if(!p)return -1;
            h->online+=(b!=OFFLINE)-(p->state!=OFFLINE);
            p->state=b;p->rig=a;p->wins=c;
            if(b==OFFLINE&&!p->pal)p->name[0]=0;
        }
    }else if(sscanf(line,"PAL %10[A-Z0-9] %1d%c",n,&a,&z)==2&&a<2){
        Contact *p=contact(h,n);if(!p)return -1;
        p->pal=a;
        if(!p->pal&&p->state==OFFLINE)p->name[0]=0;
    }else if(!strcmp(line,"BOARD"))h->rank_count=0;
    else if(sscanf(line,"RANK %10[A-Z0-9] %9d%c",n,&a,&z)==2&&h->rank_count<TOP){
        Contact *p=&h->ranks[h->rank_count++];strcpy(p->name,n);p->wins=a;
    }else if(sscanf(line,"NOTICE %2d%c",&a,&z)==1){h->busy=false;hub_note(h,a);}
    else if(sscanf(line,"PRIVACY %1d%c",&a,&z)==1)h->private_invites=a;
    else if((sscanf(line,"ASK %10[A-Z0-9] %1d %9d%c",n,&a,&b,&z)==3||
             sscanf(line,"SENT %10[A-Z0-9] %1d %9d%c",n,&a,&b,&z)==3)&&a<3&&b){
        h->sent=line[0]=='S';strcpy(h->pending,n);h->mode=a;h->nonce=b;h->timer=0;h->busy=false;
    }else if(sscanf(line,"CLEAR %2d%c",&a,&z)==1){
        h->nonce=0;h->busy=false;hub_note(h,a);
    }else if(sscanf(line,"HOME %2d%c",&a,&z)==1){
        l->step=LINK_HUB;l->leave=false;h->plaza=h->busy=false;h->page=HUB_MAIN;
        h->partner=(OnlineLook){0};l->peer_cut=(Beat){0};
        memset(h->visitors,0,sizeof h->visitors);
        h->nonce=h->status=h->row=h->timer=0;
        if(g->audio)set_ambience(g->audio,(Ambience){0});
        title_music(g->audio,!l->muted);
        hub_note(h,a);
    }else if(sscanf(line,"PAIRUP %1d %1d %1d %1d %10[A-Z0-9] %10[A-Z0-9] %1d%c",
             &a,&b,&c,&d,n,m,&f,&z)==7&&a<2&&b<2&&c<3&&d<3&&(a?d:c)==l->rig&&!strcmp(a?m:n,h->name)){
        l->step=LINK_APPROVE;l->seat=a;l->mode=b;l->rigs[0]=c;l->rigs[1]=d;
        h->partner=(OnlineLook){0};l->peer_cut=(Beat){0};
        h->ranked=f;h->busy=h->plaza=l->leave=false;h->page=HUB_MAIN;
        h->nonce=h->timer=0;strcpy(h->players[0],n);strcpy(h->players[1],m);
    }else if(sscanf(line,"PLAZA %1d %4d %4d%c",&a,&b,&c,&z)==3&&a<CROWD&&clear_at(g->map,b,c)){
        h->plaza=true;h->slot=a;h->page=HUB_MAIN;h->busy=false;
        memset(h->visitors,0,sizeof h->visitors);
        l->seat=0;enter_city(g,0);l->me=(Actor){.x=b,.y=c,.dir=UP};follow_actor(&l->me);
        title_music(g->audio,false);hub_note(h,13);
    }else if(sscanf(line,"FIG %1d %10[A-Z0-9] %4d %4d %1d %2d%c",&a,n,&b,&c,&d,&f,&z)==6&&a<CROWD&&h->plaza){
        if(clear_at(g->map,b,c)&&(d==UP||d==DOWN||d==LEFT||d==RIGHT)&&f<80){
            Visitor *v=&h->visitors[a];
            v->target=(Actor){.x=b,.y=c,.dir=d,.walk=f};
            if(strcmp(v->name,n)){v->actor=v->target;v->look=(OnlineLook){0};}
            strcpy(v->name,n);v->smooth=6;
        }
    }else if((l->step==LINK_APPROVE||l->step==LINK_END||l->step==LINK_CITY)&&!h->plaza&&
             sscanf(line,"CUT %10[A-Z0-9] %34[0-9A-F]%c",n,encoded,&z)==2&&
             !strcmp(n,h->players[!l->seat])&&strlen(encoded)==34){
        unsigned v;sscanf(encoded,"%2x",&v);
        Beat cut={.bpm=v};
        for(int i=0;i<8;i++){sscanf(encoded+2+4*i,"%4x",&v);cut.row[i]=v;}
        if(cut.bpm>=76&&cut.bpm<=148&&has_notes(&cut))l->peer_cut=cut;
    }else if(sscanf(line,"LOOK %10[A-Z0-9] %12[0-3]%c",n,code,&z)==2&&strlen(code)==PARTS){
        OnlineLook look={.shared=true};
        for(int i=0;i<PARTS;i++)look.outfit[i]=code[i]-'0';
        if(h->plaza){
            for(int i=0;i<CROWD;i++)
                if(!strcmp(h->visitors[i].name,n))h->visitors[i].look=look;
        }else if(l->step==LINK_APPROVE&&!strcmp(h->players[!l->seat],n))h->partner=look;
    }else if(sscanf(line,"GONE %1d%c",&a,&z)==1&&a<CROWD)h->visitors[a]=(Visitor){0};
    else if(sscanf(line,"BEAT %10[A-Z0-9] %1d%c",n,&a,&z)==2&&a<3&&h->plaza){
        strcpy(h->jam,n);l->jam_clock=84;play_cut(g->audio,NULL,n,a);
    }else return 0;
    return 1;
}
static void inspect_contact(Social *h,const char *name){
    strcpy(h->focus,name);h->back=h->page;h->prior=h->row;h->page=HUB_PERSON;h->row=0;
}
static void hub_input(Game *g,unsigned k,unsigned held){
    Link *l=&g->link;Social *h=&l->hub;
    if(h->busy)k=0;
    if(h->nonce){
        if(k&RUN)queue(l,h->sent?"CANCEL %d\n":"DECLINE %d\n",h->nonce);
        else if(!h->sent&&(k&PLAY))queue(l,"ACCEPT %d\n",h->nonce);
        k=held=0;
    }
    if(h->plaza){
        roam(g,h->page==HUB_MAIN?held:0);
        if(h->page==HUB_MAIN){
            if(k&EXIT){queue(l,"LEAVE\n");h->busy=true;}
            else if(k&PLAY){
                int i=hub_near(l);
                if(i>=0)inspect_contact(h,h->visitors[i].name);
            }else if((k&LOAD)&&(held&RUN))queue(l,"BEAT\n");
            else if(k&LOAD){h->row=0;h->page=HUB_PEOPLE;}
            return;
        }
    }
    if(h->status>=SEEKING&&h->status<=OPEN_WALK){
        if(k&RUN)queue(l,"STOP\n");
        return;
    }
    if(h->page==HUB_MAIN){
        if(k&RUN){reset_room(g);page(g,TITLE);return;}
        if(k&LOAD){reset_room(g);return;}
        if(k&LEFT)queue(l,"PRIVACY\n");
        h->main=step_index(h->main,6,k&(UP|DOWN));
        if(k&PLAY){
            h->timer=h->row=0;
            switch(h->main){
                case 0:queue(l,"SEARCH\n");h->busy=true;break;
                case 1:h->page=HUB_PEOPLE;break;
                case 2:h->page=HUB_FRIENDS;break;
                case 3:h->page=HUB_PUBLIC;break;
                case 4:queue(l,"PLAZA\n");h->busy=true;break;
                case 5:h->page=HUB_RANKS;break;
            }
        }
    }else if(h->page==HUB_PERSON||h->page==HUB_DROP){
        int i=hub_lookup(h,h->focus);
        if(h->page==HUB_DROP){
            if(k&PLAY){queue(l,"DROP %s\n",h->focus);h->page=h->back;h->row=0;}
            if(k&RUN)h->page=HUB_PERSON;
        }else if(k&RUN){h->page=h->back;h->row=h->prior;}
        else{
            h->row=step_index(h->row,3,k);
            if(k&PLAY){
                if(i>=0&&h->row==2&&h->people[i].pal){h->page=HUB_DROP;return;}
                if(i<0||h->people[i].state==OFFLINE){hub_note(h,12);return;}
                queue(l,"ASK %s %d\n",h->focus,h->row);
                h->page=h->back;h->row=h->prior;
            }
        }
    }else if(k&RUN){h->page=HUB_MAIN;h->timer=0;}
    else if(h->page==HUB_RANKS)h->row=step_index(h->row,h->rank_count,k);
    else{
        int ids[HUB_MAX],n=hub_list(h,ids),offset=h->page==HUB_PUBLIC?2:0;
        h->row=step_index(h->row,n+offset,k);
        if((k&PLAY)&&n+offset){
            if(h->row<offset){queue(l,"OPEN %d\n",h->row);h->busy=true;}
            else if(offset){Contact *host=&h->people[ids[h->row-offset]];queue(l,"JOIN %s %d\n",host->name,host->state);h->busy=true;}
            else inspect_contact(h,h->people[ids[h->row]].name);
        }
    }
}
