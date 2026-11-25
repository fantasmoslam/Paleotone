// SPDX-License-Identifier: GPL-3.0-only
using System;using System.IO;using System.Text;using System.Threading;
static class Tests {
 static void Check(bool ok,string message){if(!ok)throw new Exception(message);}
 static string Plan(){var s=new StringBuilder();for(int i=0;i<Engine.pc_plan_count();i++)for(int f=0;f<4;f++)s.Append(Engine.pc_plan_event(i,f)).Append(',');return s.ToString();}
 static float Render(int frames){float peak=0;var b=new float[256];while(frames>0){int n=Math.Min(128,frames);Engine.pc_render(b,n);for(int i=0;i<n*2;i++){Check(!float.IsNaN(b[i])&&!float.IsInfinity(b[i])&&Math.Abs(b[i])<=1.05f,"finite bounded audio");peak=Math.Max(peak,Math.Abs(b[i]));}frames-=n;}return peak;}
 // Long-session check: an offline render through the app's engine calls, a scene a minute
 // with the Conductor switched every ten minutes, MIDI-style notes with velocity and bend,
 // and a project save/load every ten minutes. Fails on non-finite or unbounded audio, a
 // scene falling silent, or memory/handle growth after warm-up.
 public static int Soak(string dir,int minutes){Directory.CreateDirectory(dir);var log=new StringBuilder();try{
  var proc=System.Diagnostics.Process.GetCurrentProcess();long mem0=0;int handles0=0;var clock=System.Diagnostics.Stopwatch.StartNew();
  Engine.pc_init();Engine.pc_master(2048);int frames=44100*60;var b=new float[256];double slowest=1e9;
  for(int m=0;m<minutes;m++){
   if(m%10==0){Engine.pc_direction_set(0,(m/10)%2);var data=new byte[Engine.pc_save_size()];Check(Engine.pc_save(data,data.Length)==data.Length,"soak save");Check(Engine.pc_load(data,data.Length)==0,"soak load");}
   Engine.pc_scene(m%Engine.pc_scene_count());Engine.pc_play(1);float peak=0;long t0=clock.ElapsedMilliseconds;
   for(int f=0,k=0;f<frames;f+=128,k++){
    if(k%2000==700)Engine.pc_note_velocity(60+(k/2000)%12,40+(k*7)%88);
    if(k%2000==900)Engine.pc_bend(((k/2000)%5-2)*100);
    if(k%2000==1400){Engine.pc_note_velocity(60+(k/2000)%12,0);Engine.pc_bend(0);}
    Engine.pc_render(b,128);for(int i=0;i<256;i++){if(float.IsNaN(b[i])||float.IsInfinity(b[i])||Math.Abs(b[i])>1.05f)Check(false,"finite bounded audio at minute "+m);peak=Math.Max(peak,Math.Abs(b[i]));}}
   Check(peak>.0001,"scene "+m%Engine.pc_scene_count()+" audible at minute "+m);
   double rt=60000.0/Math.Max(1,clock.ElapsedMilliseconds-t0);slowest=Math.Min(slowest,rt);
   proc.Refresh();GC.Collect();if(m==2){mem0=proc.PrivateMemorySize64;handles0=proc.HandleCount;}
   if(m%10==9||m==minutes-1)log.AppendLine("minute "+(m+1)+" scene "+m%Engine.pc_scene_count()+" peak "+peak.ToString("0.000")+" realtime x"+rt.ToString("0")+" private "+(proc.PrivateMemorySize64>>10)+" KB handles "+proc.HandleCount);
  }
  Engine.pc_panic();proc.Refresh();
  if(minutes>3){Check(proc.PrivateMemorySize64-mem0<16L<<20,"memory grew "+((proc.PrivateMemorySize64-mem0)>>10)+" KB");Check(proc.HandleCount-handles0<32,"handles grew "+(proc.HandleCount-handles0));}
  Check(slowest>2,"render slower than twice real time");
  log.AppendLine("PASS: "+minutes+" minutes rendered; slowest minute x"+slowest.ToString("0")+" real time.");File.WriteAllText(Path.Combine(dir,"soak.log"),log.ToString());return 0;
 }catch(Exception e){log.AppendLine("FAIL "+e);File.WriteAllText(Path.Combine(dir,"soak.log"),log.ToString());return 1;}}
 public static int Run(string dir){Directory.CreateDirectory(dir);var log=new StringBuilder();try{
  Engine.pc_init();Check(Engine.pc_scene_count()==30,"30 scenes (the 20 factory scenes and the ten with palettes)");Check(Engine.pc_playing()==0,"silent transport on startup");
  for(int i=0;i<Engine.pc_scene_count();i++){Engine.pc_scene(i);Engine.pc_play(1);float p=Render(44100*3);Check(p>.0001,"scene audible "+i);Engine.pc_play(0);log.AppendLine("scene "+i+" "+Engine.SceneName(i)+" peak "+p);}
  Engine.pc_scene(2);Engine.pc_planner_set(0,1);Engine.pc_planner_set(5,12345);string a=Plan();Engine.pc_planner_set(5,12345);Check(a==Plan(),"reproducible lookahead");
  Check(Engine.pc_plan_count()>30,"nonempty developed plan");int prior=-1;
  for(int i=0;i<Engine.pc_plan_count();i++){int tick=Engine.pc_plan_event(i,0);Check(tick>prior&&tick<512,"ordered plan");prior=tick;Check(Engine.pc_plan_event(i,2)>=0&&Engine.pc_plan_event(i,2)<=6,"diatonic notes");}
  int last=Engine.pc_plan_count()-1;Check(Engine.pc_plan_event(last,0)==500&&Engine.pc_plan_event(last,2)==0,"tonic resolution");
  Engine.pc_planner_set(0,0);Engine.pc_play(1);for(int g=0;g<4000&&Engine.pc_sixteenth()%16!=5;g++)Render(128);Check(Engine.pc_sixteenth()%16==5,"reached mid-bar");
  Engine.pc_planner_set(0,1);for(int g=0;g<4000&&Engine.pc_tick()==0;g++)Render(128);int entry=Engine.pc_sixteenth()%16;Check(Engine.pc_tick()>0&&entry<=1,"planner enabled mid-bar waits for the next bar line (entered at sixteenth "+entry+")");
  Engine.pc_play(1);Check(Render(44100*15)>.001,"expanded composer audible");
  Engine.pc_set(Engine.pc_global_id(0),160);int cycle=Engine.pc_cycle();Render(44100*52);Check(Engine.pc_cycle()>cycle,"full 32-bar form completes and develops another plan");
  Engine.pc_note(60,1);Render(4410);Engine.pc_note(60,0);Engine.pc_play(0);Render(4410);
  Engine.pc_envelope_set(2,0,100);Engine.pc_envelope_set(2,3,95);
  var data=new byte[Engine.pc_save_size()];Check(Engine.pc_save(data,data.Length)==data.Length,"save snapshot");
  File.WriteAllBytes(Path.Combine(dir,"test-project.nightclaw"),data);
  Engine.pc_init();Check(Engine.pc_load(data,data.Length)==0,"load project");Check(Engine.pc_envelope_get(2,0)==100,"ADSR persisted");Check(Engine.pc_planner_get(5)==12345,"seed persisted");Check(Engine.pc_planner_get(0)==1,"planner mode persisted");
  byte[] bad=(byte[])data.Clone();bad[bad.Length-4]^=1;Check(Engine.pc_load(bad,bad.Length)!=0,"corrupt file rejected");Check(Engine.pc_envelope_get(2,0)==100,"failed load leaves current project intact");
  byte[] mislabeled=(byte[])data.Clone();mislabeled[4]=2;Check(Engine.pc_load(mislabeled,mislabeled.Length)!=0,"version-3-sized file labeled version 2 rejected");Check(Engine.pc_envelope_get(2,0)==100,"rejected version label leaves current project intact");
  Engine.pc_direction_set(0,1);Check(Engine.pc_planner_get(0)==0,"conductor restores original Lead generator");
  Engine.pc_direction_set(1,93);Engine.pc_direction_set(2,77);Engine.pc_direction_set(3,123456);
  data=new byte[Engine.pc_save_size()];Check(Engine.pc_save(data,data.Length)==data.Length,"save conductor");
  Engine.pc_init();Check(Engine.pc_load(data,data.Length)==0,"load conductor");
  Check(Engine.pc_direction_get(0)==1&&Engine.pc_direction_get(1)==93&&Engine.pc_direction_get(2)==77&&Engine.pc_direction_get(3)==123456,"direction persisted");
  Engine.pc_bank_set(0,75);Engine.pc_bank_set(1,40);Engine.pc_bank_set(2,60);Engine.pc_bank_set(3,25);data=new byte[Engine.pc_save_size()];Check(Engine.pc_save(data,data.Length)==data.Length,"save bank");
  Engine.pc_init();for(int p=0;p<4;p++)Check(Engine.pc_bank_get(p)==0,"a new project's phrase bank "+p+" is off");Check(Engine.pc_load(data,data.Length)==0&&Engine.pc_bank_get(0)==75&&Engine.pc_bank_get(1)==40&&Engine.pc_bank_get(2)==60&&Engine.pc_bank_get(3)==25,"every part's phrase bank persisted");
  for(int p=1;p<4;p++)Engine.pc_bank_set(p,0);
  Engine.pc_bank_set(0,100);int banked=0;
  for(int i=0;i<Engine.pc_scene_count();i++){Engine.pc_scene(i);Engine.pc_play(1);Check(Render(44100*3)>.0001,"directed scene audible "+i);banked+=Engine.pc_bank_stat(1);Engine.pc_play(0);}
  Check(banked>0,"the Lead takes ideas from the phrase bank");Engine.pc_bank_set(0,0);
  log.AppendLine("PASS: conductor and Lead bank persisted; all thirty directed scenes finite, bounded and audible with the bank on ("+banked+" bank ideas).");
  // Every part's bank on: each scene twenty seconds (a window the Conductor gives a sequence comes by then).
  int[] taken=new int[4];for(int p=0;p<4;p++)Engine.pc_bank_set(p,100);
  for(int i=0;i<Engine.pc_scene_count();i++){Engine.pc_scene(i);Engine.pc_play(1);Check(Render(44100*20)>.0001,"every bank on: scene audible "+i);for(int p=1;p<4;p++)taken[p]+=Engine.pc_bank_stat(20+p);taken[0]+=Engine.pc_bank_stat(20);Engine.pc_play(0);}
  Check(taken[1]+taken[2]>0,"the sequences play phrases from their banks");Check(taken[3]>0,"the Skin drums play phrases from their bank");
  for(int p=0;p<4;p++)Engine.pc_bank_set(p,0);
  log.AppendLine("PASS: every part's phrase bank persisted; all thirty scenes finite, bounded and audible with every bank on (bass "+taken[1]+", accompaniment "+taken[2]+", drums "+taken[3]+" phrases; the Lead's answers "+taken[0]+").");
  // The creature cast: a new project has each scene's own and Answers 40; a project keeps a scene's choice and Answers;
  // Return to classic's clear empties every scene.
  Engine.pc_init();Check(Engine.pc_answers_get()==40&&Engine.pc_cast_get(1)>=0,"a new project's cast");Engine.pc_scene(4);Engine.pc_cast_set(1,Engine.pc_creature_count()-1);Engine.pc_cast_set(2,-1);Engine.pc_answers_set(65);data=new byte[Engine.pc_save_size()];Check(Engine.pc_save(data,data.Length)==data.Length,"save cast");
  Engine.pc_init();Check(Engine.pc_load(data,data.Length)==0&&Engine.pc_scene_current()==4&&Engine.pc_cast_get(1)==Engine.pc_creature_count()-1&&Engine.pc_cast_get(2)==-1&&Engine.pc_answers_get()==65,"the cast persisted");
  for(int k=0;k<Engine.pc_creature_count();k++)Check(!string.IsNullOrEmpty(Engine.CreatureName(k))&&Engine.CreatureName(k).Length<=9,"creature name "+k);Check(Engine.pc_creature_count()==43&&Engine.CreatureName(42)=="Big Rex","43 creatures: Classic's 20, Layered SAURUS 2's 22, then Big Rex");
  Engine.pc_cast_clear();Check(Engine.pc_cast_get(1)==-1&&Engine.pc_cast_get(2)==-1&&Engine.pc_answers_get()==0,"Return to classic clears the cast");Engine.pc_scene(0);Check(Engine.pc_cast_get(1)==-1,"Return to classic clears every scene's cast");
  log.AppendLine("PASS: the creature cast persisted per scene, Answers per project; Return to classic clears them.");
  // SAURUS's controls: the voice's own in a new project; a project keeps each scene's (v9 and on), the scene's creature's with
  // the Drone's; Reset scene brings the voice's own back.
  {Engine.pc_init();int dv=Engine.pc_voice_param(0);Engine.pc_scene(5);Engine.pc_set(dv,Engine.pc_max(dv)-1);   /* (the Sauropod, before the Drone's Surge) */Check(Engine.pc_saurus_active(0)!=0&&Engine.pc_saurus_custom(0,1)==0&&Engine.pc_saurus_get(0,0)==14,"Sauropod's own SAURUS controls");Engine.pc_saurus_set(0,1,20);Engine.pc_saurus_set(0,12,-30);Engine.pc_saurus_set(4,6,9);data=new byte[Engine.pc_save_size()];Check(Engine.pc_save(data,data.Length)==data.Length&&data[4]==14,"save SAURUS");
   Engine.pc_init();Check(Engine.pc_load(data,data.Length)==0&&Engine.pc_scene_current()==5&&Engine.pc_saurus_get(0,1)==20&&Engine.pc_saurus_get(0,12)==-30&&Engine.pc_saurus_get(4,6)==9&&Engine.pc_saurus_custom(5,6)==0,"SAURUS persisted");Engine.pc_scene(6);Check(Engine.pc_saurus_custom(0,1)==0,"SAURUS kept per scene");Engine.pc_scene(5);Engine.pc_tool_action(4);Check(Engine.pc_saurus_custom(0,1)==0,"Reset scene did not bring the voice's own SAURUS controls back");Check(Engine.SaurusText(0,0,14)=="TUNED"&&Engine.SaurusText(0,10,5)=="1/4","SAURUS value text");
   log.AppendLine("PASS: SAURUS's controls: the voice's own, kept per scene in the project (the creatures' too), back to the voice's own on Reset scene.");}
  // The instruments modelled on recordings (the last voices of the Drone, Sequence, Lead and Sequence 2 lists; on the
  // Drone and the Lead, the dinosaur voice after them): each track on its last three plays audibly, finite and bounded,
  // and a project keeps the choice.
  Engine.pc_direction_set(0,0);Engine.pc_scene(2);
  for(int tr=0;tr<4;tr++){int p=Engine.pc_voice_param(tr),top=Engine.pc_max(p)-1;   /* (each melodic track's list ends in its Surge) */for(int v=top;v>top-3;v--){Engine.pc_set(p,v);Engine.pc_play(1);if(tr==2){Engine.pc_note(57,1);}Check(Render(44100*3)>.0001,"last voices audible: "+Engine.ValueText(p,v));if(tr==2)Engine.pc_note(57,0);Engine.pc_play(0);Render(4410);}
   var md=new byte[Engine.pc_save_size()];Check(Engine.pc_save(md,md.Length)==md.Length,"save a last voice");Engine.pc_set(p,0);Check(Engine.pc_load(md,md.Length)==0&&Engine.pc_get(p)==top-2,"last voice persisted: "+Engine.ValueText(p,top-2));Engine.pc_set(p,0);}
  log.AppendLine("PASS: the modelled instruments and the dinosaur voices play on the Drone, Sequence, Lead and Sequence 2 and are saved.");
  // Each melodic track's plugin slot on Windows (vst_host.c through the DLL; slot t is track t's, the Lead's slot 2): the
  // self-test's own instrument from qa\ beside the exe (build-engine.sh builds it) plays on the Lead, keeps its patch and
  // settings in a project, and a missing one keeps its slot; skipped, and said so, when the build has no qa folder.
  {string ts=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"qa","NightClaw Test Synth.vst3");int lp=Engine.pc_voice_param(2);
   Check(Engine.pc_plug_slots()==4,"a plugin slot for each melodic track");
   for(int t=0;t<4;t++)Check(Engine.pc_plug_voice(t)==Engine.pc_max(Engine.pc_voice_param(t))&&Engine.pc_plug_param(t)==Engine.pc_voice_param(t),"track "+t+"'s Surge last on its list");
   Check(Engine.PlugLoad(1,Path.Combine(dir,"no such plugin.vst3"))!=0&&Engine.pc_plug_status(1)==2&&Engine.PlugError(1).Length>0,"a missing plugin says why");Engine.pc_plug_clear(1);Check(Engine.pc_plug_status(1)==0,"cleared slot empty");
   if(Directory.Exists(ts)){
    Check(Engine.PlugLoad(2,ts)==0&&Engine.pc_plug_status(2)==1&&Engine.PlugName(2)=="NightClaw Test Synth"&&Engine.pc_plug_has_bend(2)!=0,"test plugin loads: "+Engine.PlugError(2));
    Engine.pc_set(lp,Engine.pc_plug_voice(2));Check(Engine.ValueText(lp,Engine.pc_plug_voice(2)).IndexOf("NightClaw",StringComparison.OrdinalIgnoreCase)>=0,"the Lead names the plugin: "+Engine.ValueText(lp,Engine.pc_plug_voice(2)));
    Engine.pc_play(1);Engine.pc_note(57,1);float on=Render(44100);Engine.pc_note(57,0);Engine.pc_play(0);Render(4410);Check(on>.001f,"the plugin plays on the Lead ("+on+")");   /* (letting go, tails and every control: test_plugins.c) */
    Engine.pc_plug_gain_set(2,-6);Engine.pc_plug_bend_set(2,12);
    var pd=new byte[Engine.pc_save_size()];Check(Engine.pc_save(pd,pd.Length)==pd.Length&&pd[4]==14,"save with a plugin");Engine.pc_plug_clear(2);Engine.pc_set(lp,0);
    Check(Engine.pc_load(pd,pd.Length)==0&&Engine.pc_plug_status(2)==1&&Engine.pc_get(lp)==Engine.pc_plug_voice(2)&&Engine.pc_plug_gain_get(2)==-6&&Engine.pc_plug_bend_get(2)==12,"the plugin and its settings persisted");
    Engine.pc_plug_clear(2);Engine.pc_set(lp,0);log.AppendLine("PASS: a VST3 instrument on the Lead's slot: loads, plays, saved with its settings; a missing one says why.");}
   else log.AppendLine("No qa\\NightClaw Test Synth.vst3 beside the exe: the plugin playback test skipped (the slots and a missing plugin checked).");}
  // Surge XT as the engine on Windows (when the build ships it, Surge\ beside the exe): it starts on all four melodic
  // tracks, each plays it, a factory patch loads by its file and is named, NightClaw's skin is Surge's default; then
  // the engine is set back to the tracks' own voices for the tests after
  {string sp=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"Surge","Surge XT.vst3");
   if(Directory.Exists(sp)){Engine.pc_init();
    Check(Engine.SurgeStart(sp)==0&&Engine.pc_surge_engine()!=0,"Surge starts on every melodic track: "+Engine.PlugError(0));
    for(int t=0;t<4;t++){Check(Engine.pc_plug_status(t)==1&&Engine.PlugName(t)=="Surge XT","track "+t+" on Surge XT ("+Engine.PlugName(t)+")");Check(Engine.pc_plug_mapped(t)!=0,"track "+t+"'s knobs are its Surge's");}
    {int tone=Engine.pc_track_param(2,1);string tx=Engine.ValueText(tone,Engine.pc_get(tone));Check(tx.EndsWith("Hz"),"the Lead's Tone reads Surge's cutoff ("+tx+")");   /* (step 2: the knobs Surge's own controls) */
     Engine.pc_plug_bend_set(2,30);Check(Engine.pc_plug_bend_get(2)==24,"Surge's bend range at most 24 ("+Engine.pc_plug_bend_get(2)+")");Engine.pc_plug_bend_set(2,2);}
    string tolk=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"Surge","SurgeXTData","patches_factory","Leads","Tolk.fxp");
    Check(Engine.PlugPreset(2,tolk)==0&&Engine.PlugPatch(2)=="Tolk","a factory patch on the Lead: "+Engine.PlugPatch(2));
    {string dy=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"Surge","SurgeXTUserData","Patches","Dylan");int nd=Directory.Exists(dy)?Directory.GetFiles(dy,"*.fxp").Length:0;   /* (Dylan's presets, shipped: the User category) */
     Check(nd==27,"Dylan's 27 presets beside Surge ("+nd+")");
     Check(nd>0&&Engine.PlugPreset(0,Path.Combine(dy,"Ocean Floor Pad.fxp"))==0&&Engine.PlugPatch(0)=="Ocean Floor Pad","one of Dylan's presets on the Drone: "+Engine.PlugPatch(0));}
    {for(int t=0;t<4;t++)Check(Engine.pc_plug_trim(t)>-998,"track "+t+"'s patch level measured ("+Engine.pc_plug_trim(t)+")");   /* (22 November 2026: the patches' levels evened) */
     double tr=Engine.pc_plug_trim(0);Check(Engine.pc_plug_level_on()==1,"levels evened by default");
     Engine.pc_plug_level_on_set(0);var lvd=new byte[Engine.pc_save_size()];Check(Engine.pc_save(lvd,lvd.Length)==lvd.Length&&lvd[4]==14,"save with the levels switched off");
     Engine.pc_plug_level_on_set(1);Check(Engine.pc_load(lvd,lvd.Length)==0&&Engine.pc_plug_level_on()==0&&Math.Abs(Engine.pc_plug_trim(0)-tr)<0.05,"the levels' switch and the Drone's trim kept ("+Engine.pc_plug_trim(0)+", was "+tr+")");
     Check(Engine.pc_plug_octave_get(3)==1&&Engine.pc_plug_octave_get(0)==0&&Engine.pc_plug_octave_get(2)==0,"Sequence 2 an octave up, the others as written ("+Engine.pc_plug_octave_get(3)+")");   /* (25 November 2026: each track's octave) */
     Engine.pc_plug_octave_set(3,-1);var ocd=new byte[Engine.pc_save_size()];Check(Engine.pc_save(ocd,ocd.Length)==ocd.Length&&ocd[4]==14,"save with Sequence 2 at -1");
     Engine.pc_plug_octave_set(3,2);Check(Engine.pc_load(ocd,ocd.Length)==0&&Engine.pc_plug_octave_get(3)==-1&&Engine.pc_plug_trim(3)>-998,"Sequence 2's octave kept ("+Engine.pc_plug_octave_get(3)+")");Engine.pc_plug_octave_set(3,1);
     Engine.pc_plug_level_on_set(1);Engine.SurgeStart(sp);}
    Engine.pc_play(1);Engine.pc_note(57,1);float on=Render(44100*2);Engine.pc_note(57,0);Engine.pc_play(0);Render(44100);Check(on>.001f,"Surge plays on the Lead ("+on+")");
    string ud=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"Surge","SurgeXTUserData","SurgeXTUserDefaults.xml");
    Check(File.Exists(ud)&&File.ReadAllText(ud).Contains("NightClaw.surge-skin")&&Directory.Exists(Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"Surge","SurgeXTData","skins","NightClaw.surge-skin")),"NightClaw's skin is Surge's default");
    // step 3: Surge XT Effects as the shared space (its four buses, each control read back as Surge writes it), heard
    {string fx=Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"Surge","Surge XT Effects.vst3");
     Check(Directory.Exists(fx),"Surge XT Effects ships beside Surge");
     if(Directory.Exists(fx)){Check(Engine.SpaceStart(fx)==0&&Engine.pc_space_surge()!=0,"the space is Surge XT Effects: "+Engine.SpaceError());
      Check(Engine.SpaceText(0,1).EndsWith("s")&&Engine.SpaceText(1,2).EndsWith("s")&&Engine.SpaceText(2,0)=="Granularizer"&&Engine.SpaceText(3,4)=="6 stages","the buses are Delay, Reverb 2, Nimbus and Phaser ("+Engine.SpaceText(0,1)+", "+Engine.SpaceText(1,2)+", "+Engine.SpaceText(2,0)+", "+Engine.SpaceText(3,4)+")");
      for(int p=0;p<Engine.pc_param_count();p++)if(Engine.ParamName(p)=="Reverb")Engine.pc_set(p,70);Engine.pc_play(1);Engine.pc_note(57,1);Render(44100*2);double rv=Engine.pc_space_rms(1);Engine.pc_note(57,0);Engine.pc_play(0);Render(44100);
      Check(rv>1e-5,"Surge's reverb heard ("+rv+")");
      Engine.pc_space_stop();Check(Engine.pc_space_surge()==0,"the space back to NightClaw's own");}}
    Engine.pc_surge_stop();for(int t=0;t<4;t++)Engine.pc_plug_clear(t);Engine.pc_init();Render(256);
    log.AppendLine("PASS: Surge XT beside the exe: on every melodic track, a factory patch by its file, it plays, NightClaw's skin its default; Surge XT Effects the space, heard.");}
   else log.AppendLine("No Surge beside the exe: the Surge engine test skipped.");}
  Engine.pc_master(0);int hr=Engine.pc_audio_start(-1);log.AppendLine("WASAPI default output "+hr.ToString("X8"));
  if(hr==0){Engine.pc_play(1);Thread.Sleep(350);Check(Engine.pc_audio_error()==0,"WASAPI streaming");Check(Engine.pc_audio_stop()==0,"WASAPI stop");Engine.pc_play(0);}
  else{Engine.pc_audio_stop();log.AppendLine("No output device available: live audio test skipped.");}
  Check(MidiTests.Run(dir)==0,"MIDI regression checks (see midi-tests.log)");
  log.AppendLine("PASS: native Windows engine, twenty scenes, lookahead, manual notes, ADSR, save/load/corruption, audio lifecycle.");
  File.WriteAllText(Path.Combine(dir,"self-test.log"),log.ToString());return 0;
 }catch(Exception e){log.AppendLine("FAIL "+e);File.WriteAllText(Path.Combine(dir,"self-test.log"),log.ToString());return 1;}}
}
