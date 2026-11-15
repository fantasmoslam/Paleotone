// SPDX-License-Identifier: GPL-3.0-only
using System;using System.Collections.Generic;using System.Drawing;using System.IO;using System.Windows.Forms;
partial class NightClaw {
 MidiInput midiInput;MidiRouter midiRouter;readonly MidiBindings midiBindings=new MidiBindings();readonly MidiLearnDetector midiLearnDetector=new MidiLearnDetector();
 ComboBox midiDevice,midiChannel,midiTarget;CheckBox midiBackground,midiPads,midiVelocity;ComboBox midiBendRange;Label midiStatus,midiLearnStatus;
 DataGridView midiGrid;Button midiConnect,midiLearn;Timer midiTimer;bool midiOwnsLead,midiAppActive,midiTopology;
 string midiSignature="";int midiLearnTarget=-1,midiTicks;string midiLast="No MIDI messages received.";
 readonly float[] midiFlush=new float[2];
 readonly int[] midiValues=new int[MidiBindings.TargetCount];
 static readonly string[] MidiTargets={"Macro - Filter","Macro - Dub","Macro - Energy","Macro - Space","Level - Drone","Level - Sequence","Level - Lead","Level - Sequence 2","Level - Atmosphere","Level - Skin drums","Level - Creature calls","Master level","Conductor - Focus","Conductor - Closing space","Conductor - Development","Tempo","Action - Play / stop","Action - Silence","Action - Next scene","Action - Previous scene","Action - Conductor on / off",
  "Drone - Tone","Drone - Movement","Drone - Reverb","Sequence - Tone","Sequence - Movement","Sequence - Reverb","Lead - Tone","Lead - Movement","Lead - Reverb",
  "Sequence 2 - Tone","Sequence 2 - Movement","Sequence 2 - Reverb","Atmosphere - Tone","Atmosphere - Movement","Atmosphere - Reverb",
  "Skin drums - Tone","Skin drums - Ghosts","Skin drums - Reverb","Creature calls - Tone","Creature calls - Auto chance","Creature calls - Reverb",
  "Recorded level - Drone","Recorded level - Sequence","Recorded level - Lead","Recorded level - Sequence 2"};
 sealed class MidiGrid : DataGridView {public MidiGrid(){DoubleBuffered=true;}}
 void BuildMidi(){
  var tab=new TabPage("MIDI"){BackColor=Dark};tabs.TabPages.Add(tab);var root=Table(1);tab.Controls.Add(root);
  root.RowStyles.Add(new RowStyle(SizeType.Absolute,38));root.RowStyles.Add(new RowStyle(SizeType.Absolute,55));root.RowStyles.Add(new RowStyle(SizeType.Absolute,104));root.RowStyles.Add(new RowStyle(SizeType.Absolute,55));root.RowStyles.Add(new RowStyle(SizeType.Absolute,36));root.RowStyles.Add(new RowStyle(SizeType.Percent,100));root.RowStyles.Add(new RowStyle(SizeType.Absolute,56));
  root.Controls.Add(TextLabel("MIDI keyboard and controller",20,Yellow),0,0);
  var devices=new FlowLayoutPanel{Dock=DockStyle.Fill};root.Controls.Add(devices,0,1);
  midiDevice=Combo();midiDevice.Dock=DockStyle.None;midiDevice.Width=470;devices.Controls.Add(midiDevice);
  midiConnect=Btn("Connect");midiConnect.Click+=(s,e)=>{if(midiInput.Connected)DisconnectMidi("MIDI disconnected.");else ConnectMidi();};devices.Controls.Add(midiConnect);
  var refresh=Btn("Refresh inputs");refresh.Click+=(s,e)=>{DisconnectMidi("Input list refreshed. Choose a controller and connect.");ReloadMidiDevices();};devices.Controls.Add(refresh);
  var release=Btn("Release keyboard");release.Click+=(s,e)=>{ResetMidiNotes();midiStatus.Text="Keyboard notes released.";};devices.Controls.Add(release);
  var options=new FlowLayoutPanel{Dock=DockStyle.Fill};root.Controls.Add(options,0,2);
  options.Controls.Add(new Label{Text="Lead channel",ForeColor=Bone,AutoSize=true,Margin=new Padding(5,10,5,0)});
  midiChannel=Combo();midiChannel.Dock=DockStyle.None;midiChannel.Width=170;midiChannel.Items.Add("All channels");for(int i=1;i<=16;i++)midiChannel.Items.Add("Channel "+i);midiChannel.SelectedIndex=0;options.Controls.Add(midiChannel);
  midiBackground=new CheckBox{Text="Play MIDI in the background",ForeColor=Bone,Width=280,Height=38};options.Controls.Add(midiBackground);
  midiPads=new CheckBox{Text="Creature pads: channel 10, notes 48-55",ForeColor=Bone,Width=380,Height=38};options.Controls.Add(midiPads);
  midiVelocity=new CheckBox{Text="Velocity shapes Lead level",ForeColor=Bone,Width=300,Height=38,Checked=true};options.Controls.Add(midiVelocity);
  options.Controls.Add(new Label{Text="Pitch bend",ForeColor=Bone,AutoSize=true,Margin=new Padding(5,10,5,0)});
  midiBendRange=Combo();midiBendRange.Dock=DockStyle.None;midiBendRange.Width=170;midiBendRange.Items.AddRange(new object[]{"Off","2 semitones","5 semitones","7 semitones","12 semitones"});midiBendRange.SelectedIndex=1;options.Controls.Add(midiBendRange);
  var learn=new FlowLayoutPanel{Dock=DockStyle.Fill};root.Controls.Add(learn,0,3);midiTarget=Combo();midiTarget.Dock=DockStyle.None;midiTarget.Width=260;midiTarget.Items.AddRange(MidiTargets);midiTarget.SelectedIndex=0;learn.Controls.Add(midiTarget);
  var arm=Btn("Learn next knob");midiLearn=arm;arm.Click+=(s,e)=>{if(!midiInput.Connected){midiLearnStatus.Text="Connect a MIDI controller first.";return;}if(midiLearnTarget>=0){CancelMidiLearn();midiLearnStatus.Text="MIDI Learn cancelled.";return;}midiLearnTarget=midiTarget.SelectedIndex;midiLearn.Text="Cancel learn";midiLearnStatus.Text=(MidiBindings.IsAction(midiLearnTarget)?"Press the pad, key or button for "+MidiTargets[midiLearnTarget]+".":"Turn the knob for "+MidiTargets[midiLearnTarget]+" through part of its range.")+" Pedal and panic controls are reserved.";};learn.Controls.Add(arm);
  var clear=Btn("Unassign");clear.Click+=(s,e)=>{CancelMidiLearn();midiBindings.Remove(midiTarget.SelectedIndex);UpdateMidiMap();midiLearnStatus.Text="Assignment removed.";};learn.Controls.Add(clear);
  var save=Btn("Save map");save.Click+=(s,e)=>SaveMidiMap();learn.Controls.Add(save);var load=Btn("Load map");load.Click+=(s,e)=>LoadMidiMap();learn.Controls.Add(load);
  var mpk=Btn("MPK recommended");mpk.Click+=(s,e)=>ApplyMpkMap();learn.Controls.Add(mpk);var mix=Btn("MIDImix recommended");mix.Click+=(s,e)=>ApplyMidimixMap();learn.Controls.Add(mix);
  midiLearnStatus=TextLabel("Select a target, press Learn next knob, then move a controller knob.",12,Purple);root.Controls.Add(midiLearnStatus,0,4);
  midiGrid=new MidiGrid{Dock=DockStyle.Fill,ReadOnly=true,AllowUserToAddRows=false,AllowUserToDeleteRows=false,AllowUserToResizeRows=false,RowHeadersVisible=false,AutoSizeColumnsMode=DataGridViewAutoSizeColumnsMode.Fill,BackgroundColor=PanelColor,BorderStyle=BorderStyle.None,ColumnHeadersHeight=36,ColumnHeadersHeightSizeMode=DataGridViewColumnHeadersHeightSizeMode.DisableResizing,EnableHeadersVisualStyles=false,SelectionMode=DataGridViewSelectionMode.FullRowSelect};
  midiGrid.DefaultCellStyle.BackColor=PanelColor;midiGrid.DefaultCellStyle.ForeColor=Bone;midiGrid.DefaultCellStyle.SelectionBackColor=Color.FromArgb(50,40,65);midiGrid.DefaultCellStyle.SelectionForeColor=Bone;midiGrid.ColumnHeadersDefaultCellStyle.BackColor=Dark;midiGrid.ColumnHeadersDefaultCellStyle.ForeColor=Yellow;midiGrid.RowTemplate.Height=30;
  foreach(string col in new[]{"Target","Channel","CC / note","Last value"})midiGrid.Columns.Add(col,col);midiGrid.Columns[0].FillWeight=220;root.Controls.Add(midiGrid,0,5);
  midiStatus=TextLabel("MIDI disconnected. Keyboard notes play Lead in the selected scale.",12,Bone);root.Controls.Add(midiStatus,0,6);
  midiRouter=new MidiRouter();midiRouter.Note=MidiNote;midiRouter.Control=MidiControl;midiRouter.Creature=n=>{if(StartAudio())Engine.pc_call(n);};midiRouter.Bend=MidiBend;midiRouter.Button=MidiButton;
  midiBendRange.SelectedIndexChanged+=(s,e)=>Engine.pc_bend(0);
  midiInput=new MidiInput(()=>{if(!IsDisposed&&!Disposing&&IsHandleCreated)try{BeginInvoke(new Action(PumpMidi));}catch(InvalidOperationException){}});
  midiChannel.SelectedIndexChanged+=(s,e)=>{ResetMidiNotes();midiRouter.Channel=midiChannel.SelectedIndex-1;CancelMidiLearn();};
  midiPads.CheckedChanged+=(s,e)=>{ResetMidiNotes();midiRouter.CreaturePads=midiPads.Checked;};
  midiBackground.CheckedChanged+=(s,e)=>{if(!midiBackground.Checked&&!midiAppActive)ResetMidiNotes();};
  midiTarget.SelectedIndexChanged+=(s,e)=>{CancelMidiLearn();midiLearnStatus.Text="Select a target, press Learn next knob, then move a controller knob.";};
  Activated+=(s,e)=>midiAppActive=true;
  midiTimer=new Timer{Interval=25};midiTimer.Tick+=(s,e)=>{PumpMidi();if(midiTopology){midiTopology=false;ResetMidiNotes();CheckMidiTopology();}if(++midiTicks%20==0)UpdateMidiValues();if(midiTicks%80==0&&midiInput.Connected)CheckMidiTopology();};midiTimer.Start();
  ReloadMidiDevices();UpdateMidiMap();
 }
 void ReloadMidiDevices(){if(midiInput==null)return;var current=midiDevice.SelectedItem as MidiInput.Port;string selected=current==null?"":current.Key;var ports=MidiInput.Ports();midiSignature=MidiInput.Signature(ports);midiDevice.Items.Clear();foreach(var p in ports)midiDevice.Items.Add(p);if(ports.Count>0){midiDevice.SelectedIndex=0;for(int i=0;i<ports.Count;i++)if(ports[i].Key==selected)midiDevice.SelectedIndex=i;}else midiStatus.Text="No MIDI inputs found. Plug in a controller, then refresh inputs.";}
 void ConnectMidi(){var port=midiDevice.SelectedItem as MidiInput.Port;if(port==null){midiStatus.Text="Choose an available MIDI input.";return;}try{ResetMidiNotes();midiInput.Open(port.Id);midiConnect.Text="Disconnect";midiDevice.Enabled=false;midiStatus.Text="Connected: "+port.Name+". Keyboard plays Lead; use MIDI Learn for knobs.";if(MidiBindings.IsMpk(port.Name)&&midiBindings.Items.Count==0)ApplyMpkMap();else if(MidiBindings.IsMidimix(port.Name)&&midiBindings.Items.Count==0)ApplyMidimixMap();midiNoKeys=MidiBindings.IsMidimix(port.Name);}catch(Exception ex){midiStatus.Text="Could not open MIDI input: "+ex.Message;}}
 void DisconnectMidi(string reason){if(midiInput==null)return;string failure=midiInput.Close();ResetMidiNotes();midiConnect.Text="Connect";midiDevice.Enabled=true;CancelMidiLearn();midiStatus.Text=failure??reason;}
 void CheckMidiTopology(){try{var ports=MidiInput.Ports();if(MidiInput.Signature(ports)!=midiSignature){DisconnectMidi("MIDI inputs changed. Notes released; choose an input and reconnect.");ReloadMidiDevices();}}catch(Exception ex){DisconnectMidi("MIDI device check failed: "+ex.Message);}}
 void PumpMidi(){if(midiInput==null||!midiInput.Connected)return;string error;var packets=midiInput.Drain(out error);if(error!=null){DisconnectMidi(error);return;}if(!midiAppActive&&!midiBackground.Checked){if(packets.Length>0)ResetMidiNotes();return;}foreach(uint raw in packets){midiRouter.Packet(raw);int status=(int)(raw&255),ch=(status&15)+1,a=(int)(raw>>8&127),b=(int)(raw>>16&127);midiLast="Channel "+ch+" / "+((status&240)==176?"CC ":"note ")+a+" / value "+b;}if(packets.Length>=128)Engine.pc_render(midiFlush,1);}
 bool midiNoKeys;   // a MIDImix has no keyboard: its unassigned buttons must not play the Lead
 void MidiNote(int note,bool on){if(on&&midiNoKeys)return;if(on){if(!StartAudio()){ResetMidiNotes();return;}midiOwnsLead=true;Engine.pc_note_velocity(note,midiVelocity.Checked?midiRouter.ActiveVelocity:127);}else{if(midiOwnsLead)Engine.pc_note(note,0);midiOwnsLead=false;}}
 void ResetMidiNotes(){if(midiRouter!=null)midiRouter.Reset();Engine.pc_bend(0);midiOwnsLead=false;if(midiInput!=null)midiInput.Clear();}
 void MidiDeactivate(){midiAppActive=false;if(midiBackground==null||!midiBackground.Checked){ResetMidiNotes();Engine.pc_note(-1,0);}else if(!midiOwnsLead)Engine.pc_note(-1,0);}
 static readonly int[] BendRanges={0,2,5,7,12};
 void MidiBend(int channel,int value){if(!midiAppActive&&!midiBackground.Checked)return;int range=BendRanges[Math.Max(0,midiBendRange.SelectedIndex)];Engine.pc_bend(value*range*100/8192);}
 // A note from a pad or key: learned as an action while an action target is armed, then runs
 // that action; any other note plays Lead as before.
 bool MidiButton(int channel,int note,int velocity){
  if(MidiBindings.IsAction(midiLearnTarget)){FinishLearn(channel,note,1);return true;}
  int target=midiBindings.FindNote(channel,note);if(target<0)return false;RunMidiAction(target);return true;}
 void RunMidiAction(int target){
  if(!midiAppActive&&!midiBackground.Checked)return;
  if(target==16)TogglePlay();
  else if(target==17){ResetMidiNotes();Engine.pc_panic();RefreshTools();UpdateStatus();}
  else if(target==18||target==19){int n=scene.Items.Count;if(n>0)scene.SelectedIndex=((scene.SelectedIndex<0?0:scene.SelectedIndex)+(target==18?1:n-1))%n;}
  else if(target==20)expanded.Checked=!expanded.Checked;
 }
 void FinishLearn(int channel,int number,int kind){int learned=midiLearnTarget;midiBindings.Assign(learned,channel,number,kind);CancelMidiLearn();UpdateMidiMap();ShowMidiRow(learned);
  // Move the target list on to the next unassigned target, so learning control after control doesn't keep overwriting the first one.
  int next=NextMidiTarget(learned);string done=MidiTargets[learned]+" learned channel "+(channel+1)+", "+(kind==1?"note ":"CC ")+number+".";
  if(next>=0){midiTarget.SelectedIndex=next;midiLearnStatus.Text=done+" Next: "+MidiTargets[next]+". Press Learn next knob.";}else midiLearnStatus.Text=done+" Every target is assigned.";}
 void MidiControl(int channel,int cc,int value){
  if(midiLearnDetector.Offer(midiLearnTarget,channel,cc,value))FinishLearn(channel,cc,0);
  int target=midiBindings.Find(channel,cc);if(target<0)return;
  if(MidiBindings.IsAction(target)){bool press=value>=64&&midiValues[target]<64;midiValues[target]=value;if(press)RunMidiAction(target);return;}
  if(target>=MidiBindings.FirstRecordedLevel){int tr=target-MidiBindings.FirstRecordedLevel,v=(value*100+63)/127;midiValues[target]=value;Engine.pc_sample_level(tr,v);Changed();if(selected==tr){bool was=refreshing;refreshing=true;recordedLevel.Value=v;refreshing=was;}return;}
  if(target>=MidiBindings.FirstTrackControl){int k=target-MidiBindings.FirstTrackControl,tr=k/3,col=k%3+1,p=Engine.pc_track_param(tr,col);midiValues[target]=value;if(p<0)return;int lo=Engine.pc_min(p),hi=Engine.pc_max(p),v=lo+(value*(hi-lo)+63)/127;Engine.pc_set(p,v);if(!audio)Engine.pc_render(midiFlush,1);Changed();if(selected==tr){bool was=refreshing;refreshing=true;soundRows[col].Set(lo,hi,v);refreshing=was;}return;}
  int scaled=MidiBindings.Scaled(target,value);midiValues[target]=value;
  int tempo=Engine.pc_global_id(0);
  if(target==15)scaled=Engine.pc_min(tempo)+(value*(Engine.pc_max(tempo)-Engine.pc_min(tempo))+63)/127;
  if(target<4)Engine.pc_macro_set(target,scaled);
  else{
   if(target<=10)Engine.pc_set(Engine.pc_track_param(target-4,0),scaled);
   else if(target==11)Engine.pc_master(scaled);
   else if(target<=14)Engine.pc_direction_set(target==14?4:target-11,scaled);
   else Engine.pc_set(tempo,scaled);
   if(!audio)Engine.pc_render(midiFlush,1);Changed();
  }
  bool prior=refreshing;refreshing=true;
  if(target<4)macroRows[target].Set(-50,50,scaled);
  else if(target<=10){int tr=target-4;levels[tr].Value=Math.Max(levels[tr].Minimum,Math.Min(levels[tr].Maximum,scaled));if(selected==tr){int p=Engine.pc_track_param(tr,0);soundRows[0].Set(Engine.pc_min(p),Engine.pc_max(p),scaled);}}
  else if(target==11)masterSlider.Set(0,4096,scaled);
  else if(target<=14)composerRows[target-12].Set(0,100,scaled);
  else globalRows[0].Set(Engine.pc_min(tempo),Engine.pc_max(tempo),scaled);
  refreshing=prior;
 }
 void ShowMidiRow(int row){if(row<0||row>=midiGrid.Rows.Count)return;midiGrid.CurrentCell=midiGrid.Rows[row].Cells[0];if(row<midiGrid.FirstDisplayedScrollingRowIndex||row>=midiGrid.FirstDisplayedScrollingRowIndex+midiGrid.DisplayedRowCount(false))midiGrid.FirstDisplayedScrollingRowIndex=row;}
 int NextMidiTarget(int from){for(int i=1;i<=MidiTargets.Length;i++){int t=(from+i)%MidiTargets.Length;if(midiBindings.ForTarget(t)==null)return t;}return -1;}
 void CancelMidiLearn(){midiLearnTarget=-1;if(midiLearn!=null)midiLearn.Text="Learn next knob";}
 void UpdateMidiMap(){int top=midiGrid.Rows.Count>0?midiGrid.FirstDisplayedScrollingRowIndex:0;midiGrid.Rows.Clear();for(int i=0;i<MidiTargets.Length;i++){var b=midiBindings.ForTarget(i);midiGrid.Rows.Add(MidiTargets[i],b==null?"-":(b.Channel+1).ToString(),b==null?"-":(b.Kind==1?"note "+b.CC:b.CC.ToString()),b==null?"-":midiValues[i].ToString());}if(top>0&&top<midiGrid.Rows.Count)midiGrid.FirstDisplayedScrollingRowIndex=top;}
 void UpdateMidiValues(){if(midiGrid.Visible){for(int i=0;i<MidiTargets.Length;i++)if(midiBindings.ForTarget(i)!=null){string value=midiValues[i].ToString();if(Convert.ToString(midiGrid.Rows[i].Cells[3].Value)!=value)midiGrid.Rows[i].Cells[3].Value=value;}if(midiInput.Connected)midiStatus.Text=midiLast+(midiAppActive||midiBackground.Checked?"":" / background input disabled");}}
 void ApplyMpkMap(){CancelMidiLearn();midiBindings.CopyFrom(MidiBindings.MpkRecommended());UpdateMidiMap();midiLearnStatus.Text="MPK recommended map: K1 Filter, K2 Energy, K3 Space, K4 Dub, K5 Lead, K6 Drone, K7 Sequence, K8 Master. Learn any knob to change it.";}
 void ApplyMidimixMap(){CancelMidiLearn();midiBindings.CopyFrom(MidiBindings.MidimixRecommended());UpdateMidiMap();midiLearnStatus.Text="MIDImix recommended map: strips 1-7 are the tracks (knobs tone, movement, reverb; fader level), strip 8 the Conductor and Energy, master fader Master. Bank buttons change scene, Solo turns the Conductor on or off.";}
 void SaveMidiMap(){CancelMidiLearn();using(var d=new SaveFileDialog{Filter="NightClaw MIDI map|*.xml",DefaultExt="xml",FileName="NightClaw-MIDI-map"}){if(d.ShowDialog(this)!=DialogResult.OK)return;try{string tmp=d.FileName+"."+Guid.NewGuid().ToString("N")+".tmp";try{File.WriteAllText(tmp,midiBindings.Export());if(File.Exists(d.FileName))File.Replace(tmp,d.FileName,null);else File.Move(tmp,d.FileName);}finally{if(File.Exists(tmp))File.Delete(tmp);}midiLearnStatus.Text="Controller map saved.";}catch(Exception ex){midiLearnStatus.Text="Could not save controller map: "+ex.Message;}}}
 void LoadMidiMap(){CancelMidiLearn();using(var d=new OpenFileDialog{Filter="NightClaw MIDI map|*.xml"}){if(d.ShowDialog(this)!=DialogResult.OK)return;try{if(new FileInfo(d.FileName).Length>262144)throw new InvalidDataException("Controller map is too large.");midiBindings.Import(File.ReadAllText(d.FileName));CancelMidiLearn();UpdateMidiMap();midiLearnStatus.Text="Controller map loaded.";}catch(Exception ex){midiLearnStatus.Text="Could not load controller map: "+ex.Message;}}}
 void CloseMidi(){if(midiTimer!=null)midiTimer.Stop();if(midiInput!=null)DisconnectMidi("MIDI disconnected.");}
 protected override void WndProc(ref Message m){if(m.Msg==0x219&&(m.WParam.ToInt64()==7||m.WParam.ToInt64()==0x8004))midiTopology=true;base.WndProc(ref m);}
}
