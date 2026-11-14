/* SPDX-License-Identifier: GPL-3.0-only */
#include <assert.h>
#include <stdio.h>
#include "conductor.h"
int main(void){
 pc_direction d={0,100,100,7391};int tick,p,changed=0;
 for(tick=0;tick<4096;tick++)for(p=0;p<3;p++)assert(direction_admit(&d,p,tick));
 d.enabled=1;
 for(tick=0;tick<4096;tick++){
  int role=direction_role(&d,tick/16);
  assert(role>=0&&role<=4);
  for(p=0;p<3;p++)assert(direction_admit(&d,p,tick)==(role==3||role==p));
 }
 d.strength=d.space=0;
 for(tick=0;tick<4096;tick++)for(p=0;p<3;p++)assert(direction_admit(&d,p,tick));
 for(tick=0;tick<512;tick++){pc_direction other=d;other.seed++;changed+=direction_role(&d,tick)!=direction_role(&other,tick);}
 assert(changed>0);
 for(p=0;p<3;p++){
  assert(direction_resolve(p,0,0)==3);
  assert(direction_resolve(p,1u<<p,0)==p);
  assert(direction_resolve(p,7u,1)==0);
 }
 assert(direction_resolve(4,0,1)==4);
 assert(direction_resolve(3,7,0)==3);
 puts("PASS: disabled transparency, foreground/support/space admission, boundaries, seed variety.");return 0;
}
