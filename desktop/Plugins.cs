// SPDX-License-Identifier: GPL-3.0-only
using System;using System.Collections.Generic;using System.Drawing;using System.IO;using System.Windows.Forms;
// The PLUGINS page (20 November 2026): the Lead's four plugin slots, each a VST3 instrument (Surge XT, RipplerX, any
// other) played as one of the Lead's sounds ("Plugin 1" .. "Plugin 4" at the end of its Instrument list, or the slot's
// label). For each: the plugin (the ones installed in Windows' VST3 folders, or any .vst3 file), its own editor (where
// its patch is chosen and shaped), a label for the Lead's list, its Gain against the other sounds and its bend range
// (as set in the plugin, so the Lead's pitch bend and vibrato reach it in tune). Everything is kept with the project.
partial class NightClaw {
 TabPage plugTab;readonly ComboBox[] plugPick=new ComboBox[4];readonly Button[] plugEdit=new Button[4],plugUse=new Button[4];
 readonly TextBox[] plugLabel=new TextBox[4];readonly Fader[] plugGain=new Fader[4];readonly Label[] plugGainText=new Label[4],plugStatus=new Label[4];
 readonly NumericUpDown[] plugBend=new NumericUpDown[4];readonly Form[] plugEditors=new Form[4];
 readonly List<string> plugFound=new List<string>();
 static Engine.PlugResize plugResize;   // (kept: the engine holds it)
 const string PlugNone="(empty)",PlugBrowse="Browse for a .vst3…";
 void BuildPlugins(){
  plugTab=new TabPage("PLUGINS"){BackColor=Dark};tabs.TabPages.Add(plugTab);
  var root=Card(1);root.RowCount=6;root.RowStyles.Add(new RowStyle(SizeType.Absolute,60));for(int i=0;i<4;i++)root.RowStyles.Add(new RowStyle(SizeType.Percent,25));root.RowStyles.Add(new RowStyle(SizeType.Absolute,30));plugTab.Controls.Add(root);
  AddHeading(root,0,"PLUGINS","VST3 instruments as the Lead's sounds: choose a plugin, open its editor to pick a patch, then Play it on the Lead.");
  ScanPlugins();
  for(int s=0;s<4;s++){int slot=s;
   var row=Table(9);row.Padding=new Padding(0,4,0,4);row.RowCount=2;row.RowStyles.Add(new RowStyle(SizeType.Absolute,40));row.RowStyles.Add(new RowStyle(SizeType.Percent,100));
   foreach(int w in new[]{86,0,96,118,120,58,150,52,70})row.ColumnStyles.Add(w==0?new ColumnStyle(SizeType.Percent,100):new ColumnStyle(SizeType.Absolute,w));
   row.Controls.Add(TextLabel("Plugin "+(s+1),12,Bone),0,0);
   var pick=Combo();pick.AccessibleName="Plugin "+(s+1)+": plugin";plugPick[s]=pick;row.Controls.Add(pick,1,0);
   pick.SelectedIndexChanged+=(o,e)=>{if(!refreshing)PickPlugin(slot);};Tip(pick,"The VST3 instrument in this slot: one installed in Windows' VST3 folder, or Browse for any .vst3. Changing it starts the new plugin on its own first sound.");
   var edit=Btn("Editor");edit.Dock=DockStyle.Fill;edit.Click+=(o,e)=>OpenPlugEditor(slot);plugEdit[s]=edit;row.Controls.Add(edit,2,0);Tip(edit,"Open the plugin's own window: choose its patch there (Surge XT's Stratus Clean, LP Bridge and the rest) and shape it. What you set is kept with the project.");
   var use=Btn("Play on Lead");use.Dock=DockStyle.Fill;use.Click+=(o,e)=>{Engine.pc_set(Engine.pc_voice_param(2),Engine.pc_plug_voice(slot));Changed();RefreshEditor();};plugUse[s]=use;row.Controls.Add(use,3,0);Tip(use,"Make this slot the Lead's Instrument now (it is also on the Lead's Instrument list).");
   var lab=new TextBox{MaxLength=9,Dock=DockStyle.Fill,BackColor=PanelColor,ForeColor=Bone,BorderStyle=BorderStyle.FixedSingle,Font=Ui.Font(10),Margin=new Padding(4,8,4,4),AccessibleName="Plugin "+(s+1)+": label"};
   lab.TextChanged+=(o,e)=>{if(refreshing)return;Engine.PlugLabelSet(slot,lab.Text);Changed();RefreshEditor();};plugLabel[s]=lab;row.Controls.Add(lab,4,0);Tip(lab,"Its name on the Lead's Instrument list (9 characters). Empty: the plugin's own name.");
   row.Controls.Add(TextLabel("Gain",10,Ui.Muted),5,0);
   var gain=new Fader{Minimum=-24,Maximum=12,Value=0,Dock=DockStyle.Fill,Margin=new Padding(4,6,4,6),AccessibleName="Plugin "+(s+1)+": gain",Accent=Bone};var gt=TextLabel("0 dB",10,Ui.Muted);
   gain.ValueChanged+=(o,e)=>{gt.Text=(gain.Value>0?"+":"")+gain.Value+" dB";if(!refreshing){Engine.pc_plug_gain_set(slot,gain.Value);Changed();}};plugGain[s]=gain;plugGainText[s]=gt;row.Controls.Add(gain,6,0);row.Controls.Add(gt,7,0);
   Tip(gain,"Its level against the Lead's other sounds, -24 to +12 dB: patches differ, so level each one here. The Lead's own Level still sets the part.");
   var bend=new NumericUpDown{Minimum=1,Maximum=48,Value=2,Dock=DockStyle.Fill,BackColor=PanelColor,ForeColor=Bone,Font=Ui.Font(10),Margin=new Padding(4,8,4,4),AccessibleName="Plugin "+(s+1)+": bend range"};
   bend.ValueChanged+=(o,e)=>{if(!refreshing){Engine.pc_plug_bend_set(slot,(int)bend.Value);Changed();}};plugBend[s]=bend;row.Controls.Add(bend,8,0);
   Tip(bend,"The plugin's own pitch-bend range in semitones, as its patch sets it (Surge XT: the patch's Bend Up and Down, often 2). Set it the same here and the Lead's bend and vibrato reach it in tune.");
   var st=TextLabel("",9,Ui.Muted);plugStatus[s]=st;row.Controls.Add(st,1,1);row.SetColumnSpan(st,8);
   root.Controls.Add(row,0,1+s);}
  var foot=TextLabel("Around the plugin's own sound, the Lead's Level, Tone, envelope (a stage set here shapes its volume), reverb, echo, pitch bend, Vibrato and the mod wheel (CC 1) reach it; its glide is the plugin's own.",9,Ui.Muted);root.Controls.Add(foot,0,5);
  plugResize=(parent,w,h)=>{try{var f=Control.FromHandle(parent) as Form;if(f!=null)f.ClientSize=new Size(w,h);}catch(Exception){}};
  Engine.pc_plug_editor_resized(plugResize);
  tabs.SelectedIndexChanged+=(o,e)=>{if(tabs.SelectedTab==plugTab)RefreshPlugins();};
 }
 // The installed plugins: Windows' VST3 folders (Common Files\VST3, the user's own), their .vst3 bundles and files,
 // one folder deep (vendors keep them in their own folder)
 void ScanPlugins(){plugFound.Clear();
  var roots=new List<string>{Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.CommonProgramFiles),"VST3"),Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"Programs","Common","VST3")};
  foreach(var r in roots){try{if(!Directory.Exists(r))continue;foreach(var e in Directory.GetFileSystemEntries(r)){AddFound(e);if(Directory.Exists(e)&&!e.EndsWith(".vst3",StringComparison.OrdinalIgnoreCase))foreach(var e2 in Directory.GetFileSystemEntries(e))AddFound(e2);}}catch(Exception){}}
  plugFound.Sort((a,b)=>string.Compare(Path.GetFileName(a),Path.GetFileName(b),StringComparison.OrdinalIgnoreCase));
 }
 void AddFound(string p){if(p.EndsWith(".vst3",StringComparison.OrdinalIgnoreCase)&&!plugFound.Contains(p))plugFound.Add(p);}
 static string PlugTitle(string p){return Path.GetFileNameWithoutExtension(p.TrimEnd('\\','/'));}
 void PickPlugin(int s){var pick=plugPick[s];string chosen=(string)pick.SelectedItem;string path;
  if(chosen==PlugNone)path="";
  else if(chosen==PlugBrowse){using(var d=new OpenFileDialog{Filter="VST3 plugin|*.vst3",Title="Plugin "+(s+1)+": a VST3 instrument"}){if(d.ShowDialog(this)!=DialogResult.OK){RefreshPlugins();return;}path=d.FileName;var dir=Path.GetDirectoryName(path);  // (a bundle's module: the bundle itself)
    for(var up=dir;up!=null;up=Path.GetDirectoryName(up))if(up.EndsWith(".vst3",StringComparison.OrdinalIgnoreCase)){path=up;break;}}}
  else{path=plugFound.Find(p=>PlugTitle(p)==chosen)??Engine.PlugPath(s);}
  if(path==Engine.PlugPath(s)&&Engine.pc_plug_status(s)==1){RefreshPlugins();return;}
  ClosePlugEditor(s);Cursor=Cursors.WaitCursor;
  try{if(path=="")Engine.pc_plug_clear(s);else if(Engine.PlugLoad(s,path)!=0)MessageBox.Show(this,PlugTitle(path)+": "+Engine.PlugError(s),"Plugin "+(s+1)+" could not load");}
  finally{Cursor=Cursors.Default;}
  Changed();RefreshPlugins();RefreshEditor();}
 void OpenPlugEditor(int s){
  if(plugEditors[s]!=null){plugEditors[s].Activate();return;}
  if(Engine.pc_plug_status(s)!=1)return;
  var f=new Form{Text="Plugin "+(s+1)+" — "+Engine.PlugName(s),FormBorderStyle=FormBorderStyle.FixedSingle,MaximizeBox=false,MinimizeBox=true,ShowInTaskbar=true,StartPosition=FormStartPosition.CenterParent,BackColor=Dark,ClientSize=new Size(800,500),KeyPreview=false};
  plugEditors[s]=f;
  f.Shown+=(o,e)=>{int w,h;if(Engine.pc_plug_editor_open(s,f.Handle,out w,out h)!=0){MessageBox.Show(this,Engine.PlugName(s)+" has no editor NightClaw can show.","Plugin "+(s+1));f.Close();return;}if(w>0&&h>0)f.ClientSize=new Size(w,h);Changed();};   // (its patch may change: the project too)
  f.FormClosing+=(o,e)=>{Engine.pc_plug_editor_close(s);};
  f.FormClosed+=(o,e)=>{plugEditors[s]=null;};
  f.Show(this);}
 void ClosePlugEditor(int s){var f=plugEditors[s];if(f!=null){f.Close();plugEditors[s]=null;}}
 void ClosePlugEditors(){for(int s=0;s<4;s++)ClosePlugEditor(s);}
 void RefreshPlugins(){if(plugTab==null)return;bool was=refreshing;refreshing=true;
  for(int s=0;s<4;s++){
   int status=Engine.pc_plug_status(s);string path=Engine.PlugPath(s);var pick=plugPick[s];
   pick.Items.Clear();pick.Items.Add(PlugNone);foreach(var p in plugFound)pick.Items.Add(PlugTitle(p));
   if(path!=""&&!plugFound.Contains(path))pick.Items.Add(PlugTitle(path));
   pick.Items.Add(PlugBrowse);pick.SelectedItem=path==""?PlugNone:PlugTitle(path);
   plugEdit[s].Enabled=status==1;plugUse[s].Enabled=status!=0;
   if(plugLabel[s].Text!=Engine.PlugLabel(s))plugLabel[s].Text=Engine.PlugLabel(s);
   plugGain[s].Value=Engine.pc_plug_gain_get(s);plugGainText[s].Text=(plugGain[s].Value>0?"+":"")+plugGain[s].Value+" dB";
   plugBend[s].Value=Math.Max(1,Math.Min(48,Engine.pc_plug_bend_get(s)));
   bool lead=Engine.pc_get(Engine.pc_voice_param(2))==Engine.pc_plug_voice(s);
   plugStatus[s].ForeColor=status==2?Red:Ui.Muted;
   plugStatus[s].Text=status==0?"Empty: choose a plugin.":status==2?"Not loaded: "+Engine.PlugError(s)+" ("+path+"). Its saved sound is kept; install it, or choose it again.":
    Engine.PlugName(s)+(Engine.PlugVendor(s)!=""?" by "+Engine.PlugVendor(s):"")+" · on the Lead's list as "+Engine.PlugShown(s)+(lead?" · playing on the Lead now":"")+(Engine.pc_plug_has_bend(s)==0?" · it takes no pitch bend":"");
   if(status!=1&&plugEditors[s]!=null)ClosePlugEditor(s);}
  refreshing=was;}
}
