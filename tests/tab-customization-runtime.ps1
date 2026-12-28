param(
 [ValidateSet('x86','x64')][string]$Architecture='x64',
 [ValidateSet('Word','Excel','PowerPoint')][string]$HostName='Word',
 [string]$OutputDirectory,
 [string]$CandidateDll,
 [ValidateSet('default','black')][string]$WordOfficeTheme='default'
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
using System.Collections.Generic;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Threading;
public static class OotTestShortcut {
 [StructLayout(LayoutKind.Sequential)] struct NativePoint { public int X,Y; }
 [StructLayout(LayoutKind.Sequential)] struct NativeRect { public int Left,Top,Right,Bottom; }
 delegate bool WindowVisitor(IntPtr window,IntPtr data);
 [DllImport("user32.dll")] static extern IntPtr GetForegroundWindow();
 [DllImport("user32.dll")] static extern IntPtr GetWindow(IntPtr window,uint command);
 [DllImport("user32.dll")] static extern IntPtr GetDlgItem(IntPtr dialog,int id);
 [DllImport("user32.dll")] static extern bool IsWindowEnabled(IntPtr window);
 [DllImport("user32.dll")] static extern int GetWindowLongW(IntPtr window,int index);
 [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr w,out int p);
 [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr w);
 [DllImport("user32.dll")] static extern bool BringWindowToTop(IntPtr w);
 [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr window,out NativeRect rect);
 [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr root,WindowVisitor visitor,IntPtr data);
 [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr window);
 [DllImport("user32.dll")] static extern uint GetDpiForWindow(IntPtr window);
 [DllImport("user32.dll")] static extern bool SetWindowPos(IntPtr window,IntPtr after,int x,int y,int width,int height,uint flags);
 [DllImport("user32.dll")] static extern bool AttachThreadInput(uint from,uint to,bool attach);
 [DllImport("user32.dll")] static extern IntPtr WindowFromPoint(NativePoint point);
 [DllImport("user32.dll")] static extern IntPtr GetAncestor(IntPtr hwnd,uint flags);
 [DllImport("user32.dll")] static extern IntPtr SetThreadDpiAwarenessContext(IntPtr value);
 [DllImport("user32.dll")] static extern bool GetCursorPos(out NativePoint point);
 [DllImport("user32.dll")] static extern bool SetCursorPos(int x,int y);
 [DllImport("user32.dll")] static extern void mouse_event(uint flags,uint x,uint y,uint data,UIntPtr extra);
 [DllImport("user32.dll")] static extern IntPtr GetDC(IntPtr window);
 [DllImport("user32.dll")] static extern int ReleaseDC(IntPtr window,IntPtr dc);
 [DllImport("gdi32.dll")] static extern uint GetPixel(IntPtr dc,int x,int y);
 [DllImport("gdi32.dll",SetLastError=true)] static extern bool BitBlt(IntPtr target,int x,int y,int width,int height,IntPtr source,int left,int top,uint flags);
 [DllImport("dwmapi.dll")] static extern int DwmFlush();
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr window,System.Text.StringBuilder name,int size);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern IntPtr SendMessageTimeout(IntPtr window,uint message,IntPtr wParam,string setting,uint flags,uint timeout,out UIntPtr result);
 [DllImport("kernel32.dll")] static extern uint GetCurrentThreadId();
 [DllImport("user32.dll")] static extern void keybd_event(byte vk,byte scan,uint flags,UIntPtr extra);
 public static void RefreshWindowsColors(){
  UIntPtr result;
  SendMessageTimeout(new IntPtr(0xffff),0x001a,IntPtr.Zero,"ImmersiveColorSet",2,100,out result);
 }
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
  if(GetForegroundWindow()!=window){
   var context=SetThreadDpiAwarenessContext(new IntPtr(-4));
   NativePoint old;
   bool restore=GetCursorPos(out old);
   try{
    SetWindowPos(window,new IntPtr(-1),0,0,0,0,0x13);
    NativeRect bounds;
    if(!GetWindowRect(window,out bounds))throw new InvalidOperationException("The Word fixture bounds are unavailable.");
    var point=new NativePoint{X=bounds.Right-(int)(40*GetDpiForWindow(window)/96),Y=(bounds.Top+bounds.Bottom)/2};
    if(GetAncestor(WindowFromPoint(point),2)!=window)throw new InvalidOperationException("The Office fixture is obscured.");
    SetCursorPos(point.X,point.Y);mouse_event(2,0,0,0,UIntPtr.Zero);mouse_event(4,0,0,0,UIntPtr.Zero);
   }finally{
    SetWindowPos(window,new IntPtr(-2),0,0,0,0,0x13);
    if(restore)SetCursorPos(old.X,old.Y);
    if(context!=IntPtr.Zero)SetThreadDpiAwarenessContext(context);
   }
   for(int attempt=0;attempt<20&&GetForegroundWindow()!=window;attempt++)Thread.Sleep(25);
  }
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
 public static long SearchDialog(long owner,int pid) {
  for(int attempt=0;attempt<40;attempt++){
   var dialog=GetForegroundWindow();
   int actualPid;
   if(GetWindowThreadProcessId(dialog,out actualPid)!=0&&actualPid==pid&&
      GetWindow(dialog,4)==new IntPtr(owner)&&GetDlgItem(dialog,101)!=IntPtr.Zero&&GetDlgItem(dialog,102)!=IntPtr.Zero){
    if(!IsWindowEnabled(new IntPtr(owner)) || (GetWindowLongW(dialog,-16)&0x00c00000)==0x00c00000)
     throw new InvalidOperationException("Tab search unexpectedly used a modal or titled window.");
    return dialog.ToInt64();
   }
   Thread.Sleep(50);
  }
  throw new InvalidOperationException("The fixture search dialog did not open.");
 }
 public static int Search(long handle,int pid,string query) {
  var dialog=new IntPtr(handle);
  int actualPid;
  if(GetForegroundWindow()!=dialog||GetWindowThreadProcessId(dialog,out actualPid)==0||actualPid!=pid)
   throw new InvalidOperationException("Search dialog ownership changed.");
  UIntPtr result;
  if(SendMessageTimeout(GetDlgItem(dialog,101),0x000c,IntPtr.Zero,query,2,1000,out result)==IntPtr.Zero||
     SendMessageTimeout(GetDlgItem(dialog,102),0x1004,IntPtr.Zero,null,2,1000,out result)==IntPtr.Zero)
   throw new InvalidOperationException("The native search controls did not respond.");
  return (int)result.ToUInt64();
 }
 public static int[] CheckColors(long handle,int pid,Rectangle area,int panel,int selected,string png) {
  Focus(handle,pid);
  foreach(int offset in new[]{area.Width/4,area.Width/2,area.Width*3/4}){
   var point=new NativePoint{X=area.Left+offset,Y=area.Top+area.Height/2};
   if(GetAncestor(WindowFromPoint(point),2)!=new IntPtr(handle))
    throw new InvalidOperationException("The Office preview sample is obscured.");
  }
  using(var bitmap=new Bitmap(area.Width,area.Height))
  using(var graphics=Graphics.FromImage(bitmap)) {
   int panelCount=0,selectedCount=0;
   for(int attempt=0;attempt<5;attempt++){
    if(GetForegroundWindow()!=new IntPtr(handle))throw new InvalidOperationException("The Office preview lost foreground before capture.");
    DwmFlush();
    if(attempt==0)graphics.CopyFromScreen(area.Location,Point.Empty,area.Size);
    else {
     var screen=GetDC(IntPtr.Zero);
     if(screen==IntPtr.Zero)throw new InvalidOperationException("Could not read the interactive screen.");
     try {
      var target=graphics.GetHdc();
      try {
       const uint sourceCopyWithLayers=0x40cc0020;
       if(!BitBlt(target,0,0,area.Width,area.Height,screen,area.Left,area.Top,sourceCopyWithLayers))
        throw new System.ComponentModel.Win32Exception(Marshal.GetLastWin32Error());
      }finally{graphics.ReleaseHdc(target);}
     }finally{ReleaseDC(IntPtr.Zero,screen);}
    }
    panelCount=0;selectedCount=0;
    for(int y=0;y<bitmap.Height;y++)for(int x=0;x<bitmap.Width;x++){
     int color=bitmap.GetPixel(x,y).ToArgb()&0xFFFFFF;
     if(color==panel)panelCount++;
     if(color==selected)selectedCount++;
    }
    if(panelCount>=40&&selectedCount>=40)break;
    Thread.Sleep(180);
   }
   bitmap.Save(png,ImageFormat.Png);
   return new[]{panelCount,selectedCount};
  }
 }
 static bool IsTab(IntPtr root,int x,int y) {
  var hit=WindowFromPoint(new NativePoint{X=x,Y=y});
  var name=new System.Text.StringBuilder(64);
  return GetAncestor(hit,2)==root&&GetClassName(hit,name,name.Capacity)>0&&name.ToString()=="openOfficetab.Tabs";
 }
 static uint TabFill(IntPtr root) {
  IntPtr tab=IntPtr.Zero;
  EnumChildWindows(root,(child,data)=>{
   if(!IsWindowVisible(child))return true;
   var name=new System.Text.StringBuilder(64);
   if(GetClassName(child,name,name.Capacity)>0&&name.ToString()=="openOfficetab.Tabs"){tab=child;return false;}
   return true;
  },IntPtr.Zero);
  NativeRect bounds;
  if(tab==IntPtr.Zero||!GetWindowRect(tab,out bounds))return 0xffffffff;
  int scale=(int)GetDpiForWindow(root);
  if(bounds.Right-bounds.Left<4*scale)return 0xffffffff;
  var spot=new NativePoint{X=bounds.Right-110*scale/96,Y=(bounds.Top+bounds.Bottom)/2};
  if(WindowFromPoint(spot)!=tab)return 0xffffffff;
  IntPtr dc=GetDC(IntPtr.Zero);
  if(dc==IntPtr.Zero)return 0xffffffff;
  try{return GetPixel(dc,spot.X,spot.Y);}
  finally{ReleaseDC(IntPtr.Zero,dc);}
 }
 public static uint[] WorkspacePixels(long handle,int pid) {
  Focus(handle,pid);
  IntPtr root=new IntPtr(handle),workspace=IntPtr.Zero;
  EnumChildWindows(root,(child,data)=>{
   if(!IsWindowVisible(child))return true;
   var name=new System.Text.StringBuilder(64);
   if(GetClassName(child,name,name.Capacity)>0&&name.ToString()=="_WwG"){workspace=child;return false;}
   return true;
  },IntPtr.Zero);
  var context=SetThreadDpiAwarenessContext(new IntPtr(-4));
  try {
   NativeRect bounds;
   if(workspace==IntPtr.Zero||!GetWindowRect(workspace,out bounds))return new uint[0];
   IntPtr dc=GetDC(IntPtr.Zero);
   if(dc==IntPtr.Zero)return new uint[0];
   try {
    var pixels=new List<uint>();
    int scale=(int)GetDpiForWindow(root);
    foreach(int y in new[]{42,63})foreach(int x in new[]{8,14}){
     var point=new NativePoint{X=bounds.Left+x*scale/96,Y=bounds.Top+y*scale/96};
     if(WindowFromPoint(point)==workspace){uint color=GetPixel(dc,point.X,point.Y);if(color!=0xffffffff)pixels.Add(color);}
    }
    return pixels.ToArray();
   }finally{ReleaseDC(IntPtr.Zero,dc);}
  }finally{if(context!=IntPtr.Zero)SetThreadDpiAwarenessContext(context);}
 }
 public static long[][] TraceTabClick(int pid,long[] roots,int clickX,int clickY) {
  var initial=new IntPtr(roots[0]);
  Focus(roots[0],pid);
  var context=SetThreadDpiAwarenessContext(new IntPtr(-4));
  var original=new NativePoint();
  bool restore=GetCursorPos(out original),down=false;
  var points=new List<long[]>();
  var stopwatch=Stopwatch.StartNew();
  try {
   if(GetForegroundWindow()!=initial||!IsTab(initial,clickX,clickY))throw new InvalidOperationException("The test tab is obscured.");
   for(int sample=0;sample<44;sample++){
    var foreground=GetForegroundWindow();
    for(int i=0;i<roots.Length;i++)if(foreground==new IntPtr(roots[i])){
     uint color=TabFill(foreground);
     if(color!=0xffffffff)points.Add(new[]{stopwatch.ElapsedMilliseconds,(long)i,(long)color,(long)sample});
     break;
    }
    if(sample==0){SetCursorPos(clickX,clickY);mouse_event(0x0002,0,0,0,UIntPtr.Zero);down=true;}
    if(sample==5){mouse_event(0x0004,0,0,0,UIntPtr.Zero);down=false;}
    Thread.Sleep(22);
   }
  }finally{
   if(down)mouse_event(0x0004,0,0,0,UIntPtr.Zero);
   NativePoint current;
   if(restore&&GetCursorPos(out current)&&current.X==clickX&&current.Y==clickY)SetCursorPos(original.X,original.Y);
   if(context!=IntPtr.Zero)SetThreadDpiAwarenessContext(context);
  }
  return points.ToArray();
 }
}
'@
function Wait-State([scriptblock]$Match,[string]$Stage){
 $deadline=[DateTime]::UtcNow.AddSeconds(12)
 do{
  try{$state=$api.GetState()|ConvertFrom-Json;if(& $Match $state){return $state}}catch{}
  Start-Sleep -Milliseconds 120
 }while([DateTime]::UtcNow -lt $deadline)
 if($state -and $HostName -eq 'Word' -and $Stage -match 'matching the Word'){
  $report.workspaceUnavailable=@{theme=(Get-ItemProperty -LiteralPath $officeThemeKey -ErrorAction SilentlyContinue).'UI Theme';mode=$state.diagnostics.themeMode;dark=$state.diagnostics.dark;bar=$state.diagnostics.barBackground;surround=$state.diagnostics.surroundBackground}
 }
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
function Format-Color([uint32]$Value){
 return ('#{0:X2}{1:X2}{2:X2}' -f ($Value -band 255),(($Value -shr 8) -band 255),(($Value -shr 16) -band 255))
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
function Check-WorkspaceSwitch($State,[string]$Name){
 $source=@($State.views|Where-Object id -eq $State.activeId)
 $target=@($State.views|Where-Object id -ne $State.activeId)
 if($source.Count -ne 1 -or $target.Count -ne 1 -or $source[0].groupId -ne $target[0].groupId){throw 'Could not identify two grouped Word fixtures.'}
 $panes=@($State.paneMetrics|Where-Object {$_.viewId -eq $source[0].id -and $_.width -ge 460 -and $_.height -ge 16})
 if($panes.Count -ne 1){throw 'The Word fixture tab bar is too narrow or unavailable for pixel tracing.'}
 $clickY=$panes[0].displayTop+[Math]::Floor($panes[0].height/2)
 $left=if($State.views[0].id -eq $target[0].id){55}else{175}
 $clickX=$panes[0].displayLeft+[Math]::Round($left*$panes[0].dpi/96)
 $trace=[OotTestShortcut]::TraceTabClick($owned.Id,[long[]]@($source[0].hwnd,$target[0].hwnd),$clickX,$clickY)
 $activate=Wait-State {param($s) $s.activeId -eq $target[0].id} 'clicking the other document tab'
 $record=@(foreach($reading in $trace){
  $color=[long]$reading[2]
  @{milliseconds=$reading[0];targetActive=$reading[1] -eq 1;sample=$reading[3];color=(Format-Color $color)}
 })
 $colors=@($record|ForEach-Object color|Sort-Object -Unique)
 $report.checks+=@{name=$Name;before=$State.diagnostics.barBackground;after=$activate.diagnostics.barBackground;colors=$colors;samples=$record}
 if(@($record|Where-Object {$_.sample -ge 1 -and $_.sample -le 5}).Count -lt 2 -or @($record|Where-Object targetActive).Count -lt 8){throw 'The click trace lacks visible pressed or switched frames.'}
 if($colors.Count -ne 1 -or $colors[0] -ne $State.diagnostics.barBackground -or $colors[0] -ne $activate.diagnostics.barBackground){throw 'Word tab strip visibly changed color during document activation.'}
}
$processName=@{Word='WINWORD';Excel='EXCEL';PowerPoint='POWERPNT'}[$HostName]
$artifacts=if($OutputDirectory){$OutputDirectory}else{Join-Path $root 'artifacts'}
New-Item -ItemType Directory -Path $artifacts -Force|Out-Null
$report=[ordered]@{host=$HostName;architecture=$Architecture;status='running';checks=@();startedUtc=[DateTime]::UtcNow.ToString('o')}
$officeThemeKey='HKCU:\Software\Microsoft\Office\16.0\Common'
$windowsThemeKey='HKCU:\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize'
$officeThemeBackup=$null
$windowsThemeBackup=$null
$app=$null;$collection=$null;$first=$null;$second=$null;$api=$null;$owned=$null;$original=$null;$expectedCount=0
try{
 if((Get-Process -Id $PID).SessionId -eq 0 -or (Get-Process WINWORD,EXCEL,POWERPNT -ErrorAction SilentlyContinue)){throw 'Office test requires an idle interactive desktop.'}
 if([OpenOfficeTab.Desktop.Api]::OfficeArchitecture() -ne $Architecture){throw 'Unexpected Office architecture.'}
 $dll=if($CandidateDll){(Resolve-Path -LiteralPath $CandidateDll).Path}else{Join-Path $root "dist/$Architecture/openOfficetab.dll"}
 $report.dllSha256=[OpenOfficeTab.Desktop.Api]::Hash($dll)
 $original=(Get-OotState).appearance
 $raw=[OpenOfficeTab.Desktop.Api]::Read($script:DataRoot)|ConvertFrom-Json
 $originalNative=@{
  visible=if($raw.openOfficetab.visible -eq '0'){'0'}else{'1'}
  customBarColor=if($raw.openOfficetab.customBarColor -eq '1'){'1'}else{'0'}
 }
 Set-Appearance @{themeMode=1;barStyle=0;grayPanel=$false;group=$true;tabWidth=120;widthMode=0;shortcutNext=295;shortcutPrevious=1317;shortcutToggle=7;shortcutSidebar=0;shortcutSearch=1354}
 [OpenOfficeTab.Desktop.Api]::Merge($script:DataRoot,'openOfficetab','{"visible":"1","customBarColor":"0"}')
 if($WordOfficeTheme -eq 'black'){
  if($Architecture -ne 'x86' -or $HostName -ne 'Word' -or !$root.StartsWith('C:\OOT-QA\runs\',[StringComparison]::OrdinalIgnoreCase)){throw 'The temporary Office theme override is limited to the fixed Word test guest.'}
  $beforeTheme=Get-ItemProperty -LiteralPath $officeThemeKey
  $officeThemeBackup=@{exists=($null -ne $beforeTheme.PSObject.Properties['UI Theme']);value=$beforeTheme.'UI Theme'}
  $beforeWindows=Get-ItemProperty -LiteralPath $windowsThemeKey
  $windowsThemeBackup=@{exists=($null -ne $beforeWindows.PSObject.Properties['AppsUseLightTheme']);value=$beforeWindows.AppsUseLightTheme}
  Set-ItemProperty -LiteralPath $windowsThemeKey -Name AppsUseLightTheme -Value 0 -Type DWord
  Set-ItemProperty -LiteralPath $officeThemeKey -Name 'UI Theme' -Value 6 -Type DWord
  [OotTestShortcut]::RefreshWindowsColors()
 }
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
 $source=$state.views|Where-Object id -eq $state.activeId
 $target=$state.views|Where-Object id -ne $state.activeId
 Press-Shortcut $state 0x4a @(0x11,0x10)
 $search=[OotTestShortcut]::SearchDialog([long]$source.hwnd,$owned.Id)
 try{
  if([OotTestShortcut]::Search($search,$owned.Id,'') -ne 2){throw 'The search dialog omitted an open tab.'}
  if([OotTestShortcut]::Search($search,$owned.Id,'openOfficeTab-no-matching-fixture') -ne 0){throw 'Search retained an unrelated tab.'}
 }finally{[OotTestShortcut]::Press($search,$owned.Id,0x1b)}
 $state=Wait-State {param($s) $s.activeId -eq $source.id} 'canceling tab search without switching'
 Press-Shortcut $state 0x4a @(0x11,0x10)
 $search=[OotTestShortcut]::SearchDialog([long]$source.hwnd,$owned.Id)
 $accepted=$false
 try{
  if([OotTestShortcut]::Search($search,$owned.Id,[string]$target.title) -ne 1){throw 'The fixture title did not resolve to a unique search result.'}
  [OotTestShortcut]::Press($search,$owned.Id,0x0d)
  $accepted=$true
 }finally{if(!$accepted){[OotTestShortcut]::Press($search,$owned.Id,0x1b)}}
 $state=Wait-State {param($s) $s.activeId -eq $target.id} 'switching to the search result'
 $report.checks+=@{name='tab-search-filter-cancel-and-activate'}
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
   $d.themeMode -eq 0 -and @(Get-VisiblePane $s).Count -eq 1 -and $d.barBackground -eq $d.surroundBackground
  } 'matching the Word workspace fill'
  Start-Sleep -Milliseconds 1000
  $state=$api.GetState()|ConvertFrom-Json
  $active=$state.views|Where-Object id -eq $state.activeId
  $pixels=[OotTestShortcut]::WorkspacePixels([long]$active.hwnd,$owned.Id)
  $baseColor=$state.diagnostics.barBackground
  $report.checks+=@{name='word-workspace-color';color=$baseColor;dark=$state.diagnostics.dark;officeTheme=(Get-ItemProperty -LiteralPath $officeThemeKey -ErrorAction SilentlyContinue).'UI Theme';pixels=@($pixels|ForEach-Object {Format-Color $_})}
  if($WordOfficeTheme -eq 'black'){
   if(!$state.diagnostics.dark -or $pixels.Count -ne 4){throw 'The guest did not expose the expected black Office workspace.'}
   $components=@([Convert]::ToInt32($baseColor.Substring(1,2),16),[Convert]::ToInt32($baseColor.Substring(3,2),16),[Convert]::ToInt32($baseColor.Substring(5,2),16))
   foreach($sample in $pixels){for($channel=0;$channel -lt 3;$channel++){
    if([Math]::Abs([int](($sample -shr (8*$channel)) -band 255)-$components[$channel]) -gt 5){throw 'The black Office workspace and sampled tab background do not match.'}
   }}
  }
  Check-WorkspaceSwitch $state 'word-blended-tab-click'
  Set-Appearance @{barStyle=0;grayPanel=$true}
  [void]$api.SyncSettings()
  $state=Wait-State {param($s) $s.diagnostics.barStyle -eq 0 -and $s.diagnostics.barBackground -eq $s.diagnostics.surroundBackground -and @(Get-VisiblePane $s).Count -eq 1} 'matching the Word gray panel'
  Check-WorkspaceSwitch $state 'word-gray-panel-tab-click'
  Set-Appearance @{themeMode=1;barStyle=1}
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
 if($officeThemeBackup){
  try{
   if($officeThemeBackup.exists){Set-ItemProperty -LiteralPath $officeThemeKey -Name 'UI Theme' -Value $officeThemeBackup.value -Type DWord}
   else{Remove-ItemProperty -LiteralPath $officeThemeKey -Name 'UI Theme' -ErrorAction SilentlyContinue}
   $restoredTheme=Get-ItemProperty -LiteralPath $officeThemeKey
   if(($null -ne $restoredTheme.PSObject.Properties['UI Theme']) -ne $officeThemeBackup.exists -or $restoredTheme.'UI Theme' -ne $officeThemeBackup.value){throw 'Guest Office theme restoration did not take effect.'}
   $report.officeThemeRestored=$true
  }catch{$report.restoreError=$_.Exception.Message}
 }
 if($windowsThemeBackup){
  try{
   if($windowsThemeBackup.exists){Set-ItemProperty -LiteralPath $windowsThemeKey -Name AppsUseLightTheme -Value $windowsThemeBackup.value -Type DWord}
   else{Remove-ItemProperty -LiteralPath $windowsThemeKey -Name AppsUseLightTheme -ErrorAction SilentlyContinue}
   [OotTestShortcut]::RefreshWindowsColors()
   $restoredWindows=Get-ItemProperty -LiteralPath $windowsThemeKey
   if(($null -ne $restoredWindows.PSObject.Properties['AppsUseLightTheme']) -ne $windowsThemeBackup.exists -or $restoredWindows.AppsUseLightTheme -ne $windowsThemeBackup.value){throw 'Guest Windows app theme restoration did not take effect.'}
   $report.windowsThemeRestored=$true
  }catch{$report.restoreError=$_.Exception.Message}
 }
 if($original){
  try{
   Set-Appearance @{themeMode=$original.themeMode;barStyle=$original.barStyle;grayPanel=$original.grayPanel;group=$original.group;tabWidth=$original.tabWidth;widthMode=$original.widthMode;shortcutNext=$original.shortcutNext;shortcutPrevious=$original.shortcutPrevious;shortcutToggle=$original.shortcutToggle;shortcutSidebar=$original.shortcutSidebar;shortcutSearch=$original.shortcutSearch}
   if($originalNative){[OpenOfficeTab.Desktop.Api]::Merge($script:DataRoot,'openOfficetab',($originalNative|ConvertTo-Json -Compress))}
   $report.preferencesRestored=$true
  }catch{$report.restoreError=$_.Exception.Message}
 }
 if($report.cleanupError -or $report.restoreError -or ($owned -and !$report.processExited)){$report.status='failed'}
 $report.finishedUtc=[DateTime]::UtcNow.ToString('o')
 $report|ConvertTo-Json -Depth 6|Set-Content -LiteralPath (Join-Path $artifacts "tab-customization-$Architecture-$HostName.json") -Encoding UTF8
}
if($report.status -ne 'passed'){throw ($report|ConvertTo-Json -Depth 6 -Compress)}
