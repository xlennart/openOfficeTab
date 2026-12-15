param(
 [ValidateSet('x86','x64')][string]$Architecture='x64',
 [ValidateSet('Word','Excel','PowerPoint')][string]$HostName='Word',
 [string]$OutputDirectory
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
. (Join-Path $PSScriptRoot 'common.ps1')
. (Join-Path $root 'scripts/desktop-service.ps1') -Library
Add-Type -AssemblyName System.Drawing
Add-Type -ReferencedAssemblies 'System.Drawing.dll' -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;
using System.Threading;
public static class OotTestShortcut {
 [StructLayout(LayoutKind.Sequential)] struct NativePoint { public int X,Y; }
 [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
 [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr w,out int p);
 [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr w);
 [DllImport("user32.dll")] static extern bool BringWindowToTop(IntPtr w);
 [DllImport("user32.dll")] static extern bool AttachThreadInput(uint from,uint to,bool attach);
 [DllImport("user32.dll")] static extern IntPtr WindowFromPoint(NativePoint point);
 [DllImport("user32.dll")] static extern IntPtr GetAncestor(IntPtr hwnd,uint flags);
 [DllImport("kernel32.dll")] static extern uint GetCurrentThreadId();
 [DllImport("user32.dll")] static extern void keybd_event(byte vk,byte scan,uint flags,UIntPtr extra);
 static void Focus(long handle,int pid) {
  var window=new IntPtr(handle);
  int owner;
  if(GetWindowThreadProcessId(window,out owner)==0||owner!=pid)
   throw new InvalidOperationException("Office test window ownership changed.");
  var foreground=GetForegroundWindow();
  if(foreground==window)return;
  int foregroundOwner;
  uint foregroundThread=GetWindowThreadProcessId(foreground,out foregroundOwner);
  uint driverThread=GetCurrentThreadId();
  bool attached=foregroundThread!=0&&foregroundThread!=driverThread&&AttachThreadInput(driverThread,foregroundThread,true);
  try {
   BringWindowToTop(window);
   SetForegroundWindow(window);
  } finally {
   if(attached)AttachThreadInput(driverThread,foregroundThread,false);
  }
  for(int attempt=0;attempt<20&&GetForegroundWindow()!=window;attempt++)Thread.Sleep(25);
  if(GetForegroundWindow()!=window)
   throw new InvalidOperationException("Office test window is not in the foreground.");
 }
 public static void Press(long handle,int pid,byte key,params byte[] modifiers) {
  Focus(handle,pid);
  foreach(var m in modifiers)keybd_event(m,0,0,UIntPtr.Zero);
  try {
   uint extended=key>=0x25&&key<=0x28?1u:0u;
   keybd_event(key,0,extended,UIntPtr.Zero);
   keybd_event(key,0,extended|2,UIntPtr.Zero);
  } finally {
   for(int i=modifiers.Length-1;i>=0;i--)keybd_event(modifiers[i],0,2,UIntPtr.Zero);
  }
 }
 public static int[] CheckColors(long handle,int pid,Rectangle area,int panel,int selected,string png) {
  Focus(handle,pid);
  foreach(int offset in new[]{area.Width/4,area.Width/2,area.Width*3/4}){
   var point=new NativePoint{X=area.Left+offset,Y=area.Top+area.Height/2};
   if(GetAncestor(WindowFromPoint(point),2)!=new IntPtr(handle))
    throw new InvalidOperationException("The Office preview sample is obscured.");
  }
  using(var bitmap=new Bitmap(area.Width,area.Height)) {
   using(var graphics=Graphics.FromImage(bitmap)) graphics.CopyFromScreen(area.Location,Point.Empty,area.Size);
   int panelCount=0,selectedCount=0;
   for(int y=0;y<bitmap.Height;y++)for(int x=0;x<bitmap.Width;x++){
    int color=bitmap.GetPixel(x,y).ToArgb()&0xFFFFFF;
    if(color==panel)panelCount++;
    if(color==selected)selectedCount++;
   }
   bitmap.Save(png,ImageFormat.Png);
   return new[]{panelCount,selectedCount};
  }
 }
}
'@
function Wait-State([scriptblock]$Match,[string]$Stage){
 $deadline=[DateTime]::UtcNow.AddSeconds(12)
 do{
  try{$state=$api.GetState()|ConvertFrom-Json;if(& $Match $state){return $state}}catch{}
  Start-Sleep -Milliseconds 120
 }while([DateTime]::UtcNow -lt $deadline)
 throw "Office state did not match after $Stage."
}
function Press-Shortcut($State,[byte]$Key,[byte[]]$Modifiers){
 $tab=@($State.views|Where-Object id -eq $State.activeId)
 if($tab.Count -ne 1){throw 'Current test document window is ambiguous.'}
 [OotTestShortcut]::Press([long]$tab[0].hwnd,$owned.Id,$Key,$Modifiers)
}
function Set-Appearance($Values){
 [void](Invoke-OotDesktopAction appearance ([pscustomobject]@{changes=[pscustomobject]$Values}))
}
function Get-VisiblePane($State){
 $State.paneMetrics|Where-Object {$_.viewId -eq $State.activeId -and $_.displayVisible -and $_.width -ge 100 -and $_.height -ge 16}
}
function Check-Panel($State,[int]$Panel,[int]$Selected,[string]$Name){
 $pane=@(Get-VisiblePane $State)
 $tab=@($State.views|Where-Object id -eq $State.activeId)
 if($pane.Count -ne 1 -or $tab.Count -ne 1){throw 'Visible test pane is ambiguous.'}
 $sampleWidth=[Math]::Min($pane[0].width,[Math]::Round(340*$pane[0].dpi/96))
 $area=[Drawing.Rectangle]::new($pane[0].displayLeft,$pane[0].displayTop,$sampleWidth,$pane[0].height)
 $colors=[OotTestShortcut]::CheckColors([long]$tab[0].hwnd,$owned.Id,$area,$Panel,$Selected,(Join-Path $artifacts "tab-panel-$Architecture-$HostName-$Name.png"))
 if($colors[0] -lt 40 -or $colors[1] -lt 40){throw "Visible $Name panel has unexpected colors."}
 $report.checks+=@{name=($Name+'-native-panel');color=$State.diagnostics.barBackground;panelPixels=$colors[0];selectedPixels=$colors[1]}
}
$processName=@{Word='WINWORD';Excel='EXCEL';PowerPoint='POWERPNT'}[$HostName]
$artifacts=if($OutputDirectory){$OutputDirectory}else{Join-Path $root 'artifacts'}
New-Item -ItemType Directory -Path $artifacts -Force|Out-Null
$report=[ordered]@{host=$HostName;architecture=$Architecture;status='running';checks=@();startedUtc=[DateTime]::UtcNow.ToString('o')}
$app=$null;$collection=$null;$first=$null;$second=$null;$api=$null;$owned=$null;$original=$null;$expectedCount=0
try{
 if((Get-Process -Id $PID).SessionId -eq 0 -or (Get-Process WINWORD,EXCEL,POWERPNT -ErrorAction SilentlyContinue)){throw 'Office test requires an idle interactive desktop.'}
 if([OpenOfficeTab.Desktop.Api]::OfficeArchitecture() -ne $Architecture){throw 'Unexpected Office architecture.'}
 $report.dllSha256=[OpenOfficeTab.Desktop.Api]::Hash((Join-Path $root "dist/$Architecture/openOfficetab.dll"))
 $original=(Get-OotState).appearance
 $raw=[OpenOfficeTab.Desktop.Api]::Read($script:DataRoot)|ConvertFrom-Json
 $originalNative=@{
  visible=if($raw.openOfficetab.visible -eq '0'){'0'}else{'1'}
  customBarColor=if($raw.openOfficetab.customBarColor -eq '1'){'1'}else{'0'}
 }
 Set-Appearance @{themeMode=1;barStyle=0;grayPanel=$false;group=$true;tabWidth=120;widthMode=0;shortcutNext=295;shortcutPrevious=1317;shortcutToggle=7}
 [OpenOfficeTab.Desktop.Api]::Merge($script:DataRoot,'openOfficetab','{"visible":"1","customBarColor":"0"}')
 $app=New-Object -ComObject ($HostName+'.Application')
 $processes=@(Get-Process -Name $processName -ErrorAction Stop)
 if($processes.Count -ne 1){throw 'Cannot prove test Office process ownership.'}
 $owned=$processes[0];$report.pid=$owned.Id;$report.startUtc=$owned.StartTime.ToUniversalTime().ToString('o')
 switch($HostName){
  'Word' {$collection=$app.Documents;$app.Visible=$true}
  'Excel' {$collection=$app.Workbooks;$app.Visible=$true}
  'PowerPoint' {$collection=$app.Presentations;$app.Visible=-1}
 }
 if($collection.Count -ne 0){throw 'Existing Office content preserved.'}
 $first=$collection.Add();$expectedCount=1
 $second=$collection.Add();$expectedCount=2
 $api=$app.COMAddIns.Item('openOfficetab.Connect').Object
 if(!$api){throw 'Office did not load the candidate.'}
 [void]$api.Refresh()
 $state=Wait-State {param($s) $s.tabCount -eq 2 -and $s.visible -and $s.diagnostics.barBackground -eq '#FFFFFF' -and @(Get-VisiblePane $s).Count -eq 1} 'opening the white panel'
 if($state.diagnostics.moduleSha256 -ne $report.dllSha256){throw 'Loaded add-in hash mismatch.'}
 $report.officeVersion=$state.diagnostics.officeVersion
 Check-Panel $state 0xffffff 0xededed 'white'
 Set-Appearance @{grayPanel=$true}
 [void]$api.SyncSettings()
 $state=Wait-State {param($s) $s.diagnostics.barBackground -eq '#EDEBE9' -and @(Get-VisiblePane $s).Count -eq 1} 'switching to the gray panel'
 Check-Panel $state 0xedebe9 0xffffff 'gray'
 $firstActive=[long]$state.activeId
 Press-Shortcut $state 0x27 @(0x11)
 $state=Wait-State {param($s) $s.activeId -ne $firstActive} 'Ctrl+Right'
 $report.checks+=@{name='next-custom-chord'}
 Press-Shortcut $state 0x25 @(0x11,0x10)
 $state=Wait-State {param($s) $s.activeId -eq $firstActive} 'Ctrl+Shift+Left'
 $report.checks+=@{name='previous-custom-chord'}
 Press-Shortcut $state 0x76 @(0x11,0x12,0x10)
 $state=Wait-State {param($s) !$s.visible} 'hiding with the legacy shortcut'
 Press-Shortcut $state 0x76 @(0x11,0x12,0x10)
 [void](Wait-State {param($s) $s.visible} 'showing with the legacy shortcut')
 $report.checks+=@{name='legacy-toggle-chord'}
 if($HostName -eq 'Word'){
  Set-Appearance @{themeMode=0;barStyle=1}
  [void]$api.SyncSettings()
  $state=Wait-State {param($s)
   $d=$s.diagnostics
   $d.themeMode -eq 0 -and @(Get-VisiblePane $s).Count -eq 1 -and
     $d.barBackground -eq $d.surroundBackground -and
     (!$d.dark -or $d.barBackground -notin @('#262626','#444444'))
  } 'matching the Word workspace fill'
  $report.checks+=@{name='word-workspace-color';color=$state.diagnostics.barBackground;dark=$state.diagnostics.dark}
  Set-Appearance @{themeMode=1}
  [void]$api.SyncSettings()
  [void](Wait-State {param($s) $s.diagnostics.themeMode -eq 1 -and $s.diagnostics.barBackground -eq '#F0F0F0' -and $s.diagnostics.surroundBackground -eq '#EDEBE9'} 'restoring explicit theme colors')
  $report.checks+=@{name='word-workspace-explicit-theme-fallback'}
 }
 $report.status='passed'
}catch{
 $report.status='failed';$report.error=$_.Exception.Message
}finally{
 try{
  if($owned -and !$owned.HasExited -and $collection -and $collection.Count -eq $expectedCount){
   if($second){$second.Saved=$true;$second.Close()}
   if($first){$first.Saved=$true;$first.Close()}
   if(!$owned.HasExited -and $collection.Count -eq 0){Invoke-OotOfficeQuit -Application $app -HostName $HostName -WordSaveChanges 0}
  }
 }catch{$report.cleanupError=$_.Exception.Message}
 try{Release-OotOfficeReferences -References @($api,$second,$first,$collection,$app)}catch{$report.cleanupError=$_.Exception.Message}
 if($owned){$report.processExited=Wait-OotOfficeProcessExit -ProcessId $report.pid -ProcessStartUtc ([datetime]$report.startUtc)}
 if($original){
  try{
   Set-Appearance @{themeMode=$original.themeMode;barStyle=$original.barStyle;grayPanel=$original.grayPanel;group=$original.group;tabWidth=$original.tabWidth;widthMode=$original.widthMode;shortcutNext=$original.shortcutNext;shortcutPrevious=$original.shortcutPrevious;shortcutToggle=$original.shortcutToggle}
   if($originalNative){[OpenOfficeTab.Desktop.Api]::Merge($script:DataRoot,'openOfficetab',($originalNative|ConvertTo-Json -Compress))}
   $report.preferencesRestored=$true
  }catch{$report.restoreError=$_.Exception.Message}
 }
 if($report.cleanupError -or $report.restoreError -or ($owned -and !$report.processExited)){$report.status='failed'}
 $report.finishedUtc=[DateTime]::UtcNow.ToString('o')
 $report|ConvertTo-Json -Depth 6|Set-Content -LiteralPath (Join-Path $artifacts "tab-customization-$Architecture-$HostName.json") -Encoding UTF8
}
if($report.status -ne 'passed'){throw ($report|ConvertTo-Json -Depth 6 -Compress)}
