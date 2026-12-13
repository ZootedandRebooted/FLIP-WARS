// SPDX-License-Identifier: GPL-3.0-only
#include "act.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
const Item goods[GOODS]={
    {"CORNER JUICE","Restore 20 stamina.",25},
    {"BIG JUICE","Restore 50 stamina.",55},
    {"RESET TAPE","Clear one of stun, echo or slow.",30},
    {"CLEAN SLATE","Clear every active negative effect.",65},
    {"FRESH BATTERIES","Refill one equipped track. Choose with left or right.",35},
    {"QUIET PASS","Avoid random cyphers for 50 outdoor steps.",45},
    {"BUS TOKEN","Go back to your studio or apartment and rest.",40},
    {"BLANK TAPE","Try to record a cypher flip. Each attempt uses one tape.",20}
};
int *amount(Career *p,int id){return id?p->stocked+id-1:&p->juice;}
static const int shelves[]={JUICE,RESET_TAPE,BLANK,BATTERIES,PASS,TOKEN,BOTTLE,SLATE};
int supply_count(Game *g){return g->page==POUCH||g->sub?GOODS:6+(g->p.medals>=1)+(g->p.medals>=3);}
int supply_id(Game *g,int row){(void)g;return shelves[row];}
static void supplies(Game *g,unsigned k){
    Career *p=&g->p;
    bool bag=g->page==POUCH;
    if(k&RUN){page(g,bag?PACK:COUNTER);if(bag)g->row=3;return;}
    int old=g->row;
    g->row=step_index(g->row,supply_count(g),k&(UP|DOWN));
    if(g->row!=old){g->quantity=1;g->notice=0;}
    int id=supply_id(g,g->row),*count=amount(p,id);
    if(!bag){
        if((k&RIGHT)&&g->quantity<99)g->quantity++;
        if((k&LEFT)&&g->quantity>1)g->quantity--;
    }
    if(!(k&PLAY))return;
    if(!bag){
        int qty=g->quantity,total=qty*(g->sub?goods[id].price/2:goods[id].price);
        if(g->sub&&qty>*count){tell(g,"NOT ENOUGH TO SELL");return;}
        if(!g->sub&&p->cash<total){tell(g,"NEED %d MORE CASH",total-p->cash);return;}
        if(!g->sub&&*count+qty>999){tell(g,"BAG IS FULL");return;}
        *count+=g->sub?-qty:qty;p->cash+=g->sub?total:-total;
        tell(g,"%s %d  /  %s",g->sub?"SOLD":"BOUGHT",qty,goods[id].name);
        g->quantity=1;return;
    }
    if(!*count){tell(g,"NONE LEFT");return;}
    if(p->machine<0){tell(g,"VISIT MISS VEE FIRST");return;}
    int max=story_artist(p->name,p->machine,p->level,p->gear).max;
    if(id==TOKEN){
        (*count)--;studio_return(g);page(g,RECOVERY);return;
    }else if(id==PASS){
        if(p->pass){tell(g,"%d QUIET STEPS LEFT",p->pass);return;}
        p->pass=50;p->steps=0;
    }else if(id==JUICE||id==BOTTLE){
        if(p->hp>=max){tell(g,"FULL STAMINA");return;}
        p->hp+=id==JUICE?20:50;if(p->hp>max)p->hp=max;
    }else{tell(g,"USE DURING A BATTLE");return;}
    (*count)--;tell(g,"%s USED",goods[id].name);
}
Item items[8];int stock[3][4],costs[6];
char jobs[3][3][90],tiers[6][20];
bool load_items(void){
    FILE *f=fopen("content/items.tbl","r");if(!f)return false;
    for(int i=0;i<8;i++)if(fscanf(f," %20[^|]|%5d|%79[^\n]",items[i].name,&items[i].price,items[i].desc)!=3||items[i].price<0)goto fail;
    fclose(f);f=fopen("content/shops.tbl","r");if(!f)return false;
    for(int i=0;i<3;i++){
        int *p=stock[i];
        if(fscanf(f," %*[^|]|%1d %1d %1d %1d",p,p+1,p+2,p+3)!=4)goto fail;
        for(int j=0;j<4;j++)if(p[j]>=8)goto fail;
    }
    fclose(f);f=fopen("content/equipment.tbl","r");if(!f)return false;
    for(int i=0;i<6;i++)if(fscanf(f," %19[^|]|%5d",tiers[i],costs+i)!=2||costs[i]<0)goto fail;
    fclose(f);f=fopen("content/missions.tbl","r");if(!f)return false;
    for(int i=0;i<3;i++)if(fscanf(f," %89[^|]|%89[^|]|%89[^\n]",jobs[i][0],jobs[i][1],jobs[i][2])!=3)goto fail;
    fclose(f);return true;
fail:fclose(f);return false;
}
int library_id(Career *p,int row){
    for(int i=0;i<track_count;i++)if((p->known&(1u<<i))&&row--==0)return i;
    return 0;
}
int library_size(Career *p){
    int count=0;
    for(int i=0;i<track_count;i++)if(p->known&(1u<<i))count++;
    return count;
}
void unlock(Game *g,int id){
    unsigned bit=1u<<id;
    if(!(g->p.known&bit)){g->p.known|=bit;g->p.pending|=bit;}
}
void reward(Game *g){
    Career *p=&g->p;
    for(int i=4;i<10;i++)if(p->level>=tracks[i].level)unlock(g,i);
    if(!p->bike)p->job=1;
}
void learn_next(Game *g){
    for(int i=0;i<track_count;i++)if(g->p.pending&(1u<<i)){
        g->p.pending&=~(1u<<i);g->selected=i;page(g,LEARN);return;
    }
    page(g,EXPLORE);
}
static void buy(Game *g){
    Career *p=&g->p;int id=stock[g->d->room>=PLAZA?2:g->d->room==WAX][g->row];
    if(id==0&&p->juice>=999){tell(g,"BAG IS FULL");return;}
    if(id==1&&p->gear>=5){tell(g,"MACHINE FULLY UPGRADED");return;}
    int price=id==1?costs[p->gear+1]:items[id].price;
    if((id==3||id==4||id==5||id==7)&&p->bag[id]){tell(g,"ALREADY OWNED");return;}
    if(p->cash<price){tell(g,"NEED %d MORE CASH",price-p->cash);return;}
    if(id==1&&p->machine<0){tell(g,"VISIT VEE FIRST");return;}
    p->cash-=price;p->bag[id]++;
    if(id==5||id==7){tell(g,"%s UNLOCKED / START - BAG - WARDROBE",items[id].name);return;}
    if(id==0)p->juice++;
    if(id==1){p->gear++;p->hp=story_artist(p->name,p->machine,p->level,p->gear).max;}
    if(id==4){unlock(g,9);learn_next(g);return;}
    tell(g,"%s / %s IS YOURS",g->d->room==WAX?"JUNE":g->d->room==DELI?"LEN":"SOL",items[id].name);
}
static void use_bike(Game *g){
    Career *p=&g->p;
    if(!p->bike){tell(g,p->job?"DELIVER THE PRESSING AT THE RECORD STORE":"WIN THE RIVAL BATTLE FIRST");return;}
    if(g->d->room&&g->d->room!=PLAZA&&g->d->room<WEST_MARKET){tell(g,"TAKE IT OUTSIDE FIRST");return;}
    p->riding=!p->riding;g->menu.active=false;
    page(g,EXPLORE);tell(g,p->riding?"DIRT BIKE / HOLD B FOR A WHEELIE":"ON FOOT");
}
const Actor *customer(int room){
    static const Actor dez={.x=344,.y=449},tam={.x=272,.y=436};
    return room==WAX?&dez:room==DELI?&tam:NULL;
}
bool beside_customer(const District *d){
    const Actor *c=customer(d->room);
    return c&&facing_person(&d->inside,c->x,c->y,144);
}
bool by_counter(const District *d){
    if(d->inside.dir!=UP||d->inside.y>510)return false;
    return (d->room==DELI&&abs(d->inside.x-791)<172)||
        (d->room==WAX&&abs(d->inside.x-512)<141);
}
bool interact(Game *g,unsigned k){
    Career *p=&g->p;District *d=g->d;
    if(g->menu.active){
        if(!g->menu.detail&&(k&PLAY)){
            int row=g->menu.row;
            if(row==BAG||row==TRACKS||row==PRODUCER){
                g->menu.active=false;page(g,row==BAG?PACK:row==TRACKS?LIBRARY:PROFILE);return true;
            }
        }
        return false;
    }
    if((k&PLAY)&&d->inside.dir==UP&&d->room==HOME&&d->inside.y<460&&abs(d->inside.x-438)<148&&p->machine>=0&&p->bag[2]){
        p->bag[2]--;int pay=p->bag[3]?155:85;p->cash+=pay;p->rep+=2;p->sales++;
        tell(g,"BEAT SOLD / PLUS %d CASH",pay);phrase(g->audio,phrases[0],0);return true;
    }
    if(!(k&PLAY))return false;
    if(d->room>=PLAZA)return true;
    if(at_console(d)&&p->won){page(g,CHECK_IN);return true;}
    if(at_console(d)&&p->machine>=0&&!p->won){meet(g,0,false);return true;}
    if(beside_customer(d)){
        if(d->room==WAX)speak(g,"DEZ",p->job?"JUNE'S BY THE TURNTABLE. SHOW HER THAT RECORD.":"LEN COLLECTS RARE VINYL. ASK HIM ABOUT LAST TRAIN.");
        else speak(g,"TAM",p->bag[2]?"TRY THAT SAMPLE PACK ON YOUR MACHINE AT HOME.":"I SOLD MY FIRST BEAT WITH ONE OF LEN'S SAMPLE PACKS.");
        return true;
    }
    if(by_counter(d)){
        if(d->room==WAX&&p->job&&!p->bike){
            p->bike=1;p->job=0;p->cash+=75;p->rep+=3;say(g,6,EXPLORE);
        }else if(d->room==DELI&&p->bag[6]&&!p->extra){
            p->bag[6]--;p->extra=1;unlock(g,19);learn_next(g);
            tell(g,"LEN / FOR THAT VINYL? TAKE MY LAST TRAIN CUT.");
        }else page(g,COUNTER);
        return true;
    }
    return false;
}
bool system_input(Game *g,unsigned k){
    Career *p=&g->p;
    switch(g->page){
    case CHECK_IN:
        if(k&RUN){page(g,EXPLORE);return true;}
        g->row=step_index(g->row,3,k);
        if(k&PLAY){
            if(g->row==2)page(g,EXPLORE);
            else if(g->row==1)advice(g);
            else{
                p->studio=g->d->room==PLAZA?2+p->station:1;
                p->hp=story_artist(p->name,p->machine,p->level,p->gear).max;
                page(g,EXPLORE);tell(g,store_game(g)?"CHECKED IN / FULL STAMINA":"CHECK-IN SAVE FAILED");
            }
        }
        return true;
    case COUNTER:
        if(k&RUN){page(g,EXPLORE);return true;}
        g->row=step_index(g->row,4,k);
        if(k&PLAY){
            int row=g->row;
            if(row==3)page(g,EXPLORE);
            else if(row==2)page(g,SHOP);
            else{page(g,SUPPLIES);g->sub=row;g->quantity=1;}
        }
        return true;
    case POUCH:case SUPPLIES:supplies(g,k);return true;
    case PROFILE:case LIBRARY:case PACK:
        if(k&(RUN|EXIT)){
            g->menu.active=!(k&EXIT);page(g,EXPLORE);return true;
        }
        if(g->page==PROFILE){
            if(k&PLAY)page(g,CHANGE);
        }else if(g->page==PACK){
            g->row=step_index(g->row,4,k);
            if(k&PLAY){
                if(!g->row)use_bike(g);
                else if(g->row==1)page(g,CHANGE);
                else if(g->row==2)page(g,JOB);
                else{page(g,POUCH);g->quantity=1;}
            }
        }else{
            g->row=step_index(g->row,library_size(p)+1,k&(UP|DOWN));
            if(!g->row&&(k&PLAY)&&g->audio)toggle_sound(g->audio);
            if(g->row){
                int id=library_id(p,g->row-1);
                if(k&LOAD){
                    bool equipped=false;
                    for(int j=0;j<4;j++)if(p->kit[j]==id)equipped=true;
                    int ability=tracks[id].field;
                    if(!equipped||!ability){tell(g,"EQUIP A FIELD TRACK FIRST");return true;}
                    if(p->medals<ability-1){tell(g,"NEED %d BADGES",ability-1);return true;}
                    page(g,EXPLORE);
                    if(ability==1){p->flags^=1;tell(g,"STREET LIGHTS %s",p->flags&1?"UP":"NORMAL");}
                    else if(ability==2||ability==4||ability==6){
                        spawn(g->a,g->map);switch_room(g->d,STREET);p->riding=0;
                        if(ability==2)switch_room(g->d,HOME);
                        if(ability==6)switch_room(g->d,STUDIO);
                        tell(g,"FAST TRAVEL / %s",tracks[id].name);
                    }else if(!(p->flags&(1<<ability))){
                        p->flags|=1<<ability;p->bag[2]+=2;p->cash+=90;tell(g,"FOUND TWO SAMPLES AND 90 CASH");
                    }else tell(g,"CACHE ALREADY FOUND");
                    phrase(g->audio,phrases[tracks[id].clip],1);return true;
                }
                if(k&LEFT)phrase(g->audio,phrases[tracks[id].clip],0);
                if(k&PLAY){g->selected=id;page(g,LEARN);}
            }
        }
        break;
    case LEARN:
        g->row=step_index(g->row,4,k);
        if(k&PLAY){
            int slot=g->row;
            for(int j=0;j<4;j++)if(p->kit[j]==g->selected)p->kit[j]=p->kit[slot];
            p->kit[slot]=g->selected;learn_next(g);
        }else if(k&RUN)learn_next(g);
        break;
    case MARKET:{
        if(k&RUN){page(g,EXPLORE);break;}
        g->row=step_index(g->row,rigcount,k);
        int id=g->row;
        if(k&PLAY){
            if(!(p->machines&(1<<id))){
                if(p->cash<rigs[id].price){tell(g,"NEED %d MORE CASH",rigs[id].price-p->cash);break;}
                p->cash-=rigs[id].price;p->machines|=1<<id;
            }
            p->machine=id;
            p->hp=story_artist(p->name,id,p->level,p->gear).max;
            page(g,EXPLORE);tell(g,"KIT / YOUR %s IS READY",rigs[id].name);
        }
        break;
    }
    case SHOP:
        g->row=step_index(g->row,4,k);
        if(k&RUN)page(g,EXPLORE);
        if(k&PLAY)buy(g);
        break;
    case JOB:
        if(k&(RUN|PLAY))page(g,PACK);
        break;
    case CHANGE:fitting_input(g,k);break;
    default:return false;
    }
    return true;
}

// LOOK appends the rival to the same wardrobe used by the barber and the bag.
int fitting_options(const Career *p,int row){
    if(row==HAIR)return owner_available()?5:4;
    if(row==PARTS)return 12;
    if(row==PACK_COLOR)return p->bag[7]?4:1;
    if(row==BEARD||row==CHAIN||row<=TONE||p->bag[5])return 4;
    return 2;
}
static void change_look(Game *g,int next){
    int *wear=g->p.outfit;
    memcpy(g->drafts[wear[HAIR]],wear,sizeof g->p.outfit);
    memcpy(wear,g->drafts[next],sizeof g->p.outfit);
    wear[HAIR]=next;
    // Always show the full character when browsing, even after a bike preview.
    g->view_pose=0;
    g->row=HAIR;
    g->notice=0;
}
void fitting_input(Game *g,unsigned k){
    bool first=g->page==LOOK;
    if(k&RUN){
        memcpy(g->p.outfit,g->fitting,sizeof g->fitting);g->p.opponent=g->prior_rival;
        int back=first?NAME:g->return_to==PROFILE?PROFILE:g->return_to==PACK?PACK:EXPLORE;
        page(g,back);if(back==PACK)g->row=1;return;
    }
    if((k&PLAY)||(first&&(k&EXIT))){
        bool barber=g->sub;
        page(g,first?DESK:EXPLORE);
        if(barber)tell(g,"DRE / SEE YOU AT THE NEXT SHOW.");
        return;
    }
    if(k&(UP|DOWN)){
        g->row=step_index(g->row,PARTS+first,k&(UP|DOWN));
        g->notice=0;
        if(g->row==PACK_COLOR)g->view_pose=2;
        else if(g->row==BEARD||g->row==CHAIN||g->row==TEE||g->row==TONE)g->view_pose=0;
    }
    if(k&LOAD)g->view_pose=(g->view_pose+1)%(g->sub?3:5);
    if(!(k&(LEFT|RIGHT)))return;
    int row=g->row,count=fitting_options(&g->p,row);
    if(row==HAIR){
        int current=g->p.outfit[HAIR];
        int next=current>=count?(k&LEFT?count-1:0):step_index(current,count,k&(LEFT|RIGHT));
        change_look(g,next);return;
    }
    if(count==1){tell(g,"BACKPACK / BUY AT THREAD HOUSE OR THE BODEGA");return;}
    int *value=row==PARTS?&g->p.opponent:&g->p.outfit[row];
    *value=step_index(*value,count,k&(LEFT|RIGHT));g->notice=0;
}
