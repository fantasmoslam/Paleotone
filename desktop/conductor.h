/* SPDX-License-Identifier: GPL-3.0-only
 * Desktop direction of existing parts. No pitches, envelopes or audio levels. */
#pragma once
#include <stdint.h>
typedef struct { int enabled, strength, space, seed; } pc_direction;
static uint32_t direction_hash(uint32_t x){x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;return x^(x>>16);}
/* Four-bar foreground windows. First and closing windows have stable roles;
 * inner sequence exchanges and the development window vary per passage. */
static int direction_role(const pc_direction *d,uint32_t bar){
 static const int roles[8]={0,1,0,2,3,0,3,4};
 int block=(bar/4)%8,role=roles[block];
 uint32_t h=direction_hash((uint32_t)d->seed+bar/32);
 if((block==1||block==3)&&(h&1))role=role==1?2:1;
 if(block==6)role=(int)((h>>1)%4);
 return role;
}
/* Stateless admission keeps the original generator's random stream intact.
 * Foreground gets all its existing notes, supporting parts retain a pulse.
 * A gate is permission, not a request to synthesize a replacement note. */
static int direction_admit_role(const pc_direction *d,int part,uint32_t tick,int role){
 int threshold;
 if(!d->enabled)return 1;
 if(role==3||role==part)return 1;
 threshold=role==4?100-d->space:100-d->strength;
 return (int)(direction_hash((uint32_t)d->seed ^ (tick*3u+(uint32_t)part))%100u)<threshold;
}
static int direction_admit(const pc_direction *d,int part,uint32_t tick){
 return direction_admit_role(d,part,tick,direction_role(d,tick/16));
}
/* An unavailable or resting foreground yields to the ensemble. Deliberate
 * closing space remains space; manual Lead can take the foreground elsewhere. */
static int direction_resolve(int planned,unsigned active,int manual_lead){
 if(planned==4)return 4;
 if(manual_lead)return 0;
 return planned<3&&!(active&(1u<<planned))?3:planned;
}
