// SPDX-License-Identifier: GPL-3.0-only
using System;using System.Text;using System.Runtime.InteropServices;
internal static class Engine {
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern int pc_direction_get(int p);
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern void pc_direction_set(int p,int v);
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern int pc_direction_stat(int p);
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern int pc_direction_preview(int bar);
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern int pc_bank_get(int part);
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern void pc_bank_set(int part,int v);
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern int pc_bank_stat(int field);
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern int pc_bank_own(int scene);
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern int pc_tool_group_count();
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern IntPtr pc_tool_group_name(int i);
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern int pc_tool_group_param(int i,int j);
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern int pc_tool_state(int kind);
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern void pc_tool_set(int kind,int value);
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern void pc_tool_action(int action);
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern int pc_macro_get(int i);
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern void pc_macro_set(int i,int value);
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern IntPtr pc_fx_name(int i);
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern int pc_param_is_mask(int p);
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern int pc_param_is_midi(int p);
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern int pc_pool_get();
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern int pc_pool_set(int mask);
 [DllImport("nightclaw-engine.dll",CallingConvention=CallingConvention.Cdecl)] public static extern IntPtr pc_pool_note_name(int step);
 const string D="nightclaw-engine.dll";
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_init();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_scene_count();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] static extern IntPtr pc_scene_name(int i);
 public static string SceneName(int i){return Marshal.PtrToStringAnsi(pc_scene_name(i));}
 // The creature cast (18 November 2026): each scene's Creature 2 (middle distance) and 3 (far), slot 1 or 2, -1 none;
 // Answers 0..100, the project's; Return to classic clears every scene's cast and sets Answers to 0.
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_cast_get(int slot);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_cast_set(int slot,int creature);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_answers_get();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_answers_set(int v);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_cast_clear();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_creature_count();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] static extern IntPtr pc_creature_name(int k);
 public static string CreatureName(int k){return Marshal.PtrToStringAnsi(pc_creature_name(k));}
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_scene_current();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_scene(int i);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_param_count();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] static extern IntPtr pc_param_name(int p);
 public static string ParamName(int p){return Marshal.PtrToStringAnsi(pc_param_name(p));}
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_get(int p);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_min(int p);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_max(int p);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_set(int p,int v);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_track_param(int t,int c);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_voice_param(int t);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] static extern void pc_value_text(int p,int v,StringBuilder s);
 public static string ValueText(int p,int v){var s=new StringBuilder(128);pc_value_text(p,v,s);return s.ToString();}
 // SAURUS's controls on a dinosaur voice (pc_engine.c pc_saurus_*), by set: 0-3 the tracks (the Drone's Sauropod, the
 // Lead's Rex Roar), 4-6 the creature calls' cast slots (the scene's creature, Creature 2, Creature 3). min/max with set -1:
 // any creature's range. pc_saurus_sound: the set's voice in its track's list, or its creature; -1 none.
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_saurus_count();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_saurus_sets();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_saurus_active(int set);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_saurus_sound(int set);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_saurus_min(int set,int k);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_saurus_max(int set,int k);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_saurus_custom(int set,int k);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_saurus_get(int set,int k);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_saurus_set(int set,int k,int v);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_saurus_reset(int set);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] static extern void pc_saurus_text(int set,int k,int v,StringBuilder s);
 public static string SaurusText(int set,int k,int v){var s=new StringBuilder(64);pc_saurus_text(set,k,v,s);return s.ToString();}
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern uint pc_envelope_ms10(int value);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_master_get();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_envelope_get(int t,int s);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_envelope_set(int t,int s,int v);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_beat();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] static extern IntPtr pc_beat_name(int i);
 public static string BeatName(int i){return Marshal.PtrToStringAnsi(pc_beat_name(i));}
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_beat_set(int i);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_percussion_decay_id();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_global_id(int i);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_master(int v);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_play(int on);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_playing();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_pad_note(int degree);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_note(int n,int on);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_call(int n);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_panic();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_planner_get(int p);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_planner_set(int p,int v);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_replan();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_plan_count();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_plan_event(int i,int f);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_tick();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_note_velocity(int note,int velocity);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_bend(int cents);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_sixteenth();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_cycle();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern float pc_peak();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern void pc_render([Out]float[] output,int frames);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_save_size();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_save([Out]byte[] data,int n);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_load(byte[] data,int n);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_audio_devices();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl,CharSet=CharSet.Unicode)] public static extern void pc_audio_name(int i,StringBuilder name,int cap);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_audio_start(int index);
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_audio_stop();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern int pc_audio_error();
 [DllImport(D,CallingConvention=CallingConvention.Cdecl)] public static extern float pc_audio_load();
}
