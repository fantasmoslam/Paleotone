param([string]$BuildDirectory=(Join-Path $PSScriptRoot '../build/nightclaw-pc'))
$ErrorActionPreference='Stop'
$taskRoot=(Resolve-Path $BuildDirectory).Path
Add-Type -TypeDefinition 'using System;using System.Runtime.InteropServices;public static class PcDllPath{[DllImport("kernel32.dll",CharSet=CharSet.Unicode)]public static extern bool SetDllDirectory(string path);[DllImport("nightclaw-engine.dll",EntryPoint="pc_render",CallingConvention=CallingConvention.Cdecl)]public static extern void Render(float[] data,int frames);}'
[PcDllPath]::SetDllDirectory($taskRoot) | Out-Null
Add-Type -AssemblyName System.Windows.Forms
$taskAsm=[Reflection.Assembly]::LoadFile((Join-Path $taskRoot 'NightClaw.exe'))
$taskFormType=$taskAsm.GetType('NightClaw')
$taskEngine=$taskAsm.GetType('Engine')
$taskForm=[Activator]::CreateInstance($taskFormType)
$taskFlags=[Reflection.BindingFlags]'Instance,NonPublic'
$taskPanel=$taskFormType.GetField('planView',$taskFlags).GetValue($taskForm)
$taskTabs=$taskFormType.GetField('tabs',$taskFlags).GetValue($taskForm)
$taskExpanded=$taskFormType.GetField('expanded',$taskFlags).GetValue($taskForm)
$taskStyle=[System.Windows.Forms.Control].GetMethod('GetStyle',$taskFlags)
if(-not $taskStyle.Invoke($taskPanel,@([System.Windows.Forms.ControlStyles]::OptimizedDoubleBuffer))){throw 'Conductor panel is not buffered'}
$taskForm.Opacity=0
$taskForm.ShowInTaskbar=$false
$taskForm.Show()
$taskTabs.SelectedIndex=1
$taskExpanded.Checked=$true
$taskEngine.GetMethod('pc_set').Invoke($null,@($taskEngine.GetMethod('pc_global_id').Invoke($null,@(0)),160)) | Out-Null
$taskEngine.GetMethod('pc_master').Invoke($null,@(0)) | Out-Null
$taskEngine.GetMethod('pc_play').Invoke($null,@(1)) | Out-Null
[System.Windows.Forms.Application]::DoEvents()
$script:pcInvalidations=0
$taskPanel.add_Invalidated({$script:pcInvalidations++})
$taskBuffer=New-Object single[] 8820
$taskWatch=[Diagnostics.Stopwatch]::StartNew()
for($taskStep=0;$taskStep -lt 60;$taskStep++){
 [PcDllPath]::Render($taskBuffer,4410)
 do{[System.Windows.Forms.Application]::DoEvents();Start-Sleep -Milliseconds 5}while($taskWatch.ElapsedMilliseconds -lt ($taskStep+1)*100)
}
if($script:pcInvalidations -gt 6){throw "Too many conductor redraws: $script:pcInvalidations"}
$taskTabs.SelectedIndex=0
[System.Windows.Forms.Application]::DoEvents()
$taskPrior=$script:pcInvalidations
for($taskStep=0;$taskStep -lt 12;$taskStep++){
 [PcDllPath]::Render($taskBuffer,4410)
 [System.Windows.Forms.Application]::DoEvents();Start-Sleep -Milliseconds 100
}
if($script:pcInvalidations -ne $taskPrior){throw 'Hidden conductor still redrawing'}
$taskEngine.GetMethod('pc_panic').Invoke($null,@()) | Out-Null
$taskFormType.GetField('dirty',$taskFlags).SetValue($taskForm,$false)
$taskForm.Close();$taskForm.Dispose()
"PASS: buffered live form; $taskPrior conductor invalidations over six seconds of playback; no hidden-panel invalidations."

