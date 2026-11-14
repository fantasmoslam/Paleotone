// SPDX-License-Identifier: GPL-3.0-only
using System;using System.Collections.Generic;using System.Drawing;using System.Runtime.InteropServices;using System.Windows.Forms;
partial class NightClaw {
 TreeView toolTree;TableLayoutPanel toolEditor;Label toolTitle;TabPage performTab,toolsTab;
 readonly List<Action> heldToolReleases=new List<Action>();
 readonly List<CheckBox> transientChecks=new List<CheckBox>();
 readonly List<SliderRow> macroRows=new List<SliderRow>();
 bool toolsRefreshing;
 sealed class ToolGroup {public string Name;public List<int> Params=new List<int>();}
 string PtrName(IntPtr p){return Marshal.PtrToStringAnsi(p);}
 void BuildTools(){
  toolsTab=new TabPage("NightClaw tools"){BackColor=Dark};performTab=new TabPage("Perform"){BackColor=Dark};tabs.TabPages.Add(toolsTab);tabs.TabPages.Add(performTab);
  var split=Table(2);split.ColumnStyles.Add(new ColumnStyle(SizeType.Absolute,280));split.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,100));toolsTab.Controls.Add(split);
  toolTree=new TreeView{Dock=DockStyle.Fill,BackColor=PanelColor,ForeColor=Bone,Font=new Font("Segoe UI",13),ItemHeight=30,HideSelection=false,BorderStyle=BorderStyle.None};split.Controls.Add(toolTree,0,0);
  var right=Table(1);right.RowStyles.Add(new RowStyle(SizeType.Absolute,45));right.RowStyles.Add(new RowStyle(SizeType.Percent,100));right.RowStyles.Add(new RowStyle(SizeType.Absolute,45));split.Controls.Add(right,1,0);
  toolTitle=TextLabel("NightClaw tools",18,Yellow);right.Controls.Add(toolTitle,0,0);toolEditor=Sliders();toolEditor.ColumnStyles[0].Width=190;right.Controls.Add(toolEditor,0,1);
  right.Controls.Add(TextLabel("Scene edits are saved with your project. MIDI input and knob mapping are on the MIDI page. Output routing is pending.",11,Purple),0,2);
  var covered=new HashSet<int>();
  for(int i=0;i<Engine.pc_tool_group_count();i++){
   var group=new ToolGroup{Name=PtrName(Engine.pc_tool_group_name(i))};
   for(int j=0;j<12;j++){int p=Engine.pc_tool_group_param(i,j);if(p>=0){group.Params.Add(p);covered.Add(p);}}
   AddToolGroup(group);
  }
  var other=new ToolGroup{Name="Other engine controls"};for(int p=0;p<Engine.pc_param_count();p++)if(!covered.Contains(p))other.Params.Add(p);AddToolGroup(other);
  toolTree.Nodes.Add(new TreeNode("Custom scale"){Tag=-2});
  toolTree.AfterSelect+=(s,e)=>ShowToolNode(e.Node);toolTree.SelectedNode=toolTree.Nodes[0];
  BuildPerform();tabs.SelectedIndexChanged+=(s,e)=>{if(tabs.SelectedTab==performTab)RefreshTools();if(tabs.SelectedTab==toolsTab)ShowToolNode(toolTree.SelectedNode);if(tabs.SelectedIndex==0||tabs.SelectedIndex==2)RefreshAll();};
 }
 void AddToolGroup(ToolGroup group){if(group.Params.Count==0)return;var rootNode=new TreeNode(group.Name){Tag=group};foreach(int p in group.Params)rootNode.Nodes.Add(new TreeNode(Engine.ParamName(p)){Tag=p});toolTree.Nodes.Add(rootNode);}
 void ShowToolNode(TreeNode node){
  if(node==null||toolEditor==null)return;toolEditor.SuspendLayout();
  while(toolEditor.Controls.Count>0)toolEditor.Controls[0].Dispose();toolEditor.RowStyles.Clear();toolEditor.RowCount=0;
  if(node.Tag is int&&(int)node.Tag==-2){
   toolTitle.Text="Custom scale";var notes=new FlowLayoutPanel{Dock=DockStyle.Fill};toolEditor.RowStyles.Add(new RowStyle(SizeType.Absolute,160));toolEditor.Controls.Add(notes,0,0);toolEditor.SetColumnSpan(notes,3);
   for(int step=0;step<12;step++){int bit=1<<step;var c=new CheckBox{Text=PtrName(Engine.pc_pool_note_name(step)),Checked=(Engine.pc_pool_get()&bit)!=0,Enabled=step!=0,ForeColor=Bone,Width=72,Height=44};bool changing=false;c.CheckedChanged+=(s,e)=>{if(changing)return;int mask=Engine.pc_pool_get();int next=c.Checked?mask|bit:mask&~bit;if(Engine.pc_pool_set(next)!=0){changing=true;c.Checked=!c.Checked;changing=false;}else Changed();};notes.Controls.Add(c);}
   notes.Controls.Add(new Label{Text="Keep the root and at least two other notes.",AutoSize=true,ForeColor=Purple});toolEditor.ResumeLayout();return;
  }
  var group=node.Tag as ToolGroup;var ids=group!=null?group.Params:new List<int>{(int)node.Tag};toolTitle.Text=node.Text;int row=0;
  foreach(int id in ids){int p=id;
   if(Engine.pc_param_is_mask(p)!=0){
    toolEditor.RowStyles.Add(new RowStyle(SizeType.Absolute,80));toolEditor.Controls.Add(TextLabel(Engine.ParamName(p),13,Bone),0,row);
    var bits=new FlowLayoutPanel{Dock=DockStyle.Fill,BackColor=Dark,AutoScroll=false};int value=Engine.pc_get(p);
    for(int bit=0;bit<16;bit++){int flag=1<<bit;var check=new CheckBox{Text=(bit+1).ToString(),Checked=(value&flag)!=0,ForeColor=Bone,AutoSize=false,Width=48,Height=30};check.CheckedChanged+=(s,e)=>{int current=Engine.pc_get(p);Engine.pc_set(p,unchecked((short)(check.Checked?current|flag:current&~flag)));Changed();};bits.Controls.Add(check);}
    toolEditor.Controls.Add(bits,1,row);toolEditor.SetColumnSpan(bits,2);row++;
   }else{
    var slider=AddSlider(toolEditor,row++,Engine.ParamName(p),Engine.pc_min(p),Engine.pc_max(p),Engine.pc_get(p),Yellow,v=>Engine.pc_set(p,v),v=>Engine.ValueText(p,v));
    if(Engine.pc_param_is_midi(p)!=0){slider.Bar.Enabled=false;slider.Value.Text="Pending";}
   }
  }
  toolEditor.RowCount=row+1;toolEditor.RowStyles.Add(new RowStyle(SizeType.Percent,100));toolEditor.ResumeLayout();
 }
 CheckBox ToolToggle(string text,int kind,int flag){
  var c=new CheckBox{Text=text,ForeColor=Bone,Font=new Font("Segoe UI",12),AutoSize=false,Width=180,Height=38,Tag=new[]{kind,flag}};
  c.CheckedChanged+=(s,e)=>{if(toolsRefreshing)return;int current=Engine.pc_tool_state(kind);Engine.pc_tool_set(kind,c.Checked?current|flag:current&~flag);};transientChecks.Add(c);return c;
 }
 void ToolHold(FlowLayoutPanel panel,string text,int kind,int flag){
  var b=Btn(text);bool held=false;
  b.MouseDown+=(s,e)=>{if(e.Button==MouseButtons.Left){held=true;b.Capture=true;Engine.pc_tool_set(kind,Engine.pc_tool_state(kind)|flag);b.BackColor=Red;}};
  Action release=()=>{if(!held)return;held=false;Engine.pc_tool_set(kind,Engine.pc_tool_state(kind)&~flag);b.BackColor=PanelColor;};
  heldToolReleases.Add(release);
  b.MouseUp+=(s,e)=>{release();b.Capture=false;};b.MouseCaptureChanged+=(s,e)=>{if(!b.Capture)release();};b.KeyDown+=(s,e)=>{if((e.KeyCode==Keys.Space||e.KeyCode==Keys.Enter)&&!held){held=true;Engine.pc_tool_set(kind,Engine.pc_tool_state(kind)|flag);b.BackColor=Red;e.Handled=true;}};b.KeyUp+=(s,e)=>release();b.Leave+=(s,e)=>release();panel.Controls.Add(b);
 }
 void ToolSolo(FlowLayoutPanel panel,string text,int audibleMask){
  var b=Btn(text);bool held=false;int prior=0;
  Action release=()=>{if(held){held=false;Engine.pc_tool_set(2,prior);b.BackColor=PanelColor;}};
  heldToolReleases.Add(release);
  b.MouseDown+=(s,e)=>{if(e.Button==MouseButtons.Left){prior=Engine.pc_tool_state(2);held=true;b.Capture=true;Engine.pc_tool_set(2,127&~audibleMask);b.BackColor=Red;}};
  b.MouseUp+=(s,e)=>{release();b.Capture=false;};b.MouseCaptureChanged+=(s,e)=>{if(!b.Capture)release();};b.Leave+=(s,e)=>release();panel.Controls.Add(b);
 }
 void BuildPerform(){
  var root=Table(2);root.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,45));root.ColumnStyles.Add(new ColumnStyle(SizeType.Percent,55));performTab.Controls.Add(root);
  var left=Table(1);left.RowStyles.Add(new RowStyle(SizeType.Absolute,40));left.RowStyles.Add(new RowStyle(SizeType.Absolute,230));left.RowStyles.Add(new RowStyle(SizeType.Percent,100));root.Controls.Add(left,0,0);
  left.Controls.Add(TextLabel("Perform macros",20,Yellow),0,0);var macros=Sliders();string[] labels={"Filter","Dub","Energy","Space"};for(int i=0;i<4;i++){int id=i;macroRows.Add(AddSlider(macros,i,labels[i],-50,50,0,Yellow,v=>Engine.pc_macro_set(id,v),v=>v.ToString("+0;-0;0"),false));}left.Controls.Add(macros,0,1);
  var actions=new FlowLayoutPanel{Dock=DockStyle.Fill,AutoScroll=true};left.Controls.Add(actions,0,2);
  string[] actionNames={"Next chord","Grow new patterns","Forget Lead theme","Rewalk chords","Reset scene to factory","Stop creature call"};
  for(int i=0;i<actionNames.Length;i++){int action=i;var b=Btn(actionNames[i]);b.Click+=(s,e)=>{if(action==4&&MessageBox.Show(this,"Reset the current scene to its factory settings?","Reset scene",MessageBoxButtons.YesNo)!=DialogResult.Yes)return;if(action==1||action==2||action==4)ResetMidiNotes();Engine.pc_tool_action(action);RefreshAll();if(action!=0&&action!=5)Changed();};actions.Controls.Add(b);}
  var reset=Btn("Release all performance");reset.Click+=(s,e)=>{ReleaseHeldTools();for(int k=0;k<6;k++)Engine.pc_tool_set(k,0);for(int k=0;k<4;k++)Engine.pc_macro_set(k,0);RefreshTools();};actions.Controls.Add(reset);
  actions.Controls.Add(ToolToggle("Hold / Freeze",0,1));actions.Controls.Add(ToolToggle("Lock patterns",1,1));actions.Controls.Add(ToolToggle("Automatic calls",6,1));
  string[] muteNames={"Mute Drone","Mute Sequence","Mute Lead","Mute Sequence 2","Mute Atmosphere","Mute drums / calls"};int[] muteFlags={1,2,4,24,32,64};for(int i=0;i<muteNames.Length;i++)actions.Controls.Add(ToolToggle(muteNames[i],2,muteFlags[i]));
  for(int i=0;i<muteNames.Length;i++)ToolSolo(actions,muteNames[i].Replace("Mute ","Solo "),muteFlags[i]);
  var right=Table(1);right.RowStyles.Add(new RowStyle(SizeType.Absolute,40));right.RowStyles.Add(new RowStyle(SizeType.Percent,100));right.RowStyles.Add(new RowStyle(SizeType.Absolute,120));right.RowStyles.Add(new RowStyle(SizeType.Absolute,45));root.Controls.Add(right,1,0);
  right.Controls.Add(TextLabel("Effects - press and hold",20,Red),0,0);var effects=new FlowLayoutPanel{Dock=DockStyle.Fill,AutoScroll=true};right.Controls.Add(effects,0,1);for(int i=0;i<16;i++)ToolHold(effects,PtrName(Engine.pc_fx_name(i)),3,1<<i);
  var moves=new FlowLayoutPanel{Dock=DockStyle.Fill};right.Controls.Add(moves,0,2);ToolHold(moves,"Rise",4,1);ToolHold(moves,"Close",4,2);ToolHold(moves,"Transpose",4,4);ToolHold(moves,"Drop sequences",5,8);ToolHold(moves,"Echo move",5,16);ToolHold(moves,"Sweep move",5,1);ToolHold(moves,"Open move",5,2);ToolHold(moves,"Close move",5,4);
  right.Controls.Add(TextLabel("Performance moves are temporary. Effects release when you let go or leave the app.",11,Purple),0,3);
 }
 void ReleaseHeldTools(){foreach(var release in heldToolReleases)release();Engine.pc_tool_set(3,0);Engine.pc_tool_set(4,0);Engine.pc_tool_set(5,0);}
 void UpdateToolReadings(){if(tabs.SelectedTab==performTab)for(int i=0;i<macroRows.Count;i++)macroRows[i].Value.Text="Heard "+Engine.pc_macro_get(i).ToString("+0;-0;0");}
 void RefreshTools(){if(toolTree==null)return;toolsRefreshing=true;bool prior=refreshing;refreshing=true;for(int i=0;i<macroRows.Count;i++)macroRows[i].Set(-50,50,Engine.pc_macro_get(i));foreach(var c in transientChecks){var tag=(int[])c.Tag;c.Checked=(Engine.pc_tool_state(tag[0])&tag[1])!=0;}refreshing=prior;toolsRefreshing=false;if(tabs.SelectedTab==toolsTab)ShowToolNode(toolTree.SelectedNode);}
}
