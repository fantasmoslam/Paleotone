// SPDX-License-Identifier: GPL-3.0-only
using System;using System.Collections.Generic;using System.Drawing;using System.IO;using System.Windows.Forms;
// Surge XT as NightClaw PC's engine (20 November 2026). Surge ships in NightClaw's folder (Surge\Surge XT.vst3, with its
// SurgeXTData and SurgeXTUserData folders beside it: Surge's portable layout) and starts with the app: a copy on each
// melodic track (the Drone, Sequence, Lead and Sequence 2), each the last sound on its track's list and the one it plays.
// On the Instrument page a melodic track's row chooses its Surge patch (a category, then a patch: Surge's factory and
// third-party patches and the user's own) and opens that copy's editor in its own window. Each scene keeps its own
// patches, and the project keeps them all.
partial class NightClaw {
 ComboBox surgeCat,surgePatch;Button surgeOpen;Label instrumentHint;string lastPatchSeen="";
 static string SurgeDir{get{return Path.Combine(AppDomain.CurrentDomain.BaseDirectory,"Surge");}}
 static string SurgePlugin{get{return Path.Combine(SurgeDir,"Surge XT.vst3");}}
 // (no Surge beside the app: the melodic tracks play NightClaw's own voices, and the Instrument page says so)
 bool SurgeOn{get{return Engine.pc_surge_engine()!=0;}}
 bool SurgeTrack{get{return SurgeOn&&selected>=0&&selected<4;}}
 static string SurgeEffects{get{return Path.Combine(SurgeDir,"Surge XT Effects.vst3");}}
 // (with it, Surge XT Effects as the shared space, once: the echo, reverb, Cloud and the Drone's phaser; none beside the
 // app, NightClaw's own space plays)
 void StartSurge(){if(!Directory.Exists(SurgePlugin))return;Cursor=Cursors.WaitCursor;try{Engine.SurgeStart(SurgePlugin);if(Engine.pc_space_surge()==0&&Directory.Exists(SurgeEffects))Engine.SpaceStart(SurgeEffects);Engine.KitsStart(SurgePlugin,KitsDir);}finally{Cursor=Cursors.Default;}}
 // ---- the Skins' kits (step 4, 21 November 2026; desktop/pc_kits.c): Surge\NightClaw Kits, a folder a kit (four Surge
 // patches, Low, Mid, High and Accent, and kit.txt). On the Instrument page the Skin drums' row chooses the scene's kit
 // beside its beat ("Taiko (recordings)", the hardware's own, the first), and opens any of its four drums in Surge's
 // window. A kit suggests a beat and sets it when chosen; the beat can be changed after.
 static string KitsDir{get{return Path.Combine(SurgeDir,"NightClaw Kits");}}
 const string KitTaiko="Taiko (recordings)";
 ComboBox kitCombo;Button kitOpen;ContextMenuStrip kitMenu;readonly Form[] kitEditors=new Form[4];
 static readonly string[] KitDrumName={"Low","Mid","High","Accent"};
 static readonly string[] KitDrumHit={"the heavy hits","the light hits","the high hits","the bends"};
 bool KitRow{get{return selected==5&&Engine.pc_kit_count()>0;}}
 void BuildKitRow(){
  kitCombo=Combo();kitCombo.AccessibleName="Skin drums kit";kitCombo.MaxDropDownItems=24;voiceRow.Controls.Add(kitCombo,7,0);
  kitOpen=Btn("Drums");kitOpen.Dock=DockStyle.Fill;voiceRow.Controls.Add(kitOpen,8,0);kitMenu=new ContextMenuStrip();
  kitCombo.SelectedIndexChanged+=(o,e)=>{if(refreshing||kitCombo.SelectedIndex<0)return;int k=kitCombo.SelectedIndex-1;
   if(k>=Engine.pc_kit_count()){RefreshKitRow();return;}
   CloseKitEditors();Cursor=Cursors.WaitCursor;int r;try{r=Engine.pc_kit_choose(k);}finally{Cursor=Cursors.Default;}
   if(r!=0)MessageBox.Show(this,Engine.KitError()+". The taiko recordings play.","Skin drums kit");
   Changed();RefreshEditor();};   /* (its beat, and the Tone and Decay as the kit reads them) */
  kitOpen.Click+=(o,e)=>{kitMenu.Items.Clear();for(int d=0;d<4;d++){int dr=d;string nm=Engine.KitDrum(d);var it=new ToolStripMenuItem(KitDrumName[d]+" — "+(nm==""?"?":nm)+" ("+KitDrumHit[d]+")");it.Click+=(a,b)=>OpenKitEditor(dr);kitMenu.Items.Add(it);}kitMenu.Show(kitOpen,new Point(0,kitOpen.Height));};
  Tip(kitCombo,"The Skin drums' kit in this scene. Taiko (recordings) is the hardware's own; the others are Surge kits, four Surge drums each, from Surge\\NightClaw Kits. Choosing a kit sets the beat it suggests; change the beat after if you like. Each scene keeps its kit, and the project keeps them all.");
  Tip(kitOpen,"Open one of the kit's four drums in Surge's own window: Low plays the heavy hits, Mid the light hits, High the high hits, Accent the bends. What you set there is kept with the scene and the project. The Skins' Tone and Decay rest while a drum's window is open.");
 }
 void RefreshKitRow(){if(!KitRow)return;bool was=refreshing;refreshing=true;int cur=Engine.pc_kit_current();
  kitCombo.BeginUpdate();kitCombo.Items.Clear();kitCombo.Items.Add(KitTaiko);for(int k=0;k<Engine.pc_kit_count();k++)kitCombo.Items.Add(Engine.KitName(k));
  if(cur==-2){kitCombo.Items.Add(Engine.KitScene()+" (not on this PC)");kitCombo.SelectedIndex=kitCombo.Items.Count-1;}else kitCombo.SelectedIndex=cur+1;
  kitCombo.EndUpdate();kitOpen.Enabled=Engine.pc_kit_playing()!=0;refreshing=was;}
 void OpenKitEditor(int d){
  if(kitEditors[d]!=null){kitEditors[d].Activate();return;}
  if(Engine.pc_kit_playing()==0)return;
  var f=new Form{Text="Skin drums — "+Engine.KitScene()+" — "+KitDrumName[d],FormBorderStyle=FormBorderStyle.FixedSingle,MaximizeBox=false,MinimizeBox=true,ShowInTaskbar=true,StartPosition=FormStartPosition.CenterParent,BackColor=Dark,ClientSize=new Size(800,500),KeyPreview=false};
  kitEditors[d]=f;
  f.Shown+=(o,e)=>{int w,h;if(Engine.pc_kit_editor_open(d,f.Handle,out w,out h)!=0){MessageBox.Show(this,"Surge would not open this drum's window.","Skin drums");f.Close();return;}if(w>0&&h>0)f.ClientSize=new Size(w,h);Changed();};
  f.FormClosing+=(o,e)=>{Engine.pc_kit_editor_close(d);};
  f.FormClosed+=(o,e)=>{kitEditors[d]=null;Engine.pc_kit_pull(d);};   // (its controls as set there: the Tone and Decay around them)
  f.Show(this);}
 void CloseKitEditors(){for(int d=0;d<4;d++){var f=kitEditors[d];if(f!=null){f.Close();kitEditors[d]=null;}}}
 // (a drum's window whose kit went from under it, by a scene, a project or Reset scene: closed)
 void FollowKitEditors(){for(int d=0;d<4;d++)if(kitEditors[d]!=null&&kitEditors[d].Visible&&Engine.pc_kit_editor_is_open(d)==0){var f=kitEditors[d];kitEditors[d]=null;f.Close();}}
 // ---- the patch library: Surge's own folders, as its patch browser shows them
 sealed class SurgePatchFile{public string Name,Category,Author,File;public string Shown{get{return Author==null?Name:Name+" ("+Author+")";}}}
 static List<SurgePatchFile> surgeLib;static List<string> surgeCats;
 static void ScanSurge(){if(surgeLib!=null)return;surgeLib=new List<SurgePatchFile>();surgeCats=new List<string>();
  string data=Path.Combine(SurgeDir,"SurgeXTData"),user=Path.Combine(SurgeDir,"SurgeXTUserData","Patches");
  Action<string,string,string> cat=(dir,name,author)=>{try{foreach(var f in Directory.GetFiles(dir,"*.fxp",SearchOption.AllDirectories))surgeLib.Add(new SurgePatchFile{Name=Path.GetFileNameWithoutExtension(f),Category=name,Author=author,File=f});}catch(Exception){}};
  try{foreach(var d in Directory.GetDirectories(Path.Combine(data,"patches_factory")))cat(d,Path.GetFileName(d),null);}catch(Exception){}
  try{foreach(var a in Directory.GetDirectories(Path.Combine(data,"patches_3rdparty")))foreach(var d in Directory.GetDirectories(a))cat(d,Path.GetFileName(d),Path.GetFileName(a));}catch(Exception){}
  if(Directory.Exists(user))cat(user,"User",null);
  surgeLib.Sort((x,y)=>{int c=string.Compare(x.Category,y.Category,StringComparison.OrdinalIgnoreCase);if(c!=0)return c;c=(x.Author==null?0:1)-(y.Author==null?0:1);return c!=0?c:string.Compare(x.Shown,y.Shown,StringComparison.OrdinalIgnoreCase);});
  foreach(var p in surgeLib)if(!surgeCats.Contains(p.Category))surgeCats.Add(p.Category);
  if(surgeCats.Remove("User"))surgeCats.Add("User");}   // (the user's own last)
 // each track's first category, before a patch of its own is found in the library
 static readonly string[] SurgeStartCat={"Pads","Sequences","Leads","Basses"};
 readonly string[] surgeCatOf=new string[4];
 // ---- the Instrument row: the voice row's last three cells, shown for a melodic track while Surge plays
 void BuildSurgeRow(){
  surgeCat=Combo();surgeCat.AccessibleName="Surge patch category";surgeCat.MaxDropDownItems=24;voiceRow.Controls.Add(surgeCat,4,0);
  surgePatch=Combo();surgePatch.AccessibleName="Surge patch";surgePatch.MaxDropDownItems=24;voiceRow.Controls.Add(surgePatch,5,0);
  surgeOpen=Btn("Editor");surgeOpen.Dock=DockStyle.Fill;voiceRow.Controls.Add(surgeOpen,6,0);
  surgeCat.SelectedIndexChanged+=(o,e)=>{if(refreshing||surgeCat.SelectedIndex<0)return;surgeCatOf[selected]=(string)surgeCat.SelectedItem;FillSurgePatches(null);};
  surgePatch.SelectedIndexChanged+=(o,e)=>{if(refreshing)return;var p=surgePatch.SelectedItem as SurgeItem;if(p==null||p.File==null)return;int s=selected;
   if(Engine.PlugPreset(s,p.File.File)!=0){MessageBox.Show(this,p.File.Shown+" would not load into "+tracks[s]+"'s Surge.","Surge patch");RefreshEditor();return;}
   lastPatchSeen=Engine.PlugPatch(s);Changed();RefreshKnobs();};   /* (the knobs: the patch's own controls) */
  surgeOpen.Click+=(o,e)=>OpenPlugEditor(selected);
  Tip(surgeCat,"Surge's patch categories: its factory patches, the third-party sets that come with it, and your own (User). Choose one, then a patch.");
  Tip(surgePatch,"This track's Surge patch in this scene. Choosing one loads it now; each scene keeps its own, and the project keeps them all.");
  Tip(surgeOpen,"Open this track's Surge in its own window: its patch browser, oscillators, filters, envelopes and effects. What you set there is kept with the scene.");
 }
 sealed class SurgeItem{public SurgePatchFile File;public string Text;public override string ToString(){return Text;}}
 void FillSurgePatches(string now){bool was=refreshing;refreshing=true;surgePatch.BeginUpdate();surgePatch.Items.Clear();string cat=(string)surgeCat.SelectedItem;SurgeItem pick=null;
  if(now!=null&&now!=""){var hit=surgeLib.Find(p=>p.Category==cat&&p.Name==now);if(hit==null)surgePatch.Items.Add(pick=new SurgeItem{Text=now+" (now)"});}
  foreach(var p in surgeLib)if(p.Category==cat){var it=new SurgeItem{File=p,Text=p.Shown};surgePatch.Items.Add(it);if(pick==null&&now!=null&&p.Name==now)pick=it;}
  surgePatch.EndUpdate();surgePatch.SelectedItem=pick;refreshing=was;}
 void RefreshSurgeRow(){if(!SurgeTrack)return;ScanSurge();bool was=refreshing;refreshing=true;
  string now=Engine.PlugPatch(selected);lastPatchSeen=now;
  var found=surgeLib.Find(p=>p.Name==now&&(surgeCatOf[selected]==null||p.Category==surgeCatOf[selected]))??surgeLib.Find(p=>p.Name==now);
  if(found!=null)surgeCatOf[selected]=found.Category;
  string cat=surgeCatOf[selected]??SurgeStartCat[selected];if(!surgeCats.Contains(cat)&&surgeCats.Count>0)cat=surgeCats[0];
  surgeCat.BeginUpdate();surgeCat.Items.Clear();foreach(var c in surgeCats)surgeCat.Items.Add(c);surgeCat.EndUpdate();surgeCat.SelectedItem=cat;
  FillSurgePatches(now);surgeOpen.Enabled=Engine.pc_plug_status(selected)==1;refreshing=was;}
 // (Surge's own window: what is set there, and a patch chosen in its browser, moves NightClaw's knobs and the row, read
 // about three times a second while that window is open)
 void FollowSurgePatch(){FollowKitEditors();bool moved=false;for(int s=0;s<4;s++)if(plugEditors[s]!=null&&Engine.pc_plug_pull(s)!=0)moved=true;
  if(moved){Changed();RefreshKnobs();return;}
  if(!SurgeTrack||plugEditors[selected]==null)return;string now=Engine.PlugPatch(selected);if(now!=lastPatchSeen){RefreshSurgeRow();Changed();}}
 // every knob on screen as the engine has it now (a Surge track's: its Surge's controls)
 void RefreshKnobs(){RefreshAll();if(tabs.SelectedTab==plugTab)RefreshPlugins();}   // (RefreshAll: the Instrument page too)
 // the voice row's cells: the label, the track's own voices, the Creature cast (two), Surge's category, patch and window
 void LayoutVoiceRow(){bool calls=selected==6,surge=SurgeTrack,kits=KitRow;
  var w=new[]{surge?new ColumnStyle(SizeType.Absolute,0):new ColumnStyle(SizeType.Percent,calls?34:kits?40:100),
   calls?new ColumnStyle(SizeType.Percent,33):new ColumnStyle(SizeType.Absolute,0),calls?new ColumnStyle(SizeType.Percent,33):new ColumnStyle(SizeType.Absolute,0),
   surge?new ColumnStyle(SizeType.Percent,44):new ColumnStyle(SizeType.Absolute,0),surge?new ColumnStyle(SizeType.Percent,56):new ColumnStyle(SizeType.Absolute,0),surge?new ColumnStyle(SizeType.Absolute,104):new ColumnStyle(SizeType.Absolute,0),
   kits?new ColumnStyle(SizeType.Percent,60):new ColumnStyle(SizeType.Absolute,0),kits?new ColumnStyle(SizeType.Absolute,104):new ColumnStyle(SizeType.Absolute,0)};
  voiceRow.SuspendLayout();   /* (one layout, and only the columns that change: each change redrew the row) */
  SetColumn(0,new ColumnStyle(SizeType.Absolute,surge?96:140));   /* (room for a category's whole name at the smallest window) */
  for(int i=0;i<8;i++)SetColumn(1+i,w[i]);
  voice.Visible=!surge;for(int s=0;s<2;s++)castCombos[s].Visible=calls;surgeCat.Visible=surgePatch.Visible=surgeOpen.Visible=surge;kitCombo.Visible=kitOpen.Visible=kits;
  if(surge)voiceLabel.Text="Patch";else if(kits)voiceLabel.Text="Beat · kit";   /* (one line in the label cell) */
  instrumentHint.Text=!SurgeOn&&selected<4?"Surge XT is not in NightClaw's folder: these are NightClaw's own voices.":"Hover to learn. Arrow keys make small changes.";
  voiceRow.ResumeLayout(true);
  if(surge)RefreshSurgeRow();if(kits)RefreshKitRow();}
 void SetColumn(int i,ColumnStyle c){var o=voiceRow.ColumnStyles[i];if(o.SizeType!=c.SizeType||o.Width!=c.Width)voiceRow.ColumnStyles[i]=c;}
}
