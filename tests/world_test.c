// SPDX-License-Identifier: GPL-3.0-only
#include "world.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(int argc,char **argv){
    assert(argc==2);
    Map m;Actor a;Config c;
    assert(read_map(&m,"content/street.map"));
    assert(read_config(&c,"content/brick.cfg"));
    assert(c.sound==6&&c.dash==5&&c.save==7&&c.load==8&&c.exit==14);
    assert(!read_config(&c,"content/street.map")&&!read_map(&m,"content/brick.cfg"));
    spawn(&a,&m);
    assert(clear_at(&m,a.x,a.y));
    assert(!load_game(&m,&a,argv[1]));
    for(int i=0;i<600;i++)move_player(&a,&m,UP|RUN);
    printf("blocked y %d\n",a.y);
    assert(a.collisions&&a.y==582&&a.cy==5);
    for(int i=0;i<30;i++)move_player(&a,&m,DOWN);
    for(int i=0;i<600;i++)move_player(&a,&m,RIGHT|RUN);
    assert(a.x<1301&&a.cx==455);
    spawn(&a,&m);
    for(int i=0;i<600;i++)move_player(&a,&m,DOWN|RUN);
    assert(a.cy==29&&a.y==906);
    spawn(&a,&m);
    for(int i=0;i<46;i++)move_player(&a,&m,UP);
    for(int i=0;i<600;i++)move_player(&a,&m,LEFT|RUN);
    assert(a.cx==0&&a.x==122);
    assert(save_game(&m,&a,argv[1]));
    Actor copy=a; spawn(&a,&m);
    assert(load_game(&m,&a,argv[1])&&a.x==copy.x&&a.y==copy.y&&a.dir==LEFT);
    m.id++;assert(!load_game(&m,&a,argv[1]));m.id--;
    assert(!save_game(&m,&a,"/dev/null"));
    assert(!clear_at(&m,1010,840)&&!clear_at(&m,410,490)&&!clear_at(&m,414,784));
    char file[1024];snprintf(file,sizeof file,"%s/position.fw",argv[1]);
    FILE *f=fopen(file,"w");assert(f);fputs("FW01 broken\n",f);fclose(f);
    assert(!load_game(&m,&a,argv[1])&&a.x==copy.x&&a.y==copy.y);
    assert(save_game(&m,&a,argv[1])&&load_game(&m,&a,argv[1]));
    puts("PASS map/config, collision, edges, camera, save, reload, corrupt and mismatched saves");
}
