// SPDX-License-Identifier: GPL-3.0-only
using System;using System.Collections.Generic;using System.IO;using System.Xml;
// Pure monophonic key ownership: last note priority, per-channel sustain,
// channel-aware note-offs and no timeout on held notes.
sealed class MidiRouter {
 readonly bool[] down=new bool[2048],latched=new bool[2048],pedal=new bool[16],taken=new bool[2048];readonly int[] velocity=new int[2048];
 readonly List<int> order=new List<int>();int active=-1,channel=-1;
 public Action<int,bool> Note;public Action<int,int,int> Control;public Action<int> Creature;
 // Bend: channel, -8192..8191. Button: channel, note, velocity; returns true when the note
 // is taken for MIDI Learn or a learned action, so it never plays Lead.
 public Action<int,int> Bend;public Func<int,int,int,bool> Button;
 public int ActiveVelocity{get{return active<0?0:velocity[active];}}
 public bool CreaturePads;public int Channel{get{return channel;}set{if(value<-1||value>15)throw new ArgumentOutOfRangeException();Reset();channel=value;}}
 public int ActiveNote{get{return active<0?-1:active%128;}}
 void Reconcile(bool retrigger){int next=order.Count>0?order[order.Count-1]:-1;if(next==active&&!retrigger)return;
  int prior=active;active=next;if(prior>=0&&Note!=null)Note(prior%128,false);if(next>=0&&Note!=null)Note(next%128,true);
 }
 void ReleaseChannel(int ch,bool kill){for(int i=order.Count-1;i>=0;i--){int key=order[i];if(key/128!=ch)continue;down[key]=false;if(!kill&&pedal[ch])latched[key]=true;else{latched[key]=false;order.RemoveAt(i);}}if(kill)pedal[ch]=false;Reconcile(false);}
 void Pedal(int ch,bool on){pedal[ch]=on;if(!on){for(int i=order.Count-1;i>=0;i--){int key=order[i];if(key/128==ch&&!down[key]){latched[key]=false;order.RemoveAt(i);}}Reconcile(false);}}
 public void Packet(uint raw){int status=(int)(raw&255),type=status&240,ch=status&15,a=(int)(raw>>8&127),b=(int)(raw>>16&127);
  if(status==255){Reset();return;}
  if(status<128||status>=240)return;
  int key=ch*128+a;   /* (a learned pad or key comes first: ahead of the creature pads and the channel filter) */
  if(type==144&&b>0){taken[key]=Button!=null&&Button(ch,a,b);if(taken[key])return;}
  else if((type==128||type==144)&&taken[key]){taken[key]=false;return;}
  if(CreaturePads&&ch==9&&(type==128||type==144)){if(type==144&&b>0&&a>=48&&a<56&&Creature!=null)Creature(a-48);return;}
  if(channel>=0&&channel!=ch)return;
  if(type==224){if(Bend!=null)Bend(ch,(b<<7|a)-8192);return;}
  if(type==144&&b>0){velocity[key]=b;bool retrigger=active==key;down[key]=true;latched[key]=false;order.Remove(key);order.Add(key);Reconcile(retrigger);}
  else if(type==128||type==144){if(!down[key]&&!latched[key])return;down[key]=false;if(pedal[ch])latched[key]=true;else{latched[key]=false;order.Remove(key);}Reconcile(false);}
  else if(type==176){if(a==64)Pedal(ch,b>=64);else if(a==120)ReleaseChannel(ch,true);else if(a==123)ReleaseChannel(ch,false);else if(a==121)Pedal(ch,false);else if(Control!=null)Control(ch,a,b);}
 }
 public void Reset(){int prior=active;active=-1;Array.Clear(down,0,down.Length);Array.Clear(latched,0,latched.Length);Array.Clear(pedal,0,pedal.Length);Array.Clear(taken,0,taken.Length);order.Clear();if(prior>=0&&Note!=null)Note(prior%128,false);}
}
sealed class MidiBindings {
 // Kind 0: a controller (CC); kind 1: a note, for the action targets. Target ids are stable:
 // 0-15 are the continuous targets of 0.5.0, 16-20 the actions, appended after them, then 21-41
 // each track's tone, movement and reverb (track t, column c 1-3: 21+3t+c-1), then 42-45 the
 // Recorded instrument level of Drone, Sequence, Lead and Sequence 2 (42+t).
 public sealed class Binding {public int Target,Channel,CC,Kind;}
 public const int TargetCount=46,FirstAction=16,ActionEnd=21,FirstTrackControl=21,FirstRecordedLevel=42;
 public static bool IsAction(int target){return target>=FirstAction&&target<ActionEnd;}
 public static int TrackControl(int track,int column){return FirstTrackControl+3*track+column-1;}
 public static int RecordedLevel(int track){return FirstRecordedLevel+track;}
 readonly List<Binding> items=new List<Binding>();
 public IList<Binding> Items{get{return items.AsReadOnly();}}
 public static bool AllowedCC(int cc){return cc>=0&&cc<120&&cc!=64;}
 public void Assign(int target,int channel,int cc){Assign(target,channel,cc,0);}
 public void Assign(int target,int channel,int number,int kind){if(target<0||target>=TargetCount||channel<0||channel>15||kind<0||kind>1||(kind==0?!AllowedCC(number):number<0||number>127||!IsAction(target)))throw new InvalidDataException("Invalid controller mapping.");items.RemoveAll(b=>b.Target==target||b.Kind==kind&&b.Channel==channel&&b.CC==number);items.Add(new Binding{Target=target,Channel=channel,CC=number,Kind=kind});}
 public void Remove(int target){items.RemoveAll(b=>b.Target==target);}
 public int Find(int channel,int cc){foreach(var b in items)if(b.Kind==0&&b.Channel==channel&&b.CC==cc)return b.Target;return -1;}
 public int FindNote(int channel,int note){foreach(var b in items)if(b.Kind==1&&b.Channel==channel&&b.CC==note)return b.Target;return -1;}
 public Binding ForTarget(int target){foreach(var b in items)if(b.Target==target)return b;return null;}
 public string Export(){var d=new XmlDocument();var root=d.CreateElement("NightClawMidiMap");root.SetAttribute("version","1");d.AppendChild(root);foreach(var b in items){var e=d.CreateElement("Binding");e.SetAttribute("target",b.Target.ToString());e.SetAttribute("channel",b.Channel.ToString());if(b.Kind==1)e.SetAttribute("note",b.CC.ToString());else e.SetAttribute("cc",b.CC.ToString());root.AppendChild(e);}return d.OuterXml;}
 public void Import(string text){if(text.Length>262144)throw new InvalidDataException("Controller map is too large.");var d=new XmlDocument();d.XmlResolver=null;using(var reader=XmlReader.Create(new StringReader(text),new XmlReaderSettings{DtdProcessing=DtdProcessing.Prohibit,XmlResolver=null}))d.Load(reader);
  if(d.DocumentElement==null||d.DocumentElement.Name!="NightClawMidiMap"||d.DocumentElement.GetAttribute("version")!="1")throw new InvalidDataException("Unsupported controller map.");
  var next=new MidiBindings();foreach(XmlNode node in d.DocumentElement.ChildNodes){var e=node as XmlElement;if(e==null)continue;if(e.Name!="Binding")throw new InvalidDataException("Unknown controller-map entry.");int t,ch,cc;bool note=e.HasAttribute("note");if(note==e.HasAttribute("cc")||!int.TryParse(e.GetAttribute("target"),out t)||!int.TryParse(e.GetAttribute("channel"),out ch)||!int.TryParse(e.GetAttribute(note?"note":"cc"),out cc)||next.ForTarget(t)!=null||(note?next.FindNote(ch,cc):next.Find(ch,cc))>=0)throw new InvalidDataException("Duplicate or invalid controller mapping.");next.Assign(t,ch,cc,note?1:0);}items.Clear();foreach(var b in next.items)items.Add(b);
 }
 // Recommended map for the Akai MPK mini Plus (and mk3) factory program: knobs K1-K8 send CC 70-77
 // on channel 1. K1 Filter, K2 Energy, K3 Space, K4 Dub, K5 Lead, K6 Drone, K7 Sequence, K8 Master.
 // The pads stay creature calls and the keys stay the Lead; Learn still overrides any knob.
 public static readonly int[] MpkKnobTargets={0,2,3,1,6,4,5,11};
 public static MidiBindings MpkRecommended(){var m=new MidiBindings();for(int k=0;k<8;k++)m.Assign(MpkKnobTargets[k],0,70+k);return m;}
 public static bool IsMpk(string portName){return portName!=null&&portName.IndexOf("MPK",StringComparison.OrdinalIgnoreCase)>=0;}
 public void CopyFrom(MidiBindings other){items.Clear();foreach(var b in other.items)items.Add(new Binding{Target=b.Target,Channel=b.Channel,CC=b.CC,Kind=b.Kind});}
 // Recommended map for the Akai MIDImix factory preset (channel 1). Strips 1-7 are the tracks
 // (Drone, Sequence, Lead, Sequence 2, Atmosphere, Skin drums, Creature calls): top knob tone,
 // middle movement, bottom reverb, fader level. Strip 8: knobs Focus, Closing space,
 // Development, fader Energy. Master fader: Master. Bank left/right: previous/next scene;
 // Solo: Conductor on/off; strip 8 Rec Arm: play/stop; strip 8 Mute: silence.
 static readonly int[] MidimixKnobBase={16,20,24,28,46,50,54,58};
 public static MidiBindings MidimixRecommended(){var m=new MidiBindings();
  for(int s=0;s<7;s++){int b=MidimixKnobBase[s];for(int c=1;c<=3;c++)m.Assign(TrackControl(s,c),0,b+c-1);m.Assign(4+s,0,b+3);}
  m.Assign(12,0,58);m.Assign(13,0,59);m.Assign(14,0,60);m.Assign(2,0,61);m.Assign(11,0,62);
  m.Assign(19,0,25,1);m.Assign(18,0,26,1);m.Assign(20,0,27,1);m.Assign(16,0,24,1);m.Assign(17,0,22,1);return m;}
 public static bool IsMidimix(string portName){return portName!=null&&portName.IndexOf("MIDI Mix",StringComparison.OrdinalIgnoreCase)>=0||portName!=null&&portName.IndexOf("MIDImix",StringComparison.OrdinalIgnoreCase)>=0;}
 public static int Scaled(int target,int value){int v=Math.Max(0,Math.Min(127,value));return target==11?(v*4096+63)/127:(v*100+63)/127-(target<4?50:0);}
}
// MIDI Learn waits for a deliberate turn: the first controller whose value moves
// across at least Span steps since Learn was armed. A single message, or a
// controller that is already streaming small jitter (a resting joystick or a
// noisy knob), is not enough to take the assignment.
sealed class MidiLearnDetector {
 public const int Span=12;
 readonly Dictionary<int,int[]> seen=new Dictionary<int,int[]>();int target=-1;
 public void Reset(int newTarget){target=newTarget;seen.Clear();}
 public bool Offer(int learnTarget,int channel,int cc,int value){
  if(learnTarget!=target)Reset(learnTarget);if(learnTarget<0||!MidiBindings.AllowedCC(cc))return false;
  int key=channel*128+cc;int[] r;if(!seen.TryGetValue(key,out r)){seen[key]=new[]{value,value};return false;}
  if(value<r[0])r[0]=value;if(value>r[1])r[1]=value;if(r[1]-r[0]<Span)return false;Reset(-1);return true;}
}
