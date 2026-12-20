param(
 [ValidateSet('x86','x64')][string]$Architecture='x64',
 [ValidateSet('Word','Excel','PowerPoint')][string]$HostName='Word',
 [string]$OutputDirectory,
 [switch]$ProbeWordWorkspace
)
$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'common.ps1')
$root=Split-Path $PSScriptRoot -Parent
$out=if($OutputDirectory){[IO.Path]::GetFullPath($OutputDirectory)}else{Join-Path $root 'artifacts'}
$fixtureDir=Join-Path $out ('sort-fixtures-'+[Guid]::NewGuid().ToString('N'))
$source=@{Word='word-demo.docx';Excel='excel-demo.xlsx';PowerPoint='powerpoint-demo.pptx'}[$HostName]
$processName=@{Word='WINWORD';Excel='EXCEL';PowerPoint='POWERPNT'}[$HostName]
$report=[ordered]@{status='running';stage='preflight';host=$HostName;architecture=$Architecture;processExited=$false;checks=@()}
function Report {
 $report|ConvertTo-Json -Depth 6|Set-Content -Encoding UTF8 -LiteralPath (Join-Path $out "sort-$Architecture-$HostName.json")
}
function Snapshot([scriptblock]$Check) {
 $deadline=[DateTime]::UtcNow.AddSeconds(8)
 do{
  $state=$api.GetState()|ConvertFrom-Json
  if(& $Check $state){return $state}
  Start-Sleep -Milliseconds 100
 }while([DateTime]::UtcNow -lt $deadline)
 throw ('Office did not reach expected state in '+$report.stage)
}
function Order($State,[int]$Group) {
 return (($State.views | Where-Object groupId -eq $Group | ForEach-Object {NumberFromTitle $_.title}) -join ',')
}
function NumberFromTitle([string]$Title) {if($Title -match '^Report-(\d+)(?=\.|:|$)'){$Matches[1]}}
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
using System.Threading;
public static class OotSortMenu {
 [StructLayout(LayoutKind.Sequential)] struct NativePoint { public int X,Y; }
 [StructLayout(LayoutKind.Sequential)] struct NativeRect { public int Left,Top,Right,Bottom; }
 delegate bool WindowVisitor(IntPtr window,IntPtr data);
 [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
 [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr w,out int p);
 [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr w);
 [DllImport("user32.dll")] static extern bool BringWindowToTop(IntPtr w);
 [DllImport("user32.dll")] static extern bool AttachThreadInput(uint from,uint to,bool attach);
 [DllImport("user32.dll")] static extern IntPtr WindowFromPoint(NativePoint point);
 [DllImport("user32.dll")] static extern IntPtr GetAncestor(IntPtr hwnd,uint flags);
 [DllImport("user32.dll")] static extern bool EnumThreadWindows(uint thread,WindowVisitor visitor,IntPtr data);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr w,System.Text.StringBuilder value,int limit);
 [DllImport("user32.dll")] static extern bool PostMessage(IntPtr w,uint message,IntPtr wp,IntPtr lp);
 [DllImport("user32.dll")] static extern IntPtr SendMessageTimeout(IntPtr w,uint message,IntPtr wp,IntPtr lp,uint flags,uint timeout,out UIntPtr result);
 [DllImport("user32.dll")] static extern uint GetMenuItemID(IntPtr menu,int index);
 [DllImport("user32.dll")] static extern int GetMenuItemCount(IntPtr menu);
 [DllImport("user32.dll")] static extern bool GetMenuItemRect(IntPtr w,IntPtr menu,uint index,out NativeRect rect);
 [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr w);
 [DllImport("user32.dll")] static extern bool SetCursorPos(int x,int y);
 [DllImport("user32.dll")] static extern bool GetCursorPos(out NativePoint point);
 [DllImport("user32.dll")] static extern uint GetDpiForWindow(IntPtr window);
 [DllImport("user32.dll")] static extern IntPtr SetThreadDpiAwarenessContext(IntPtr value);
 [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr window,out NativeRect rect);
 [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr root,WindowVisitor visitor,IntPtr data);
 [DllImport("user32.dll")] static extern IntPtr GetDC(IntPtr window);
 [DllImport("user32.dll")] static extern int ReleaseDC(IntPtr window,IntPtr dc);
 [DllImport("gdi32.dll")] static extern uint GetPixel(IntPtr dc,int x,int y);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr SendMessageTimeout(IntPtr window,uint message,IntPtr a,string b,uint flags,uint wait,out UIntPtr result);
 [DllImport("user32.dll")] static extern void mouse_event(uint flags,uint x,uint y,uint wheel,UIntPtr extra);
 [DllImport("kernel32.dll")] static extern uint GetCurrentThreadId();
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
 public static void RefreshColors(){
  UIntPtr unused;SendMessageTimeout(new IntPtr(0xffff),0x001a,IntPtr.Zero,"ImmersiveColorSet",2,150,out unused);
 }
 public static int[] DocumentViewport(long handle,int pid){
  Focus(handle,pid);
  var context=SetThreadDpiAwarenessContext(new IntPtr(-4));
  try {
   var root=new IntPtr(handle);NativeRect rootBox;
   if(!GetWindowRect(root,out rootBox))throw new InvalidOperationException("Cannot read Word root bounds.");
   NativeRect largest=new NativeRect();long best=0;
   EnumChildWindows(root,(w,data)=>{
    var cls=new System.Text.StringBuilder(32);NativeRect rect;
    if(IsWindowVisible(w)&&GetClassName(w,cls,32)>0&&cls.ToString()=="_WwG"&&GetWindowRect(w,out rect)){
     long area=(long)(rect.Right-rect.Left)*(rect.Bottom-rect.Top);if(area>best){best=area;largest=rect;}
    }
    return true;
   },IntPtr.Zero);
   if(best==0)throw new InvalidOperationException("Visible Word document viewport unavailable.");
   return new[]{largest.Left-rootBox.Left,largest.Right-largest.Left};
  }finally{if(context!=IntPtr.Zero)SetThreadDpiAwarenessContext(context);}
 }
 public static string[] SurfaceColors(long handle,long tabHandle,int pid){
  Focus(handle,pid);
  var context=SetThreadDpiAwarenessContext(new IntPtr(-4));
  IntPtr dc=IntPtr.Zero;
  try {
   var root=new IntPtr(handle);var tab=new IntPtr(tabHandle);NativeRect bounds;
   if(GetAncestor(tab,2)!=root||!IsWindowVisible(tab)||!GetWindowRect(tab,out bounds))throw new InvalidOperationException("Tab pane unavailable for sampling.");
   dc=GetDC(IntPtr.Zero);if(dc==IntPtr.Zero)throw new InvalidOperationException("Desktop pixel context unavailable.");
   var colors=new System.Collections.Generic.List<string>();
   foreach(int y in new[]{bounds.Top-5,(bounds.Top+bounds.Bottom)/2,bounds.Bottom+12}){
    for(int column=3;column<=5;column++){
     int x=bounds.Left+(bounds.Right-bounds.Left)*column/10;
     if(GetAncestor(WindowFromPoint(new NativePoint{X=x,Y=y}),2)!=root)throw new InvalidOperationException("Office sample is occluded.");
     uint value=GetPixel(dc,x,y);if(value==0xffffffff)throw new InvalidOperationException("Desktop sample failed.");
     colors.Add(String.Format("#{0:X2}{1:X2}{2:X2}",value&255,(value>>8)&255,(value>>16)&255));
    }
   }
   return colors.ToArray();
  }finally{
   if(dc!=IntPtr.Zero)ReleaseDC(IntPtr.Zero,dc);
   if(context!=IntPtr.Zero)SetThreadDpiAwarenessContext(context);
  }
 }
 public static void SortFromMenu(long handle,int pid,long controlHandle) {
  Focus(handle,pid);
  var root=new IntPtr(handle);var control=new IntPtr(controlHandle);
  int controlPid;
  uint thread=GetWindowThreadProcessId(control,out controlPid);
  if(thread==0||controlPid!=pid||GetAncestor(control,2)!=root)
   throw new InvalidOperationException("Tab control ownership changed.");
  IntPtr popup=IntPtr.Zero;NativePoint point=new NativePoint();
  var dpiContext=SetThreadDpiAwarenessContext(new IntPtr(-4));
  try {
   uint dpi=GetDpiForWindow(control);
   if(dpi==0||!PostMessage(control,0x0205,IntPtr.Zero,new IntPtr((int)(((12*dpi/96)<<16)|(24*dpi/96)))))
    throw new InvalidOperationException("Could not request the tab context menu.");
   var deadline=DateTime.UtcNow.AddSeconds(3);
   do {
    EnumThreadWindows(thread,(w,data)=>{
     var name=new System.Text.StringBuilder(32);
     if(!IsWindowVisible(w)||GetClassName(w,name,name.Capacity)==0||name.ToString()!="#32768")return true;
     popup=w;UIntPtr menuValue;
     if(SendMessageTimeout(w,0x01e1,IntPtr.Zero,IntPtr.Zero,2,250,out menuValue)==IntPtr.Zero)return true;
     var menu=new IntPtr(unchecked((long)menuValue.ToUInt64()));
     for(int i=0;i<GetMenuItemCount(menu);i++)if(GetMenuItemID(menu,i)==21){
      NativeRect rect;
      if(GetMenuItemRect(IntPtr.Zero,menu,(uint)i,out rect))
       point=new NativePoint{X=(rect.Left+rect.Right)/2,Y=(rect.Top+rect.Bottom)/2};
      break;
     }
     return point.X==0&&point.Y==0;
    },IntPtr.Zero);
    if(point.X!=0||point.Y!=0)break;
    Thread.Sleep(50);
   }while(DateTime.UtcNow<deadline);
   if(popup==IntPtr.Zero)throw new InvalidOperationException("The native tab menu did not open.");
   if(point.X==0&&point.Y==0)throw new InvalidOperationException("The native sort command has no menu bounds.");
   var foreground=GetForegroundWindow();
   if(WindowFromPoint(point)!=popup||(foreground!=root&&foreground!=popup))
    throw new InvalidOperationException("The verified sort menu item was obscured.");
   NativePoint original;bool restore=GetCursorPos(out original);
   if(!SetCursorPos(point.X,point.Y)||WindowFromPoint(point)!=popup)
    throw new InvalidOperationException("Could not reach the verified sort menu item.");
   try{
    mouse_event(0x0002,0,0,0,UIntPtr.Zero);mouse_event(0x0004,0,0,0,UIntPtr.Zero);
    for(int attempt=0;attempt<30&&IsWindowVisible(popup);attempt++)Thread.Sleep(30);
   }
   finally{NativePoint current;if(restore&&GetCursorPos(out current)&&current.X==point.X&&current.Y==point.Y)SetCursorPos(original.X,original.Y);}
  }finally{
   if(popup!=IntPtr.Zero&&IsWindowVisible(popup))PostMessage(popup,0x0100,new IntPtr(0x1b),IntPtr.Zero);
   if(dpiContext!=IntPtr.Zero)SetThreadDpiAwarenessContext(dpiContext);
  }
 }
}
'@
function Probe-Workspace($View) {
 if($Architecture -ne 'x86' -or $HostName -ne 'Word' -or !$root.StartsWith('C:\OOT-QA\runs\',[StringComparison]::OrdinalIgnoreCase)){throw 'Workspace probe is limited to the isolated x86 Word guest.'}
 $workspace=[ordered]@{navigation=@();surfaces=@()};$report.workspace=$workspace
 $window=$null;$panes=$null;$navigation=$null;$bars=$null;$bar=$null;$originalVisible=$null;$originalWidth=$null
 try{
  $window=$app.ActiveWindow;$panes=$app.TaskPanes;$navigation=$panes.Item(18);$originalVisible=[bool]$navigation.Visible
  foreach($visible in $false,$true,$false){
   $navigation.Visible=$visible;Start-Sleep -Milliseconds 450
   $geometry=[OotSortMenu]::DocumentViewport([long]$View.hwnd,$process.Id)
   $workspace.navigation+=@{visible=[bool]$navigation.Visible;left=$geometry[0];width=$geometry[1]}
   if(!$visible){continue}
   try{
    $bars=$app.CommandBars;$bar=$bars.Item('Navigation');$originalWidth=[int]$bar.Width
    if($originalWidth -le 0){throw 'Word did not expose a positive docked navigation width.'}
    foreach($width in $originalWidth,($originalWidth+90)){
     $bar.Width=$width;Start-Sleep -Milliseconds 450
     $geometry=[OotSortMenu]::DocumentViewport([long]$View.hwnd,$process.Id)
     $workspace.navigation+=@{visible=[bool]$navigation.Visible;commandBarWidth=[int]$bar.Width;left=$geometry[0];width=$geometry[1]}
    }
   }catch{$workspace.resizeError=$_.Exception.GetBaseException().Message}
  }
 }catch{$workspace.navigationError=$_.Exception.GetBaseException().Message}
 finally{
  try{
   if($bar -and $originalWidth -gt 0){$navigation.Visible=$true;$bar.Width=$originalWidth}
   if($null -ne $originalVisible){$navigation.Visible=$originalVisible}
  }catch{$workspace.navigationRestoreError=$_.Exception.GetBaseException().Message}
  finally{Release-OotOfficeReferences @($bar,$bars,$navigation,$panes,$window) -Borrowed}
 }
 $key='HKCU:\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize'
 $before=Get-ItemProperty -LiteralPath $key
 $hadValue=$null -ne $before.PSObject.Properties['EnableTransparency']
 $appearance=$api.GetDiagnostics()|ConvertFrom-Json
 try{
  if(!$api.SetAppearance([int]$appearance.accentPosition,1) -or !$api.SetBarColor('') -or !$api.SetThemeMode(0)){
   throw 'Could not select Follow Office with the default Blended tabs colors.'
  }
  foreach($setting in 1,0){
   Set-ItemProperty -LiteralPath $key -Name EnableTransparency -Value $setting -Type DWord
   [OotSortMenu]::RefreshColors();Start-Sleep -Milliseconds 850
   if((Get-ItemProperty -LiteralPath $key).EnableTransparency -ne $setting){throw 'Transparency setting did not persist.'}
   $state=Snapshot {param($s)
    $s.diagnostics.themeMode -eq 0 -and $s.diagnostics.barStyle -eq 1 -and !$s.diagnostics.customBarColor
   }
   if($state.activeId -ne $View.id){throw 'The test Office document is no longer active.'}
   $livePane=$state.paneMetrics|Where-Object viewId -eq $View.id
   $pixels=[OotSortMenu]::SurfaceColors([long]$View.hwnd,[long]$livePane.controlHwnd,$process.Id)
   $resolved=($api.GetDiagnostics()|ConvertFrom-Json)
   $workspace.surfaces+=@{transparency=$setting;dark=$resolved.dark;resolvedBar=$resolved.barBackground;resolvedSurround=$resolved.surroundBackground;ribbon=@($pixels[0..2]);tabs=@($pixels[3..5]);document=@($pixels[6..8])}
  }
 }catch{$workspace.surfaceError=$_.Exception.GetBaseException().Message}
 finally{
  if($hadValue){Set-ItemProperty -LiteralPath $key -Name EnableTransparency -Value $before.EnableTransparency -Type DWord}
  else{Remove-ItemProperty -LiteralPath $key -Name EnableTransparency}
  [OotSortMenu]::RefreshColors()
  $after=Get-ItemProperty -LiteralPath $key
  $workspace.transparencyRestored=($after.EnableTransparency -eq $before.EnableTransparency)
  $restoredAppearance=$api.SetAppearance([int]$appearance.accentPosition,[int]$appearance.barStyle)
  $restoredColor=$api.SetBarColor($(if($appearance.customBarColor){[string]$appearance.barColor}else{''}))
  $restoredTheme=$api.SetThemeMode([int]$appearance.themeMode)
  $workspace.appearanceRestored=($restoredAppearance -and $restoredColor -and $restoredTheme)
 }
}
$app=$null;$collection=$null;$api=$null;$addin=$null;$addins=$null;$process=$null;$windows=$null;$protectedViews=$null
$opened=@();$paths=@();$completed=$false
try{
 New-Item -ItemType Directory -Force -Path $out|Out-Null
 Report
 if((Get-Process -Id $PID).SessionId -eq 0 -or @(Get-Process $processName -ErrorAction SilentlyContinue).Count){throw 'Test host is busy or noninteractive.'}
 $expectedDll=(Get-FileHash (Join-Path $root "dist/$Architecture/openOfficetab.dll")).Hash
 $report.dllSha256=$expectedDll
 $template=Join-Path $PSScriptRoot ('fixtures/'+$source)
 $fixtureHash=(Get-FileHash -LiteralPath $template).Hash
 New-Item -ItemType Directory -Path $fixtureDir|Out-Null
 foreach($number in 1,10,2,90,80){
  $path=Join-Path $fixtureDir ('Report-'+$number+[IO.Path]::GetExtension($source))
  Copy-Item -LiteralPath $template -Destination $path
  $paths+=,$path
 }
 $report.stage='starting-office';Report
 $started=[DateTime]::UtcNow
 $app=New-Object -ComObject ($HostName+'.Application')
 $processes=@(Get-Process $processName -ErrorAction Stop)
 if($processes.Count -ne 1 -or $processes[0].StartTime.ToUniversalTime() -lt $started.AddSeconds(-1)){throw 'Could not prove the test Office process identity.'}
 $process=$processes[0];$report.pid=$process.Id;$report.startUtc=$process.StartTime.ToUniversalTime().ToString('o')
 if($HostName -eq 'Word'){$collection=$app.Documents}elseif($HostName -eq 'Excel'){$collection=$app.Workbooks}else{$collection=$app.Presentations}
 if($collection.Count){throw 'Unexpected existing Office documents.'}
 if($HostName -ne 'PowerPoint'){$app.Visible=$true}
 foreach($path in $paths){
  $report.stage='opening '+[IO.Path]::GetFileName($path);Report
  switch($HostName){
   'Word' {$document=$collection.Open($path,$false,$true)}
   'Excel' {$document=$collection.Open($path,0,$true)}
   'PowerPoint' {$document=$collection.Open($path,-1,0,-1)}
  }
  $opened+=,$document
 }
 $report.stage='loading-candidate';Report
 $addins=$app.COMAddIns;$addin=$addins.Item('openOfficetab.Connect');$api=$addin.Object
 if(!$api){throw 'No openOfficeTab runtime API.'}
 [void]$api.Refresh()
 $state=Snapshot {param($s) $s.views.Count -eq 5}
 $report.officeVersion=$state.diagnostics.officeVersion
 $report.version=$state.version
 if($state.diagnostics.moduleSha256 -ne $expectedDll -or $state.diagnostics.architecture -ne $Architecture){throw 'Loaded Office module differs from the intended candidate.'}
 $primary=@($state.views|Where-Object {(NumberFromTitle $_.title) -eq '1'})[0].groupId
 $n90=($state.views|Where-Object {(NumberFromTitle $_.title) -eq '90'}).id
 $n80=($state.views|Where-Object {(NumberFromTitle $_.title) -eq '80'}).id
 $activeId=($state.views|Where-Object {(NumberFromTitle $_.title) -eq '2'}).id
 if(!$primary -or !$n90 -or !$n80 -or !$activeId){throw 'Could not identify the numbered fixtures.'}
 $report.stage='forming-separate-groups';Report
 [void]$api.NewTabGroup($n90)
 $state=Snapshot {param($s) ($s.views|Where-Object id -eq $n90).groupId -ne $primary}
 $secondary=($state.views|Where-Object id -eq $n90).groupId
 [void]$api.MoveToGroup($n80,$secondary)
 [void]$api.Activate($activeId)
 $state=Snapshot {param($s) $s.activeId -eq $activeId -and (Order $s $primary) -eq '1,10,2' -and (Order $s $secondary) -eq '90,80' -and @($s.paneMetrics|Where-Object {$_.viewId -eq $activeId -and $_.displayVisible}).Count -eq 1}
 $view=$state.views|Where-Object id -eq $activeId
 $pane=$state.paneMetrics|Where-Object viewId -eq $activeId
 $report.stage='activating-native-sort-menu';Report
 [OotSortMenu]::SortFromMenu([long]$view.hwnd,$process.Id,[long]$pane.controlHwnd)
 $report.stage='checking-menu-result';Report
 $state=Snapshot {param($s) $s.activeId -eq $activeId -and (Order $s $primary) -eq '1,2,10' -and (Order $s $secondary) -eq '90,80'}
 $report.checks=@('numeric-suffix-order','current-document-retained','other-group-untouched')
 $completed=$true
 if($ProbeWordWorkspace){
  $report.stage='probing-word-workspace';Report
  try{Probe-Workspace $view}catch{$report.workspaceError=$_.Exception.GetBaseException().Message}
 }
}catch{$report.error=$_.Exception.GetBaseException().Message}
finally{
 try{
  if($process -and !$process.HasExited -and $collection){
   if(@(Get-Process $processName -ErrorAction SilentlyContinue).Count -ne 1 -or $collection.Count -ne $opened.Count){throw 'Process or document count changed; Office preserved.'}
   $windows=$app.Windows;$protectedViews=$app.ProtectedViewWindows
   if($windows.Count -ne $opened.Count -or $protectedViews.Count){throw 'Office window count changed; Office preserved.'}
   for($index=1;$index -le $collection.Count;$index++){
    $document=$collection.Item($index)
    try{
     if($document.FullName -notin $paths -or (Get-FileHash -LiteralPath $document.FullName).Hash -ne $fixtureHash){throw 'Unexpected document; Office preserved.'}
    }finally{Release-OotOfficeReferences @($document) -Borrowed}
   }
   foreach($document in $opened){
    if(!$document.Saved){throw 'An owned fixture was edited; Office preserved.'}
    $document.Close()
   }
   if(!$process.HasExited -and $collection.Count -eq 0){Invoke-OotOfficeQuit -Application $app -HostName $HostName}
  }
 }catch{$report.cleanupError=$_.Exception.GetBaseException().Message}
 Release-OotOfficeReferences (@($protectedViews,$windows,$api,$addin,$addins)+$opened+@($collection,$app))
 if($process){$report.processExited=Wait-OotOfficeProcessExit -ProcessId $process.Id -ProcessStartUtc ([datetime]$report.startUtc)}
 if($report.processExited -and $completed){foreach($path in $paths){Remove-Item -LiteralPath $path};Remove-Item -LiteralPath $fixtureDir}
 if($completed -and $report.processExited -and !$report.cleanupError){$report.status='passed';$report.stage='complete'}else{$report.status='failed'}
 Report
}
if($report.status -ne 'passed'){throw ($report|ConvertTo-Json -Compress)}
