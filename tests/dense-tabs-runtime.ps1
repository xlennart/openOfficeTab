param([ValidateSet('Word','Excel','PowerPoint')][string]$HostName='Word',[ValidateSet('x64','x86')][string]$Architecture='x64',[ValidateSet(16,40)][int]$DocumentCount=16,[switch]$DeferProcessExitCheck,[string]$ResultFile,[switch]$PhysicalInput)
$ErrorActionPreference='Stop'
$denseReportFile=$ResultFile
$root=Split-Path $PSScriptRoot -Parent
. (Join-Path $PSScriptRoot 'common.ps1')
. (Join-Path $root 'scripts/desktop-service.ps1') -Library
Add-Type @'
using System;using System.Runtime.InteropServices;
public static class DenseNative {
 [DllImport("user32.dll")]public static extern uint GetDpiForWindow(IntPtr h);
 [StructLayout(LayoutKind.Sequential)]struct Rect {public int L,T,R,B;}
 [StructLayout(LayoutKind.Sequential)]struct Point {public int X,Y;}
 [DllImport("user32.dll")]static extern bool GetWindowRect(IntPtr h,out Rect r);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)]static extern int GetClassName(IntPtr h,System.Text.StringBuilder s,int n);
 [DllImport("user32.dll")]static extern IntPtr GetParent(IntPtr h);
 delegate bool EnumProc(IntPtr h,IntPtr l);
 [DllImport("user32.dll")]static extern bool EnumChildWindows(IntPtr h,EnumProc f,IntPtr l);
 public static string OleTrees(long root){
  var output=new System.Text.StringBuilder();
  EnumChildWindows(new IntPtr(root),(h,l)=>{var name=new System.Text.StringBuilder(128);GetClassName(h,name,128);if(name.ToString()!="openOfficetab.Tabs")return true;
   output.AppendLine("CONTROL "+h.ToInt64());
   for(int n=0;h!=IntPtr.Zero&&n<12;n++,h=GetParent(h)){name.Clear();GetClassName(h,name,128);Rect r;GetWindowRect(h,out r);output.AppendLine(h.ToInt64()+" "+name+" height="+(r.B-r.T));}
   return true;},IntPtr.Zero);return output.ToString();
 }
 [DllImport("user32.dll")]static extern IntPtr SetThreadDpiAwarenessContext(IntPtr c);
 [DllImport("user32.dll")]static extern IntPtr GetAncestor(IntPtr h,uint flags);
 [DllImport("user32.dll")]static extern void SwitchToThisWindow(IntPtr h,bool alt);
 [DllImport("user32.dll")]static extern IntPtr GetForegroundWindow();
 [DllImport("user32.dll")]static extern uint GetWindowThreadProcessId(IntPtr h,out uint pid);
 static string Identity(IntPtr h){uint pid;GetWindowThreadProcessId(h,out pid);var c=new System.Text.StringBuilder(128);GetClassName(h,c,128);return h.ToInt64()+"/"+c+"/pid="+pid;}
 [DllImport("user32.dll")]static extern IntPtr WindowFromPoint(Point p);
 [DllImport("user32.dll")]static extern bool SetCursorPos(int x,int y);
 [DllImport("user32.dll")]static extern void mouse_event(uint flags,uint x,uint y,uint data,UIntPtr extra);
 public static void ClickOwnedTab(long control,long root,int x,int y){
  var h=new IntPtr(control);var window=new IntPtr(root);if(GetAncestor(h,2)!=window)throw new Exception("Stale owned tab window");
  var old=SetThreadDpiAwarenessContext(new IntPtr(-4));
  try {SwitchToThisWindow(window,false);SetForegroundWindow(window);System.Threading.Thread.Sleep(200);SetWindowPos(window,new IntPtr(-1),0,0,0,0,0x13);Rect frame;
   if(!GetWindowRect(window,out frame))throw new Exception("Frame bounds unavailable");
   var caption=new Point{X=(frame.L+frame.R)/2,Y=frame.T+(int)(12*GetDpiForWindow(window)/96)};
   if(GetAncestor(WindowFromPoint(caption),2)==window){SetCursorPos(caption.X,caption.Y);mouse_event(2,0,0,0,UIntPtr.Zero);mouse_event(4,0,0,0,UIntPtr.Zero);System.Threading.Thread.Sleep(150);}
   Rect r;if(!GetWindowRect(h,out r))throw new Exception("Tab bounds unavailable");
   var p=new Point{X=r.L+x,Y=r.T+y};if(GetAncestor(WindowFromPoint(p),2)!=window)throw new Exception("Tab occluded; input withheld; expected="+root+" actual="+Identity(GetAncestor(WindowFromPoint(p),2))+" foreground="+Identity(GetForegroundWindow())+" point="+p.X+","+p.Y);
   SetCursorPos(p.X,p.Y);mouse_event(2,0,0,0,UIntPtr.Zero);mouse_event(4,0,0,0,UIntPtr.Zero);
  }finally{SetWindowPos(window,new IntPtr(-2),0,0,0,0,0x13);if(old!=IntPtr.Zero)SetThreadDpiAwarenessContext(old);}
 }
 [DllImport("user32.dll")]public static extern bool SetWindowPos(IntPtr h,IntPtr after,int x,int y,int w,int height,uint flags);
 [DllImport("user32.dll")]public static extern bool SetForegroundWindow(IntPtr h);
 [DllImport("user32.dll")]static extern bool ShowWindow(IntPtr h,int command);
 [DllImport("user32.dll")]static extern bool IsIconic(IntPtr h);
 public static void RestoreOwned(long root,int pid){var h=new IntPtr(root);uint actual;GetWindowThreadProcessId(h,out actual);if(actual!=pid)throw new Exception("Stale fixture before restore");if(IsIconic(h))ShowWindow(h,9);}
 public static long FocusOwnedRoot(long target,long[] roots,int pid){
  var old=SetThreadDpiAwarenessContext(new IntPtr(-4));IntPtr window=new IntPtr(target),actual=window;
  try{
   var front=GetAncestor(GetForegroundWindow(),2);uint frontPid;GetWindowThreadProcessId(front,out frontPid);
   if(frontPid==pid&&Array.IndexOf(roots,front.ToInt64())>=0&&!IsIconic(front))return front.ToInt64();
   RestoreOwned(target,pid);SetWindowPos(window,new IntPtr(-1),0,0,0,0,0x13);Rect r;
   if(!GetWindowRect(window,out r))throw new Exception("Missing focus target bounds");
   var point=new Point{X=(r.L+r.R)/2,Y=r.T+(int)(12*GetDpiForWindow(window)/96)};
   actual=GetAncestor(WindowFromPoint(point),2);uint owner;GetWindowThreadProcessId(actual,out owner);
   if(owner!=pid||Array.IndexOf(roots,actual.ToInt64())<0)throw new Exception("Focus target occluded by a non-fixture window; input withheld");
   SetWindowPos(actual,new IntPtr(-1),0,0,0,0,0x13);GetWindowRect(actual,out r);
   point=new Point{X=(r.L+r.R)/2,Y=r.T+(int)(12*GetDpiForWindow(actual)/96)};
   if(GetAncestor(WindowFromPoint(point),2)!=actual)throw new Exception("Fresh fixture focus point is occluded; input withheld");
   SetCursorPos(point.X,point.Y);mouse_event(2,0,0,0,UIntPtr.Zero);mouse_event(4,0,0,0,UIntPtr.Zero);System.Threading.Thread.Sleep(250);
   if(GetAncestor(GetForegroundWindow(),2)!=actual)throw new Exception("Fixture foreground unavailable after bounded native input");
   return actual.ToInt64();
  }finally{SetWindowPos(window,new IntPtr(-2),0,0,0,0,0x13);if(actual!=window)SetWindowPos(actual,new IntPtr(-2),0,0,0,0,0x13);if(old!=IntPtr.Zero)SetThreadDpiAwarenessContext(old);}
 }
 public static void InvokeOwnedTab(long control,long root){
  var h=new IntPtr(control);if(GetAncestor(h,2)!=new IntPtr(root))throw new Exception("Stale owned message target");
  var old=SetThreadDpiAwarenessContext(new IntPtr(-4));
  try{Rect r;if(!GetClientRect(h,out r)||r.B-r.T<4)throw new Exception("Missing tab client bounds");
   // Populate native hit rectangles even when a background fixture is occluded.
   UIntPtr result; if(SendMessageTimeout(h,0xF,UIntPtr.Zero,IntPtr.Zero,2,5000,out result)==IntPtr.Zero)throw new Exception("Tab paint timed out");
   int x=Math.Min((r.R-r.L)/4,(r.B-r.T)*22/128),y=(r.B-r.T)*7/8;var point=new IntPtr((y<<16)|x);
   if(SendMessageTimeout(h,0x201,new UIntPtr(1),point,2,5000,out result)==IntPtr.Zero||SendMessageTimeout(h,0x202,UIntPtr.Zero,point,2,5000,out result)==IntPtr.Zero)throw new Exception("Owned tab input message timed out");
  }finally{if(old!=IntPtr.Zero)SetThreadDpiAwarenessContext(old);}
 }
 [DllImport("user32.dll")]static extern bool GetClientRect(IntPtr h,out Rect r);
 [DllImport("user32.dll")]static extern IntPtr SendMessageTimeout(IntPtr h,uint m,UIntPtr w,IntPtr l,uint flags,uint timeout,out UIntPtr result);
 [DllImport("user32.dll")]public static extern bool PostMessage(IntPtr h,uint m,IntPtr w,IntPtr l);
 [DllImport("user32.dll")]public static extern IntPtr SendMessage(IntPtr h,uint m,IntPtr w,IntPtr l);
}
'@
$job=[guid]::NewGuid().ToString('N');$folder=Join-Path $root ('artifacts/dense-runtime-'+$HostName+'-'+$job);New-Item -ItemType Directory $folder|Out-Null
$report=[ordered]@{jobId=$job;host=$HostName;architecture=$Architecture;status='running';startedUtc=[DateTime]::UtcNow.ToString('o');cases=@();evidenceDirectory=$folder}
function Report {$report|ConvertTo-Json -Depth 10|Set-Content (Join-Path $folder 'result.json') -Encoding UTF8;if($denseReportFile){$report|ConvertTo-Json -Depth 10|Set-Content $denseReportFile -Encoding UTF8}}
$app=$null;$docs=$null;$doc=$null;$addin=$null;$api=$null;$window=$null;$before=$null;$owned=$false;$process=$null
function Observe([int]$rows) {
 $until=[DateTime]::UtcNow.AddSeconds(15)
 do {
  $api.Refresh()|Out-Null;$state=$api.GetState()|ConvertFrom-Json
  $pane=$state.paneMetrics|Where-Object viewId -eq $state.activeId
  if($pane -and $pane.displayVisible -and $pane.matchesReservedRect -and [math]::Abs($pane.height*96/$pane.dpi-$rows*32) -le 1){return $state}
  Start-Sleep -Milliseconds 100
 }while([DateTime]::UtcNow -lt $until)
 if($state){$state|ConvertTo-Json -Depth 12|Set-Content (Join-Path $folder 'failed-state.json') -Encoding UTF8;foreach($v in $state.views){[DenseNative]::OleTrees([long]$v.hwnd)|Add-Content (Join-Path $folder 'failed-window-ancestry.txt')}}
 throw ('Expected '+$rows+' reserved rows, observed '+($pane|ConvertTo-Json -Compress))
}
try {
 Report
 if($env:CODEX_WINDOWS_SANDBOX_PACKAGE_FAMILY){throw 'Real desktop context required.'}
 if(Get-Process @{Word='WINWORD';Excel='EXCEL';PowerPoint='POWERPNT'}[$HostName] -ErrorAction SilentlyContinue){throw 'Existing host preserved.'}
 $before=(Get-OotState).appearance
 Invoke-OotDesktopAction appearance ('{"changes":{"group":true,"autoHide":false,"wrapTabs":true,"maxTabRows":4,"tabWidth":120,"widthMode":2}}'|ConvertFrom-Json)|Out-Null
 $app=New-Object -ComObject ($HostName+'.Application');$owned=$true
 if($HostName -ne 'PowerPoint'){$app.Visible=$true}
 $proc=@(Get-Process @{Word='WINWORD';Excel='EXCEL';PowerPoint='POWERPNT'}[$HostName]);if($proc.Count -ne 1){throw 'Ambiguous process identity.'}
 $process=$proc[0];$report.pid=$process.Id;$report.processStartUtc=$process.StartTime.ToUniversalTime().ToString('o');Report
 if($HostName -eq 'Word'){$docs=$app.Documents}elseif($HostName -eq 'Excel'){$docs=$app.Workbooks}else{$docs=$app.Presentations}
 $fixture=Join-Path $root ('tests/fixtures/'+@{Word='word-demo.docx';Excel='excel-demo.xlsx';PowerPoint='powerpoint-demo.pptx'}[$HostName])
 foreach($number in 1..$DocumentCount){
  $file=Join-Path $folder ('{0:D2}-demo{1}' -f $number,[IO.Path]::GetExtension($fixture));Copy-Item $fixture $file
  $doc=if($HostName -eq 'PowerPoint'){$docs.Open($file,0,0,-1)}else{$docs.Open($file)}
  Release-OotOfficeReferences @($doc) -Borrowed;$doc=$null;Start-Sleep -Milliseconds 60
 }
 $proc=@(Get-Process @{Word='WINWORD';Excel='EXCEL';PowerPoint='POWERPNT'}[$HostName]);if($proc.Count -ne 1){throw 'Ambiguous process identity.'}
 $process=$proc[0];$report.pid=$process.Id;$report.processStartUtc=$process.StartTime.ToUniversalTime().ToString('o')
 $addin=$app.COMAddIns.Item('openOfficetab.Connect');$api=$addin.Object
 $state=$api.GetState()|ConvertFrom-Json;if($state.version -ne '0.3.1-beta.2' -or $state.views.Count -ne $DocumentCount){throw 'Wrong version or document count.'}
 $dll=[OpenOfficeTab.Desktop.Api]::RegisteredDll($Architecture);if(-not([OpenOfficeTab.Desktop.Api]::ModulePaths($process.Id) -contains $dll)){throw 'Candidate module not loaded.'}
 $report.dllSha256=(Get-FileHash $dll).Hash;$report.officeVersion=$state.diagnostics.officeVersion
 $window=$app.ActiveWindow;if($HostName -eq 'PowerPoint'){$app.WindowState=1}elseif($HostName -eq 'Excel'){$app.WindowState=-4143;$window.WindowState=-4143}else{$window.WindowState=0}
 $view=$state.views|Where-Object id -eq $state.activeId;$hwnd=[IntPtr][long]$view.hwnd;$dpi=[DenseNative]::GetDpiForWindow($hwnd)
 $cases=if($DocumentCount -eq 40){@(@{width=700;rows=3},@{width=500;rows=4})}else{@(@{width=1000;rows=3},@{width=700;rows=4})}
 foreach($case in $cases){
  if($PhysicalInput){
   $focus=[DenseNative]::FocusOwnedRoot([long]$view.hwnd,[long[]]$state.views.hwnd,$process.Id)
   $report.foregroundEstablished=$true
  }else{
   # HWND-targeted messages do not require physical focus. Keep the strict
   # occlusion guard for actual mouse input, and verify this fixture's PID.
   [DenseNative]::RestoreOwned([long]$view.hwnd,$process.Id)
   $api.Activate([long]$view.id)|Out-Null;Start-Sleep -Milliseconds 200
   $focus=[long]$view.hwnd
   $report.foregroundEstablished=$false
  }
  $api.Refresh()|Out-Null;$state=$api.GetState()|ConvertFrom-Json
  $view=$state.views|Where-Object hwnd -eq $focus
  if(-not $view -or $state.activeId -ne $view.id){throw 'Fixture window and plugin selection disagree.'}
  $api.SetTabWidth(120,$(if($DocumentCount -eq 40){2}else{0}))|Out-Null
  $api.Activate([long]$view.id)|Out-Null;Start-Sleep -Milliseconds 200
  Release-OotOfficeReferences @($window) -Borrowed;$window=$null;$window=$app.ActiveWindow
  if($HostName -eq 'PowerPoint'){$app.WindowState=1;$app.Width=[single]($case.width*0.75);$app.Height=[single]525}
  else{$window.WindowState=$(if($HostName -eq 'Excel'){-4143}else{0});$window.Width=[single]($case.width*0.75);$window.Height=[single]525}
  [DenseNative]::RestoreOwned([long]$view.hwnd,$process.Id)
  Start-Sleep -Milliseconds 350
  $state=Observe $case.rows
  [DenseNative]::OleTrees([long]$view.hwnd)|Set-Content (Join-Path $folder ('window-ancestry-'+$case.rows+'.txt'))
  $state|ConvertTo-Json -Depth 12|Set-Content (Join-Path $folder ('rows-'+$case.rows+'.json')) -Encoding UTF8
  $report.cases+=@{rows=$case.rows;pane=($state.paneMetrics|Where-Object viewId -eq $state.activeId);tabCount=$state.tabCount};Report
 }
 $firstId=[long]$state.views[0].id;$api.Activate($firstId)|Out-Null;Start-Sleep -Milliseconds 350
 $state=Observe 4;$originalId=$state.activeId;$pane=$state.paneMetrics|Where-Object viewId -eq $originalId
 $active=$state.views|Where-Object id -eq $originalId
 $clickX=[int](22*$pane.dpi/96);$clickY=[int](112*$pane.dpi/96)
 if($PhysicalInput){[DenseNative]::ClickOwnedTab([long]$pane.controlHwnd,[long]$active.hwnd,$clickX,$clickY);$report.inputDriver='physical-mouse'}
 else{
  # Target only the already identified test tab HWND. Message delivery exercises
  # native hit testing but does not prove foreground or physical mouse input.
  [DenseNative]::InvokeOwnedTab([long]$pane.controlHwnd,[long]$active.hwnd)
  $report.inputDriver='synchronous-window-message';$report.physicalMouse='not-tested'
 }
 $until=[DateTime]::UtcNow.AddSeconds(5)
 do{Start-Sleep -Milliseconds 100;$clicked=$api.GetState()|ConvertFrom-Json}while($clicked.activeId -eq $originalId -and [DateTime]::UtcNow -lt $until)
 if($clicked.activeId -eq $originalId -or $clicked.views.id -notcontains $clicked.activeId){throw 'Final-row native click did not switch document.'}
 $api.SetViewWidth([long]$clicked.activeId,220)|Out-Null;Start-Sleep -Milliseconds 250
 $manual=$api.GetState()|ConvertFrom-Json;if(($manual.views|Where-Object id -eq $clicked.activeId).manualTabWidth -ne 220){throw 'Manual width was not retained.'}
 $report.finalRowSwitch=$true;$report.manualWidth=220;$report.documentCount=$DocumentCount
 $report.status='passed'
 }catch{
 $report.status='failed';$report.error=$_.Exception.Message;$report.stack=$_.ScriptStackTrace
 try{Add-Type -AssemblyName System.Drawing,System.Windows.Forms;$bounds=[Windows.Forms.Screen]::PrimaryScreen.Bounds;$bmp=[Drawing.Bitmap]::new($bounds.Width,$bounds.Height);$graphics=[Drawing.Graphics]::FromImage($bmp);try{$graphics.CopyFromScreen($bounds.Location,[Drawing.Point]::Empty,$bounds.Size);$bmp.Save((Join-Path $folder 'failed-desktop.png'))}finally{$graphics.Dispose();$bmp.Dispose()}}catch{}
 throw
}
finally {
 try {
  if($owned -and $null -ne $docs){
   $report.cleanupEntered=$true;$report.documentsBeforeQuit=$docs.Count;Report
   for($i=1;$i -le $docs.Count;$i++){$doc=$docs.Item($i);try{if([IO.Path]::GetDirectoryName($doc.FullName) -ine $folder -or -not $doc.Saved){throw 'Unknown/edited document preserved.'}}finally{Release-OotOfficeReferences @($doc) -Borrowed;$doc=$null}}
   for($i=$docs.Count;$i -ge 1;$i--){$doc=$docs.Item($i);try{$doc.Close()}finally{Release-OotOfficeReferences @($doc) -Borrowed;$doc=$null}}
   $report.documentsAfterClose=$docs.Count;$report.quitRequested=$true;Report
   try{Invoke-OotOfficeQuit -Application $app -HostName $HostName -WordSaveChanges -2}catch{if(-not $process.HasExited){throw}}
   $report.quitReturned=$true;Report
  }
 }finally{
  Release-OotOfficeReferences @($api,$addin,$doc,$docs,$window,$app);$api=$null;$addin=$null;$doc=$null;$docs=$null;$window=$null;$app=$null;[GC]::Collect();[GC]::WaitForPendingFinalizers()
  if($before){$changes=@{};foreach($key in 'group','autoHide','wrapTabs','maxTabRows','tabWidth','widthMode'){$changes[$key]=$before.$key};Invoke-OotDesktopAction appearance ([pscustomobject]@{changes=[pscustomobject]$changes})|Out-Null}
  if($process){$report.processExited=Wait-OotOfficeProcessExit -ProcessId $process.Id -ProcessStartUtc ([datetime]$report.processStartUtc) -TimeoutMilliseconds 15000;if(-not $report.processExited){if($DeferProcessExitCheck -and $report.status -eq 'passed'){$report.status='client_completed';$report.processExitDeferred=$true}else{$report.status='failed';$report.error='Office process did not exit.'}}}
  $report.endedUtc=[DateTime]::UtcNow.ToString('o');Report
 }
}
if($report.status -notin @('passed','client_completed')){throw 'Dense runtime did not pass.'}
$report|ConvertTo-Json -Depth 5
