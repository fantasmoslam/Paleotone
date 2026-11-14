// SPDX-License-Identifier: GPL-3.0-only
using System;using System.Collections.Generic;using System.Runtime.InteropServices;using System.Text;
// The WinMM callback only copies short packets. Driver calls and synthesis stay
// outside the callback, avoiding stop/reset/close callback deadlocks.
sealed class MidiInput : IDisposable {
 public sealed class Port {public int Id;public string Name;public override string ToString(){return (Id+1)+" - "+Name;}}
 [StructLayout(LayoutKind.Sequential,CharSet=CharSet.Unicode)] struct Caps {public ushort Mid,Pid;public uint Version;[MarshalAs(UnmanagedType.ByValTStr,SizeConst=32)] public string Name;public uint Support;}
 delegate void Callback(IntPtr handle,uint message,UIntPtr instance,UIntPtr data,UIntPtr stamp);
 [DllImport("winmm.dll")] static extern uint midiInGetNumDevs();
 [DllImport("winmm.dll",CharSet=CharSet.Unicode)] static extern uint midiInGetDevCapsW(UIntPtr id,out Caps caps,uint size);
 [DllImport("winmm.dll")] static extern uint midiInOpen(out IntPtr handle,uint id,Callback callback,UIntPtr instance,uint flags);
 [DllImport("winmm.dll")] static extern uint midiInStart(IntPtr handle);
 [DllImport("winmm.dll")] static extern uint midiInStop(IntPtr handle);
 [DllImport("winmm.dll")] static extern uint midiInReset(IntPtr handle);
 [DllImport("winmm.dll")] static extern uint midiInClose(IntPtr handle);
 [DllImport("winmm.dll",CharSet=CharSet.Unicode)] static extern uint midiInGetErrorTextW(uint error,StringBuilder text,uint length);
 readonly object gate=new object();readonly Queue<uint> packets=new Queue<uint>();readonly Callback callback;
 readonly Action signal;IntPtr handle;volatile bool accepting;string fault;bool signalled;
 public bool Connected{get{return handle!=IntPtr.Zero;}}
 public MidiInput(Action signal){this.signal=signal;callback=Receive;}
 public static List<Port> Ports(){var ports=new List<Port>();uint n=midiInGetNumDevs();for(uint i=0;i<n;i++){Caps c;if(midiInGetDevCapsW((UIntPtr)i,out c,(uint)Marshal.SizeOf(typeof(Caps)))==0)ports.Add(new Port{Id=(int)i,Name=c.Name});}return ports;}
 public static string Signature(List<Port> ports){var b=new StringBuilder();foreach(var p in ports)b.Append(p.Id).Append(':').Append(p.Name).Append('\n');return b.ToString();}
 static string Error(uint code){var b=new StringBuilder(256);midiInGetErrorTextW(code,b,256);return b.Length>0?b.ToString():"Windows MIDI error "+code;}
 public void Open(int id){Close();uint r=midiInOpen(out handle,(uint)id,callback,UIntPtr.Zero,0x30000);if(r!=0){handle=IntPtr.Zero;throw new InvalidOperationException(Error(r));}accepting=true;r=midiInStart(handle);if(r!=0){Close();throw new InvalidOperationException(Error(r));}}
 void Receive(IntPtr source,uint message,UIntPtr instance,UIntPtr data,UIntPtr stamp){
  if(!accepting)return;bool wake=false;
  try{lock(gate){if(!accepting)return;
   if(message==0x3c3||message==0x3cc){if(packets.Count>=2048){packets.Clear();fault="MIDI input overflow. Notes released; reconnect the controller.";}else packets.Enqueue((uint)data.ToUInt64());}
   else if(message==0x3c5)fault="The MIDI driver reported invalid data. Notes released.";
   else return;
   if(!signalled){signalled=true;wake=true;}
  }if(wake&&signal!=null)signal();}catch(Exception){lock(gate){fault="MIDI callback failed. Notes released.";}}
 }
 public uint[] Drain(out string error){lock(gate){int n=Math.Min(128,packets.Count);var result=new uint[n];for(int i=0;i<n;i++)result[i]=packets.Dequeue();error=fault;fault=null;signalled=packets.Count>0;return result;}}
 public void Clear(){lock(gate){packets.Clear();fault=null;signalled=false;}}
 public void Close(){accepting=false;IntPtr old=handle;handle=IntPtr.Zero;if(old!=IntPtr.Zero){midiInStop(old);midiInReset(old);midiInClose(old);}Clear();GC.KeepAlive(callback);}
 public void Dispose(){Close();}
}
