// SPDX-License-Identifier: GPL-3.0-only
#include "act.h"
#include <assert.h>
#include <stdio.h>
Machine rigs[16];
int rigcount=3;
int main(void){
    for(int i=0;i<3;i++)rigs[i].stat[5]=i;
    assert(load_tracks());
    for(int i=0;i<3;i++){
        assert(matrix[i][(i+1)%3]==20&&matrix[i][(i+2)%3]==5&&matrix[i][i]==10);
    }
    Producer a=artist("A",0,10,0),b=artist("B",1,10,0);
    Track t=tracks[0];t.power=50;
    assert(damage_roll(&a,&b,&t,false,100)==24);
    assert(damage_roll(&a,&b,&t,true,100)==36);
    assert(damage_roll(&a,&b,&t,false,85)==20);
    matrix[0][1]=0;assert(!damage_roll(&a,&b,&t,true,100));matrix[0][1]=20;
    Duel d={.side={a,b},.rng=1234};
    tracks[0].accuracy=0;perform(&d,0,0);assert(d.miss&&d.side[1].hp==b.max);
    tracks[0].accuracy=100;tracks[0].crit=100;tracks[0].power=999;perform(&d,0,0);
    assert(d.critical&&!d.side[1].hp);
    d.side[1]=b;d.side[0].moves[0]=7;perform(&d,0,0);
    assert(d.side[0].charge==0&&d.side[1].hp==b.hp);perform(&d,0,0);assert(d.side[0].charge<0);
    for(int i=1;i<=5;i++){
        d.side[0]=a;d.side[1]=b;tracks[0].power=1;tracks[0].effect=i;tracks[0].chance=100;
        d.side[0].hp=1;perform(&d,0,0);
        assert(((int[]){0,d.side[0].hp>1,d.side[0].boost,d.side[1].slow,d.side[1].echo,d.side[1].stun}[i]));
    }
    for(int i=0;i<track_count;i++){
        assert(tracks[i].limit>0&&tracks[i].clip==i);
        for(int j=0;j<i;j++)assert(phrases[i][0]!=phrases[j][0]||phrases[i][1]!=phrases[j][1]);
    }
    puts("PASS affinity, crit, miss, immunity, knockout, status, charge and distinct scores");
}
