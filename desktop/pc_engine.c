/* SPDX-License-Identifier: GPL-3.0-only */
#include <stdint.h>
#include <string.h>
#include <math.h>
#ifdef _WIN32
#include <windows.h>
#define API __declspec(dllexport)
static CRITICAL_SECTION guard;
static int guard_ready;
void pc_lock(void){if(guard_ready)EnterCriticalSection(&guard);}
void pc_unlock(void){if(guard_ready)LeaveCriticalSection(&guard);}
#else
#define API
void pc_lock(void){}
void pc_unlock(void){}
#endif
#include "../firmware/src/app/app.h"
#include "../firmware/src/pt/pt.h"
int plat_store_load(uint32_t o,void *p,uint32_t n){(void)o;(void)p;(void)n;return -1;}
int plat_store_save(uint32_t o,const void *p,uint32_t n){(void)o;(void)p;(void)n;return 0;}
void en_midi_out(uint32_t a,uint32_t b,uint32_t c){(void)a;(void)b;(void)c;}
#include "../firmware/src/app/project.c"
#include "planner.h"
#include "conductor.h"
extern void en_lead_auto(int on);
void pc_sampler_silence(void);
void pc_sampler_reset(void);
void pc_sampler_scene(int scene);
int pc_sampler_scene_get(int scene,int track);
int pc_sampler_scene_level(int scene,int track);
int pc_sampler_scene_set(int scene,int track,int inst,int level);
void pc_sampler_commit(void);
int pc_sample_find(const char *name);
const char *pc_sample_name(int i);
int pc_sample_get(int track);
int pc_sample_set(int track,int i);
int pc_sample_level_get(int track);
void pc_sample_level(int track,int level);
extern void en_desktop_lead_note(int note,int velocity);
extern void en_desktop_lead_bend(float semis);
static pc_planner planner;
static void tools_release(void);
static void tools_init(void);
static void release_note(void);
static pc_direction direction={0,70,85,7391,70};
extern void en_desktop_direction(int,int,int,int,int);
extern int en_desktop_direction_stat(int);
extern void en_desktop_direction_reset(void);
static void apply_direction(void){en_desktop_direction(direction.enabled,direction.strength,direction.space,direction.seed,direction.development);}
API int pc_direction_get(int p){return p==0?direction.enabled:p==1?direction.strength:p==2?direction.space:p==3?direction.seed:p==4?direction.development:-1;}
API int pc_direction_stat(int p){int v;pc_lock();v=en_desktop_direction_stat(p);pc_unlock();return v;}
API int pc_direction_preview(int bar){return direction_role(&direction,(uint32_t)bar);}
API void pc_direction_set(int p,int v){
 pc_lock();
 if(p==0){direction.enabled=!!v;if(direction.enabled){if(planner.enabled)release_note();planner.enabled=0;en_lead_auto(1);}}
 else if(p==1)direction.strength=v<0?0:v>100?100:v;
 else if(p==2)direction.space=v<0?0:v>100?100:v;
 else if(p==3)direction.seed=v<1?1:v;
 else if(p==4)direction.development=v<0?0:v>100?100:v;
 apply_direction();pc_unlock();
}
static double clock_samples;
static int tick_index,event_index,note=-1,off_tick=-1,playing,manual_note=-1;
static int master_gain=2400;
static int wait_bar;
static float peak;
static const int controls[7][4]={
 {P_CHORD,P_CCOL,P_MW0,P_DRREV},{P_SEQ,P_CUTOFF,P_MW1,P_SQREV},
 {P_LEAD,P_LTONE,P_MW2,P_LDREV},{P_SEQ2,P_S2CUT,P_MW3,P_S2REV},
 {P_CRACKLE,P_NCOL,P_MW4,P_NPLATE},{P_SKLEVEL,P_SKTONE,P_SKDENS,P_SKVERB},
 {P_CLLEVEL,P_CLTONE,P_CLCHANCE,P_CLVERB}};
static const int voices[7]={P_CVOICE,P_SVOICE,P_LVOICE,P_S2VOICE,P_NCHAR,-1,P_CLVOICE};
static int env_layer(int tr){return tr==4?EN_ENV_ATMOS:tr==6?PT_CALLS:tr<4?tr:-1;}
static void release_note(void){if(note>=0)en_lead_midi(note,0);note=-1;off_tick=-1;}
static void reset_clock(void){wait_bar=0;release_note();clock_samples=0;tick_index=0;event_index=0;}
static void flush(void){int32_t b[2];en_render(b,1,0);}
API void pc_init(void){
#ifdef _WIN32
 if(!guard_ready){InitializeCriticalSection(&guard);guard_ready=1;}
#endif
 pc_lock();pc_sampler_reset();en_init();tools_init();project_defaults();project_piece(2);proj.par[P_LVOICE]=3;pc_sampler_scene(proj.piece);
 pc_planner_init(&planner);direction=(pc_direction){0,70,85,7391,70};apply_direction();en_desktop_direction_reset();playing=0;manual_note=-1;project_apply();en_regrow();en_play(0);en_lead_auto(1);reset_clock();flush();pc_unlock();
}
API int pc_scene_count(void){return NPIECES;}
API const char *pc_scene_name(int i){return en_piece_name(i);}
API int pc_scene_current(void){return proj.piece;}
API void pc_scene(int i){if(i<0||i>=NPIECES)return;pc_lock();tools_release();release_note();project_piece(i);pc_sampler_scene(i);project_apply();en_regrow();en_play(playing);reset_clock();flush();pc_unlock();}
API int pc_param_count(void){return P_NPARAMS;}
API const char *pc_param_name(int p){return p>=0&&p<P_NPARAMS?en_param_info(p)->name:"";}
API int pc_get(int p){return p>=0&&p<P_NPARAMS?proj.par[p]:0;}
API int pc_min(int p){return p>=0&&p<P_NPARAMS?en_param_info(p)->lo:0;}
API int pc_max(int p){return p>=0&&p<P_NPARAMS?en_param_info(p)->hi:0;}
API void pc_set(int p,int v){if(p<0||p>=P_NPARAMS)return;pc_lock();const en_param_t *q=en_param_info(p);v=v<q->lo?q->lo:v>q->hi?q->hi:v;proj.par[p]=(int16_t)v;en_set(p,v);if(p==P_MODE){proj.pool=EN_MODE_POOL[v];en_pool(proj.pool);}pc_unlock();}
API int pc_track_param(int tr,int col){return tr>=0&&tr<7&&col>=0&&col<4?controls[tr][col]:-1;}
API int pc_voice_param(int tr){return tr>=0&&tr<7?voices[tr]:-1;}
API void pc_value_text(int p,int v,char *out){if(p>=0&&p<P_NPARAMS)en_param_text(p,v,out);else out[0]=0;}
API uint32_t pc_envelope_ms10(int v){return pt_envelope_ms10(v);}
API int pc_master_get(void){return master_gain;}
API int pc_envelope_get(int tr,int s){int l=env_layer(tr);return l>=0&&s>=0&&s<4?project_envelope(l,s):-1;}
API void pc_envelope_set(int tr,int s,int v){int l=env_layer(tr);if(l<0||s<0||s>3)return;pc_lock();project_envelope_set(l,s,v);pc_unlock();}
API int pc_beat(void){return project_drum_pattern();}
API const char *pc_beat_name(int i){return en_beat_name(i);}
API void pc_beat_set(int i){pc_lock();project_drum_pattern_set(i);en_drum_pattern(project_drum_pattern());pc_unlock();}
API int pc_percussion_decay_id(void){return P_SKDECAY;}
API int pc_global_id(int i){static const int ids[]={P_TEMPO,P_ROOT,P_MODE,P_MOTION,P_ECHO,P_REVERB,P_CLOUD,P_LDIN,P_BRIDGE,P_ARC,P_LMEM};return i>=0&&i<11?ids[i]:-1;}
API void pc_master(int v){pc_lock();master_gain=v<0?0:v>4096?4096:v;pc_unlock();}
API void pc_play(int on){pc_lock();playing=!!on;if(!playing){release_note();if(manual_note>=0)en_lead_midi(manual_note,0);manual_note=-1;}en_play(playing);pc_unlock();}
API int pc_playing(void){return playing;}
API int pc_pad_note(int degree){int scale[12],n=en_scale(proj.pool,scale);return 48+proj.par[P_ROOT]+(n?scale[degree%n]+12*(degree/n):2*degree);}
API void pc_note(int n,int on){pc_lock();if(on){release_note();if(manual_note>=0)en_lead_midi(manual_note,0);manual_note=n;en_lead_midi(n,1);}else if(n<0||n==manual_note){if(manual_note>=0)en_lead_midi(manual_note,0);manual_note=-1;}pc_unlock();}
/* A MIDI keyboard note with its velocity (1..127; 0 lets it go). pc_note stays the mouse pads' full-level note. */
API void pc_note_velocity(int n,int vel){if(vel<=0){pc_note(n,0);return;}pc_lock();release_note();if(manual_note>=0)en_lead_midi(manual_note,0);manual_note=n;en_desktop_lead_note(n,vel);pc_unlock();}
/* Pitch bend on the Lead, in cents (-1200..1200); 0 is no bend. */
API void pc_bend(int cents){pc_lock();en_desktop_lead_bend((float)(cents<-1200?-1200:cents>1200?1200:cents)/100.0f);pc_unlock();}
API void pc_call(int n){pc_lock();en_call(n);pc_unlock();}
API void pc_panic(void){pc_lock();pc_sampler_silence();en_desktop_lead_bend(0.0f);tools_release();release_note();manual_note=-1;playing=0;en_play(0);en_panic();pc_unlock();}
API int pc_planner_get(int p){switch(p){case 0:return planner.enabled;case 1:return planner.variation;case 2:return planner.space;case 3:return planner.memory;case 4:return planner.register_oct;case 5:return planner.seed;}return 0;}
API void pc_planner_set(int p,int v){
 pc_lock();if(p==0){planner.enabled=!!v;if(planner.enabled){direction.enabled=0;apply_direction();}en_lead_auto(!planner.enabled);reset_clock();if(planner.enabled&&playing)wait_bar=(int)(en_bars/16u+1u)*16;}
 else if(p>=1&&p<=3){v=v<0?0:v>100?100:v;if(p==1)planner.variation=v;if(p==2)planner.space=v;if(p==3)planner.memory=v;}
 else if(p==4)planner.register_oct=v<-2?-2:v>2?2:v;
 else if(p==5){planner.seed=v;planner.rng=(uint32_t)v? (uint32_t)v:1;planner.theme_count=planner.theme_next=0;pc_plan(&planner);reset_clock();}
 pc_unlock();
}
API void pc_replan(void){pc_lock();pc_plan(&planner);reset_clock();pc_unlock();}
API int pc_plan_count(void){return planner.count;}
API int pc_plan_event(int i,int field){if(i<0||i>=planner.count)return -1;pc_event *e=&planner.events[i];return field==0?e->tick:field==1?e->duration:field==2?e->degree:e->section;}
API int pc_tick(void){return tick_index;}
/* en_bars counts sixteenths, not bars (amb.h); a bar is 16 of them. */
API int pc_sixteenth(void){return (int)en_bars;}
API int pc_cycle(void){return (int)planner.cycles;}
API float pc_peak(void){return peak;}
static void planner_tick(void){
 if(tick_index>=PC_PLAN_TICKS){release_note();pc_plan(&planner);tick_index=event_index=0;}
 if(off_tick>=0&&tick_index>=off_tick)release_note();
 while(event_index<planner.count&&planner.events[event_index].tick<=tick_index){
  pc_event *e=&planner.events[event_index++];
  if(e->tick==tick_index&&manual_note<0){
   int scale[12],n=en_scale(proj.pool,scale),deg=e->degree;
   int root=proj.par[P_ROOT];
   if(!(e->section==3&&e->tick==500))deg+=en_deg_of(proj.pool,((int)en_chord_root-root+12)%12);
   int semi=n?scale[deg%n]+12*(deg/n):deg*2;
   release_note();note=48+root+semi+12*planner.register_oct;en_lead_midi(note,1);off_tick=tick_index+e->duration;
  }
 }
 tick_index++;
}
API void pc_render(float *out,int frames){
 int32_t b[256];int done=0,j;pc_lock();peak=0;
 while(done<frames){int n=frames-done;if(n>128)n=128;
  if(wait_bar&&(int)en_bars>=wait_bar)wait_bar=0;
  if(planner.enabled&&playing&&!wait_bar){double length=EN_SR*60.0/(proj.par[P_TEMPO]*4.0);if(clock_samples<=0){planner_tick();clock_samples+=length;}if(n>(int)ceil(clock_samples))n=(int)ceil(clock_samples);clock_samples-=n;}
  en_render(b,(uint32_t)n,(uint32_t)master_gain);
  for(j=0;j<2*n;j++){float x=b[j]*(1.0f/8388608.0f);out[done*2+j]=x;if(fabsf(x)>peak)peak=fabsf(x);}
  done+=n;
 }
 pc_unlock();
}
/* Versioned desktop project: all scenes plus motif bank and planner settings. */
typedef struct {uint32_t magic,version,size,hash;project_t project;pc_planner plan;int32_t gain;} pc_saved;
static uint32_t checksum(const uint8_t *p,int n){uint32_t h=2166136261u;while(n--)h=(h^*p++)*16777619u;return h;}
typedef struct {int enabled,strength,space,seed;} pc_direction_v2;
typedef struct {pc_saved legacy;pc_direction_v2 direction;} pc_saved_v2;
typedef struct {pc_saved legacy;pc_direction direction;} pc_saved_v3;
/* v4 (test builds of 15 November 2026 only): one recorded instrument per track for every scene. v5: each scene's
 * recorded instrument on the Drone, Sequence, Lead and Sequence 2 (by folder name; empty: none) and its level */
typedef struct {pc_saved_v3 v3;char sample[4][32];int32_t sample_level[4];} pc_saved_v4;
typedef struct {pc_saved_v3 v3;char sample[NPIECES][4][32];int32_t sample_level[NPIECES][4];} pc_saved_v5;
API int pc_save_size(void){return sizeof(pc_saved_v5);}
API int pc_save(uint8_t *out,int cap){pc_saved_v5 v;pc_saved *s=&v.v3.legacy;int t,a;if(cap<(int)sizeof v)return -1;pc_lock();keep();memset(&v,0,sizeof v);s->magic=0x3150434e;s->version=5;s->size=sizeof v;s->project=proj;s->plan=planner;s->gain=master_gain;v.v3.direction=direction;for(a=0;a<NPIECES;a++)for(t=0;t<4;t++){int k=pc_sampler_scene_get(a,t);if(k>=0)strncpy(v.sample[a][t],pc_sample_name(k),31);v.sample_level[a][t]=pc_sampler_scene_level(a,t);}s->hash=checksum((uint8_t*)&v+16,sizeof v-16);memcpy(out,&v,sizeof v);pc_unlock();return sizeof v;}
API int pc_load(const uint8_t *data,int len){
 pc_saved s;pc_direction d={0,70,85,7391,70};project_t prior;int i,l,k;static pc_saved_v5 v5;int version;
 if(len!=(int)sizeof s&&len!=(int)sizeof(pc_saved_v2)&&len!=(int)sizeof(pc_saved_v3)&&len!=(int)sizeof(pc_saved_v4)&&len!=(int)sizeof(pc_saved_v5))return -1;
 memcpy(&s,data,sizeof s);
 if(s.magic!=0x3150434e||s.size!=(uint32_t)len||s.hash!=checksum(data+16,len-16))return -1;
 if(s.version==1){if(len!=(int)sizeof s)return -1;}
 else if(s.version==2){if(len!=(int)sizeof(pc_saved_v2))return -1;memcpy(&d,data+sizeof s,sizeof(pc_direction_v2));}
 else if(s.version==3){if(len!=(int)sizeof(pc_saved_v3))return -1;memcpy(&d,data+sizeof s,sizeof d);}
 else if(s.version==4){pc_saved_v4 v4;if(len!=(int)sizeof(pc_saved_v4))return -1;memcpy(&v4,data,sizeof v4);d=v4.v3.direction;memset(&v5,0,sizeof v5);   /* (v4: its tracks' choice in every scene) */
  for(i=0;i<4;i++){if(v4.sample_level[i]<0||v4.sample_level[i]>100||memchr(v4.sample[i],0,32)==NULL)return -1;for(k=0;k<NPIECES;k++){memcpy(v5.sample[k][i],v4.sample[i],32);v5.sample_level[k][i]=v4.sample_level[i];}}}
 else if(s.version==5){if(len!=(int)sizeof(pc_saved_v5))return -1;memcpy(&v5,data,sizeof v5);d=v5.v3.direction;for(k=0;k<NPIECES;k++)for(i=0;i<4;i++)if(v5.sample_level[k][i]<0||v5.sample_level[k][i]>100||memchr(v5.sample[k][i],0,32)==NULL)return -1;}
 else return -1;
 version=(int)s.version;
 if(d.enabled<0||d.enabled>1||d.strength<0||d.strength>100||d.space<0||d.space>100||d.seed<1||d.development<0||d.development>100||(d.enabled&&s.plan.enabled))return -1;
 if(s.plan.count<0||s.plan.count>PC_PLAN_EVENTS||s.plan.theme_count>8||s.plan.theme_next>=8||s.plan.enabled<0||s.plan.enabled>1||s.plan.variation<0||s.plan.variation>100||s.plan.space<0||s.plan.space>100||s.plan.memory<0||s.plan.memory>100||s.plan.register_oct<-2||s.plan.register_oct>2||s.gain<0||s.gain>4096)return -1;
 for(i=0;i<NPIECES;i++)for(l=0;l<EN_ENV_LAYERS;l++)for(k=0;k<4;k++)if(s.project.envelope[i][l][k]>128)return -1;
 for(i=0;i<s.plan.count;i++)if(s.plan.events[i].tick>=PC_PLAN_TICKS||s.plan.events[i].degree>6||!s.plan.events[i].duration||s.plan.events[i].section>3)return -1;
 pc_lock();prior=proj;proj=s.project;if(!project_valid()){proj=prior;pc_unlock();return -1;}
 tools_release();en_panic();direction=d;apply_direction();en_desktop_direction_reset();planner=s.plan;master_gain=s.gain;manual_note=-1;playing=0;project_apply();en_regrow();en_lead_auto(!planner.enabled);en_play(0);reset_clock();flush();
 pc_sampler_reset();   /* (a project before v4 had none) */
 if(version>=4)for(k=0;k<NPIECES;k++)for(i=0;i<4;i++)pc_sampler_scene_set(k,i,pc_sample_find(v5.sample[k][i]),v5.sample_level[k][i]);
 pc_sampler_commit();pc_sampler_scene(proj.piece);pc_unlock();
 return 0;
}

#include "tool_groups.h"
static int tool_state[7]={0};
static void tools_init(void){memset(tool_state,0,sizeof tool_state);}
API int pc_tool_state(int kind){return kind>=0&&kind<7?tool_state[kind]:0;}
API void pc_tool_set(int kind,int value){
 if(kind<0||kind>=7)return;pc_lock();
 if(kind==0){value=!!value;en_freeze(value);}
 if(kind==1){value=!!value;en_lock(value);}
 if(kind==2){value&=127;en_mute(value);}
 if(kind==3){value&=65535;en_fx(value);}
 if(kind==4){value&=7;en_move(value);}
 if(kind==5){value&=31;en_perf(value);}
 if(kind==6){value=!!value;en_calls_auto(value);}
 tool_state[kind]=value;flush();pc_unlock();
}
API int pc_macro_get(int i){int v;if(i<0||i>=EN_NMAC)return 0;pc_lock();v=en_macro_now(i);pc_unlock();return v==EN_MAC_BUSY?0:v;}
API void pc_macro_set(int i,int v){if(i<0||i>=EN_NMAC)return;pc_lock();en_macro(i,v<-50?-50:v>50?50:v);flush();pc_unlock();}
API const char *pc_fx_name(int i){return i>=0&&i<EN_NFX?EN_FX_NAME[i]:"";}
API int pc_param_is_mask(int p){return p==P_SGATE0||p==P_SGATE1||p==P_SOCT0||p==P_SOCT1||p==P_SACC0||p==P_SACC1||p==P_SSKIP0;}
API int pc_param_is_midi(int p){return p==P_MIDI;}
static void tools_release(void){int i;en_freeze(0);en_lock(0);en_mute(0);en_fx(0);en_move(0);en_perf(0);for(i=0;i<6;i++)tool_state[i]=0;for(i=0;i<EN_NMAC;i++)en_macro(i,0);}
API void pc_tool_action(int action){
 pc_lock();
 if(action==0)en_next();
 else if(action==1){tools_release();en_seq(0);proj.slot[proj.piece].pings_ok=0;en_regrow();}
 else if(action==2)en_lead_forget();
 else if(action==3)en_prog_rewalk();
 else if(action==4){int t;tools_release();project_piece_reset();for(t=0;t<4;t++)pc_sampler_scene_set(proj.piece,t,-1,50);pc_sampler_commit();pc_sampler_scene(proj.piece);project_apply();en_regrow();}
 else if(action==5)en_call(-1);
 flush();pc_unlock();
}

API int pc_pool_get(void){return proj.pool;}
API const char *pc_pool_note_name(int step){return EN_NOTE_NAME[(proj.par[P_ROOT]+step+120)%12];}
API int pc_pool_set(int mask){int n=0,i;if(!(mask&1)||(mask&~4095))return -1;for(i=0;i<12;i++)n+=(mask>>i)&1;if(n<3)return -1;pc_lock();proj.pool=(uint16_t)mask;en_pool(proj.pool);flush();pc_unlock();return 0;}
