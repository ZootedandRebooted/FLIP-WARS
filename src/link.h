// SPDX-License-Identifier: GPL-3.0-only
#ifndef FW_LINK_H
#define FW_LINK_H
#include "district.h"
#include "sound.h"
#include "duel.h"
enum LinkStep {
    LINK_RIG, LINK_NAME, LINK_CONNECT, LINK_HUB, LINK_APPROVE,
    LINK_PICK, LINK_LOCK, LINK_PLAY, LINK_REPORT, LINK_SYNC, LINK_END, LINK_CITY, LINK_ERROR
};
enum HubPage { HUB_MAIN, HUB_PEOPLE, HUB_FRIENDS, HUB_PUBLIC, HUB_RANKS, HUB_PERSON, HUB_DROP };
enum HubStatus { READY_NOW, SEEKING, OPEN_BEATS, OPEN_WALK, IN_PLAZA, IN_GAME, ASKING, OFFLINE };
enum { HUB_MAX=184, CROWD=6, TOP=25 };
typedef struct { char name[11]; int state,rig,wins; bool pal; } Contact;
enum { HAIR,CAP,CANS,TONE,JACKET,PANTS,SHOES,BEARD,CHAIN,TEE,HOOD,PACK_COLOR,PARTS };
typedef struct { int outfit[PARTS]; bool shared; } OnlineLook;
typedef struct { Actor actor,target; char name[11]; int smooth; OnlineLook look; } Visitor;
typedef struct {
    char name[11],players[2][11],pending[11],focus[11],jam[11],notice[64];
    int row,main,prior,key,timer,wins,online,mode,nonce,status,rank_count,slot;
    bool sent,private_invites,plaza,ranked,busy;
    enum HubPage page,back;
    Contact people[HUB_MAX],ranks[TOP];
    Visitor visitors[CROWD];
    OnlineLook partner;
} Social;
int hub_list(const Social *h,int *indices);
int hub_lookup(const Social *h,const char *name);

// Multiplayer lives outside the career. All turns use the host's perspective.
typedef struct {
    enum LinkStep step;
    int fd,pid,seat,mode,rig,rigs[2],action[2],votes[2],winner;
    int area,received,queued,smooth;
    uint32_t connected,last_tx,last_vote,last_map,last_jam;
    int age,jam_clock,jammer;
    District street;
    bool leave,muted;
    char incoming[192],outgoing[512],problem[80];
    Beat own_cut,peer_cut;
    Social hub;
    Duel duel;
    Actor me,peer,target,last;
} Link;
int hub_near(const Link *l);
void link_close(Link *l);
void link_begin(Link *l,bool muted);
struct Game;
void link_tick(struct Game *g,unsigned k,unsigned held);
#endif
