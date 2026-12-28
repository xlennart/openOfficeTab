param([ValidateSet('Preflight','Probe','Run','Cleanup','RecoverFixtures','Inspect')][string]$Action='Preflight',[Parameter(Mandatory)][string]$JobDirectory,[string]$OperationId)
$ErrorActionPreference='Stop'
if($OperationId -and $OperationId -notmatch '^[a-f0-9]{32}$'){throw 'Invalid operation identity.'}
$jobDirectory=[IO.Path]::GetFullPath($JobDirectory)
if([IO.Path]::GetDirectoryName($jobDirectory) -ne 'C:\OOT-QA\runs' -or [IO.Path]::GetFileName($jobDirectory) -notmatch '^[A-Za-z0-9][A-Za-z0-9._-]{0,95}$'){throw 'Invalid guest job directory.'}
$request=Get-Content (Join-Path $jobDirectory 'request.json') -Raw|ConvertFrom-Json
$jobId=[IO.Path]::GetFileName($jobDirectory);$root=Join-Path $jobDirectory 'package'
if($request.schema -ne 1 -or $request.jobId -ne $jobId){throw 'Request identity mismatch.'}
if($request.suite -and $request.suite -notin @('focused','full','mixed-office','group-sort','word-appearance')){throw 'Unknown validation suite.'}
if($request.officeFocusWaitSeconds -and $request.officeFocusWaitSeconds -notin (1..120)){throw 'Invalid Office focus wait.'}
Add-Type @'
using System;using System.Text;using System.Collections.Generic;using System.Runtime.InteropServices;
public static class OfficeVmDesktop {
 [DllImport("kernel32.dll")] public static extern uint SetThreadExecutionState(uint flags);
 [DllImport("user32.dll")] static extern IntPtr OpenInputDesktop(uint f,bool i,uint a);
 [DllImport("user32.dll")] static extern bool CloseDesktop(IntPtr d);
 [DllImport("user32.dll")] static extern bool GetUserObjectInformation(IntPtr o,int i,StringBuilder b,int n,out int r);
 [DllImport("user32.dll")] public static extern uint GetDpiForSystem();
 [DllImport("user32.dll")] public static extern int GetSystemMetrics(int index);
 public static bool Unlocked(){var d=OpenInputDesktop(0,false,1);if(d==IntPtr.Zero)return false;try{var b=new StringBuilder(256);int n;return GetUserObjectInformation(d,2,b,512,out n)&&b.ToString()=="Default";}finally{CloseDesktop(d);}}
 delegate bool Callback(IntPtr w,IntPtr p);
 struct Rect{public int L,T,R,B;}
 [DllImport("user32.dll")] static extern bool EnumWindows(Callback c,IntPtr p);
 [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr w,out uint p);
 [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr w);
 [DllImport("user32.dll")] static extern bool GetWindowRect(IntPtr w,out Rect r);
 [DllImport("user32.dll")] static extern bool PostMessage(IntPtr w,uint m,IntPtr a,IntPtr b);
 [DllImport("user32.dll",CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr w,StringBuilder b,int n);
 public static long[] CenterWindows(int pid){var found=new List<long>();EnumWindows((w,p)=>{uint owner;GetWindowThreadProcessId(w,out owner);Rect r;var b=new StringBuilder(256);GetWindowText(w,b,256);if(owner==pid&&IsWindowVisible(w)&&GetWindowRect(w,out r)&&r.R-r.L>=400&&r.B-r.T>=400&&b.ToString().IndexOf("openOfficeTab",StringComparison.OrdinalIgnoreCase)>=0)found.Add(w.ToInt64());return true;},IntPtr.Zero);return found.ToArray();}
 public static bool Close(long w,int pid){uint owner;GetWindowThreadProcessId(new IntPtr(w),out owner);return owner==pid&&PostMessage(new IntPtr(w),0x10,IntPtr.Zero,IntPtr.Zero);}
}
'@
function Preflight {
 return @{jobId=$jobId;operationId=$OperationId;status='complete';utc=[DateTime]::UtcNow.ToString('o');unlocked=[OfficeVmDesktop]::Unlocked();session=(Get-Process -Id $PID).SessionId;dpi=[OfficeVmDesktop]::GetDpiForSystem();officeCount=@(Get-Process WINWORD,EXCEL,POWERPNT -ErrorAction SilentlyContinue).Count;centerCount=@(Get-Process openOfficetab.Center -ErrorAction SilentlyContinue).Count;sleepPolicy=(& powercfg /query SCHEME_CURRENT SUB_SLEEP STANDBYIDLE|Out-String)}
}
if($Action -eq 'Preflight'){Preflight|ConvertTo-Json -Depth 6|Set-Content (Join-Path $jobDirectory 'preflight.json') -Encoding UTF8;return}
if($Action -eq 'Inspect'){
 Add-Type -AssemblyName UIAutomationClient,UIAutomationTypes
 $windows=@()
 foreach($process in @(Get-Process WINWORD,EXCEL,POWERPNT -ErrorAction SilentlyContinue)){
  $condition=[Windows.Automation.PropertyCondition]::new([Windows.Automation.AutomationElement]::ProcessIdProperty,$process.Id)
  foreach($window in [Windows.Automation.AutomationElement]::RootElement.FindAll([Windows.Automation.TreeScope]::Children,$condition)){
   $buttons=@();foreach($button in $window.FindAll([Windows.Automation.TreeScope]::Descendants,[Windows.Automation.PropertyCondition]::new([Windows.Automation.AutomationElement]::ControlTypeProperty,[Windows.Automation.ControlType]::Button))){
    if($button.Current.Name -match '取消|Cancel|不保存|保存'){$buttons+=@{name=$button.Current.Name;hwnd=$button.Current.NativeWindowHandle;patterns=@($button.GetSupportedPatterns()|ForEach-Object Id)}}
   }
   $windows+=@{pid=$process.Id;startUtc=$process.StartTime.ToUniversalTime().ToString('o');title=$window.Current.Name;hwnd=$window.Current.NativeWindowHandle;class=$window.Current.ClassName;buttons=$buttons}
  }
 }
 @{jobId=$jobId;operationId=$OperationId;status='passed';unlocked=[OfficeVmDesktop]::Unlocked();windows=$windows}|ConvertTo-Json -Depth 7|Set-Content (Join-Path $jobDirectory 'inspection.json') -Encoding UTF8;return
}
if($Action -eq 'Cleanup'){
 $cleanup=@{jobId=$jobId;operationId=$OperationId;status='blocked';utc=[DateTime]::UtcNow.ToString('o')}
 try{
  $ready=Preflight;if($ready.officeCount -or $ready.centerCount){throw 'Application still running; cleanup stopped.'}
  $state=Get-Content (Join-Path $jobDirectory 'result.json') -Raw|ConvertFrom-Json
  if($state.jobId -ne $jobId -or $state.status -eq 'running'){throw 'Job is not complete.'}
  $resolved=(Resolve-Path -LiteralPath $jobDirectory).Path
  if($resolved -ne $jobDirectory -or ((Get-Item $resolved).Attributes -band [IO.FileAttributes]::ReparsePoint)){throw 'Cleanup root mismatch.'}
  if(@(Get-ChildItem $resolved -Force -Recurse|Where-Object {$_.Attributes -band [IO.FileAttributes]::ReparsePoint}).Count){throw 'Cleanup contains links.'}
  Remove-Item -LiteralPath $resolved -Recurse -Force;$cleanup.status='passed'
 }catch{$cleanup.error=$_.Exception.Message}
 $cleanup|ConvertTo-Json|Set-Content ('C:\OOT-QA\cleanup-'+$jobId+'.json') -Encoding UTF8;return
}
$report=@{jobId=$jobId;version=$request.version;status='running';startedUtc=[DateTime]::UtcNow.ToString('o');executorPid=$PID;executorStartUtc=(Get-Process -Id $PID).StartTime.ToUniversalTime().ToString('o');stages=@()}
function Write-Report([string]$name,$value=$report){
 $value.operationId=$OperationId
 # The host may be copying the previous report. Never truncate that file;
 # atomically replace it, allowing a bounded wait for a non-delete-sharing reader.
 $target=Join-Path $jobDirectory $name;$temporary=$target+'.'+$PID+'.tmp'
 $text=$value|ConvertTo-Json -Depth 12
 [IO.File]::WriteAllText($temporary,$text,[Text.UTF8Encoding]::new($true))
 for($attempt=0;$attempt -lt 20;$attempt++){
  try{if(Test-Path -LiteralPath $target){[IO.File]::Replace($temporary,$target,[Management.Automation.Language.NullString]::Value)}else{[IO.File]::Move($temporary,$target)};return}
  catch [IO.IOException]{if($attempt -eq 19){throw};Start-Sleep -Milliseconds 200}
 }
}
function Report {
 $report.heartbeatUtc=[DateTime]::UtcNow.ToString('o')
 Write-Report 'result.json'
}
function Write-EvidenceIndex([string]$name,$inputs){
 $files=@(foreach($file in $inputs){
  @{path=$file.FullName.Substring($jobDirectory.Length+1).Replace('\','/');length=$file.Length;sha256=(Get-FileHash -LiteralPath $file.FullName).Hash}
 })
 Write-Report $name @{jobId=$jobId;files=$files}
}
function Wait-Child($process,[int]$milliseconds){
 $watch=[Diagnostics.Stopwatch]::StartNew()
 do{
  $remaining=$milliseconds-[int]$watch.ElapsedMilliseconds
  if($remaining -le 0){return $process.HasExited}
  if($process.WaitForExit([Math]::Min(5000,$remaining))){return $true}
  Report
 }while($true)
}
function Selected([string]$stage){return $request.suite -ne 'focused' -or $stage -in $requestedStages}

function Ready {
 if(-not [OfficeVmDesktop]::Unlocked() -or (Get-Process -Id $PID).SessionId -eq 0){
  $report.failureKind='environment';throw 'Interactive desktop is locked or unavailable.'
 }
}
function Run([string]$label,[string]$file,[string[]]$extra){
 if($request.suite -eq 'focused' -and !(Selected $label) -and
    $label -notin @('registration','open-fixtures','uninstall','reinstall','final-registration') -and
    !($label -eq 'repair' -and (Selected 'maintenance'))){return}
 Ready
 $resumeKey=Get-OotRuntimeStageKey $root $label $file $extra $report.environmentKey
 $previous=Find-OotRuntimeStage $request.resume $label $resumeKey $report.environmentKey
 if($previous){
  $report.stages+=@{name=$label;pid=$previous.pid;startedUtc=$previous.startedUtc;exitCode=0;status='reused';resumeKey=$resumeKey;originJobId=$previous.originJobId};Report
  return
 }
 $report.activeStage=$label;Report
 $start=[Diagnostics.ProcessStartInfo]::new("$env:WINDIR\System32\WindowsPowerShell\v1.0\powershell.exe")
 $start.Arguments='-NoProfile -ExecutionPolicy Bypass -File "'+$file+'" '+($extra -join ' ')
 $start.UseShellExecute=$false;$start.CreateNoWindow=$true;$start.RedirectStandardOutput=$true;$start.RedirectStandardError=$true
 $child=[Diagnostics.Process]::Start($start);$stdout=$child.StandardOutput.ReadToEndAsync();$stderr=$child.StandardError.ReadToEndAsync()
 $started=$child.StartTime.ToUniversalTime().ToString('o');$childId=$child.Id
 $stageTimeout=180000
 if($label -like 'mixed-office*'){$stageTimeout+=2000*[int]$request.officeFocusWaitSeconds}
 if(-not (Wait-Child $child $stageTimeout)){
  $report.failureKind='stage-timeout'
  $report.stages+=@{name=$label;pid=$childId;startedUtc=$started;status='blocked';reason='stage-timeout'}
  throw "Stage timed out: $label; test client PID $childId and Office windows retained."
 }
 if(![Threading.Tasks.Task]::WaitAll([Threading.Tasks.Task[]]@($stdout,$stderr),5000)){
  $report.failureKind='stage-timeout'
  $report.stages+=@{name=$label;pid=$childId;startedUtc=$started;status='blocked';reason='output-timeout'}
  throw "Stage output did not close: $label; test client PID $childId and related windows retained."
 }
 [IO.File]::WriteAllText((Join-Path $jobDirectory ($label+'.log')),$stdout.Result)
 $errorOutput=$stderr.Result
 [IO.File]::WriteAllText((Join-Path $jobDirectory ($label+'.error')),$errorOutput)
 $status='passed'
 if($child.ExitCode -ne 0){
  $status='failed'
  if($errorOutput -match 'Driver blocked:'){$status='blocked';$report.failureKind='driver'}
 }
 $report.activeStage=$null
 $stage=@{name=$label;pid=$childId;startedUtc=$started;exitCode=$child.ExitCode;status=$status}
 if($resumeKey){$stage.resumeKey=$resumeKey}
 $report.stages+=$stage;Report
 if($status -ne 'passed'){throw "Stage ${status}: $label"}
}
function Close-Fixtures([switch]$RecoverLifecycle) {
 . (Join-Path $root 'tests/common.ps1')
 if($RecoverLifecycle -and $request.suite -eq 'group-sort'){
  $hostNames=@{WINWORD='Word';EXCEL='Excel';POWERPNT='PowerPoint'}
  $fixtureNames=@{Word='word-demo.docx';Excel='excel-demo.xlsx';PowerPoint='powerpoint-demo.pptx'}
  foreach($process in @(Get-Process WINWORD,EXCEL,POWERPNT -ErrorAction SilentlyContinue)){
   $hostName=$hostNames[$process.ProcessName]
   $record=Get-Content (Join-Path $root "artifacts/sort-x86-$hostName.json") -Raw|ConvertFrom-Json
   if($record.pid -ne $process.Id -or ([datetimeoffset]::Parse($record.startUtc)).UtcDateTime.Ticks -ne $process.StartTime.ToUniversalTime().Ticks -or @(Get-Process $process.ProcessName).Count -ne 1){throw 'Sort fixture process identity changed; preserved.'}
   $expectedHash=(Get-FileHash (Join-Path $root ('tests/fixtures/'+$fixtureNames[$hostName]))).Hash
   $app=$null;$docs=$null;$windows=$null;$protected=$null;$owned=@()
   try{
    $app=[OfficeRot]::Attach($hostName)
    if($hostName -eq 'Word'){$docs=$app.Documents}elseif($hostName -eq 'Excel'){$docs=$app.Workbooks}else{$docs=$app.Presentations}
    $windows=$app.Windows;$protected=$app.ProtectedViewWindows
    if($docs.Count -gt 5 -or $windows.Count -ne $docs.Count -or $protected.Count){throw 'Unexpected sort fixture windows; preserved.'}
    foreach($document in $docs){
     $owned+=,$document
     $file=[IO.Path]::GetFullPath($document.FullName);$folder=[IO.Path]::GetDirectoryName($file)
     if([IO.Path]::GetDirectoryName($folder) -ine (Join-Path $root 'artifacts') -or [IO.Path]::GetFileName($folder) -notmatch '^sort-fixtures-[a-f0-9]{32}$' -or [IO.Path]::GetFileNameWithoutExtension($file) -notmatch '^(?:(1|2|10|80|90)-sort|Report-(1|2|10|80|90))$' -or !$document.Saved -or (Get-FileHash -LiteralPath $file).Hash -ne $expectedHash){throw 'Unexpected or edited sort fixture; preserved.'}
    }
    foreach($document in $owned){$document.Close()}
    if(!$process.HasExited -and $docs.Count -eq 0){Invoke-OotOfficeQuit -Application $app -HostName $hostName}
   }finally{Release-OotOfficeReferences (@($protected,$windows)+$owned+@($docs,$app)) -Borrowed}
   if(!(Wait-OotOfficeProcessExit -ProcessId $process.Id -ProcessStartUtc ([datetimeoffset]::Parse($record.startUtc)).UtcDateTime)){throw 'Owned sort fixture process remains; preserved.'}
   $report.stages+=@{name=('sort-fixtures-normal-exit-'+$hostName);pid=$process.Id;status='passed'};Report
  }
  return
 }
 foreach($hostName in 'Word','Excel','PowerPoint'){
  $report.recoveryStep='attach-'+$hostName;Report
  if($RecoverLifecycle -and -not @(Get-Process @{Word='WINWORD';Excel='EXCEL';PowerPoint='POWERPNT'}[$hostName] -ErrorAction SilentlyContinue).Count){
   $report.stages+=@{name=('fixture-exit-'+$hostName);status='skipped';reason='not-running'};Report;continue
  }
  $expected=Join-Path $root ('tests/fixtures/'+@{Word='word-demo.docx';Excel='excel-demo.xlsx';PowerPoint='powerpoint-demo.pptx'}[$hostName])
  if($RecoverLifecycle -and $hostName -eq 'Word'){
   $nativeProcess=@(Get-Process WINWORD);if($nativeProcess.Count -ne 1){throw 'Ambiguous Word recovery process.'};$nativeProcess=$nativeProcess[0]
   if($nativeProcess.StartTime.ToUniversalTime() -lt [DateTime]::Parse($before.executorStartUtc).ToUniversalTime()){throw 'Word predates this job; preserved.'}
   Add-Type -AssemblyName UIAutomationClient,UIAutomationTypes
   $condition=[Windows.Automation.PropertyCondition]::new([Windows.Automation.AutomationElement]::ProcessIdProperty,$nativeProcess.Id)
   foreach($window in [Windows.Automation.AutomationElement]::RootElement.FindAll([Windows.Automation.TreeScope]::Children,$condition)){
    $buttons=$window.FindAll([Windows.Automation.TreeScope]::Descendants,[Windows.Automation.PropertyCondition]::new([Windows.Automation.AutomationElement]::ControlTypeProperty,[Windows.Automation.ControlType]::Button))
    foreach($button in $buttons){if($button.Current.Name -match '^(取消|Cancel)(\(|$)'){$pattern=$button.GetCurrentPattern([Windows.Automation.InvokePattern]::Pattern);if($pattern){$pattern.Invoke();$report.stages+=@{name='cancel-owned-Word-save-prompt';status='passed'};Report;Start-Sleep -Milliseconds 200};break}}
   }
  }
  $app=$null;$docs=$null;$api=$null;$owned=@();$candidate=$null
  try{
  $app=[OfficeRot]::Attach($hostName)
  if($hostName -eq 'Word'){$docs=$app.Documents}elseif($hostName -eq 'Excel'){$docs=$app.Workbooks}else{$docs=$app.Presentations}
  if($RecoverLifecycle -and $hostName -eq 'Word'){
   $denseFolder=$null
   foreach($directory in @(Get-ChildItem (Join-Path $root 'artifacts') -Directory -Filter 'dense-runtime-Word-*')){
    $recordPath=Join-Path $directory.FullName 'result.json';if(-not(Test-Path $recordPath)){continue}
    $record=Get-Content $recordPath -Raw|ConvertFrom-Json
    if($record.pid -eq $nativeProcess.Id -and ([datetime]$record.processStartUtc).ToUniversalTime().Ticks -eq $nativeProcess.StartTime.ToUniversalTime().Ticks -and $record.documentCount -eq 40){$denseFolder=$directory.FullName;break}
   }
   if($denseFolder){
    if($docs.Count -ne 40){throw 'Dense recovery count changed; preserved.'}
    $expectedHash=(Get-FileHash (Join-Path $root 'tests/fixtures/word-demo.docx')).Hash
    for($index=1;$index -le $docs.Count;$index++){
     $candidate=$docs.Item($index)
     try{if([IO.Path]::GetDirectoryName($candidate.FullName) -ine $denseFolder -or [IO.Path]::GetFileName($candidate.FullName) -notmatch '^\d{2}-demo\.docx$' -or -not $candidate.Saved -or (Get-FileHash $candidate.FullName).Hash -ne $expectedHash){throw 'Unknown/edited dense document preserved.'}}
     finally{Release-OotOfficeReferences @($candidate) -Borrowed;$candidate=$null}
    }
    for($index=$docs.Count;$index -ge 1;$index--){$candidate=$docs.Item($index);try{$candidate.Close()}finally{Release-OotOfficeReferences @($candidate) -Borrowed;$candidate=$null}}
    try{Invoke-OotOfficeQuit -Application $app -HostName Word}catch{if(-not $nativeProcess.HasExited){throw}}
    Release-OotOfficeReferences @($docs,$app);$docs=$null;$app=$null;[GC]::Collect();[GC]::WaitForPendingFinalizers()
    if(-not $nativeProcess.WaitForExit(30000)){throw 'Dense recovery did not exit normally.'}
    $report.stages+=@{name='dense-fixture-normal-exit';pid=$nativeProcess.Id;status='passed'};Report;continue
   }
   if($docs.Count -gt 4){throw 'Unexpected recovery document count.'}
   $owned=@();$hasMarker=$false;$hasFixture=$false;$recoveryMarker='PRIVATE_TEST_MARKER_not_for_diagnostics'
   $automationOwned=$false
   foreach($recordFile in @(Get-ChildItem (Join-Path $root 'artifacts') -Filter 'owned-document.json' -Recurse -File -ErrorAction SilentlyContinue)){
    if($recordFile.Directory.Name -notlike 'automation-cleanup-*'){continue}
    $record=Get-Content $recordFile.FullName -Raw|ConvertFrom-Json
    if($record.host -eq 'Word' -and $record.pid -eq $nativeProcess.Id -and ([datetime]$record.startedUtc).ToUniversalTime().Ticks -eq $nativeProcess.StartTime.ToUniversalTime().Ticks -and $record.marker -eq 'OOT_OWNED_CLEANUP_REGRESSION'){$automationOwned=$true}
   }
   foreach($candidate in $docs){
    if($candidate.FullName -eq $expected -and $candidate.Saved){$hasFixture=$true}
    elseif(-not $candidate.Path){$text=$candidate.Content.Text.TrimEnd([char]13,[char]10);if($text -eq 'PRIVATE_TEST_MARKER_not_for_diagnostics'){$hasMarker=$true}elseif($automationOwned -and $text -eq 'OOT_OWNED_CLEANUP_REGRESSION'){$hasMarker=$true;$recoveryMarker=$text}elseif($text){throw 'Unknown unsaved content preserved.'}}
    else{throw 'Unknown/edited document preserved during recovery.'}
    $owned+=,$candidate
   }
   if($docs.Count -and -not $hasMarker -and -not $hasFixture){throw 'Lifecycle ownership could not be established.'}
   if($hasMarker){$recovered=Join-Path $jobDirectory ('recovered-lifecycle-'+[guid]::NewGuid().ToString('N')+'.txt');[IO.File]::WriteAllText($recovered,$recoveryMarker);$report.stages+=@{name='preserve-owned-lifecycle-marker';status='passed';file=[IO.Path]::GetFileName($recovered)};Report}
   foreach($candidate in $owned){$candidate.Close(0)}
   try{Invoke-OotOfficeQuit -Application $app -HostName Word -WordSaveChanges 0}catch{if(Get-Process -Id $nativeProcess.Id -ErrorAction SilentlyContinue){throw}}
   Release-OotOfficeReferences (@($owned)+@($docs,$app))
   $owned=@();$candidate=$null;$value=$null;$docs=$null;$app=$null;[GC]::Collect();[GC]::WaitForPendingFinalizers()
   if(-not $nativeProcess.WaitForExit(30000)){throw 'Recovered Word process did not exit normally.'}
   $report.stages+=@{name='fixture-exit-Word';pid=$nativeProcess.Id;status='passed'};Report;continue
  }
  if($docs.Count -ne 1 -or $docs.Item(1).FullName -ne $expected -or -not $docs.Item(1).Saved){throw 'Unknown/edited document preserved during cleanup.'}
  $api=$app.COMAddIns.Item('openOfficetab.Connect').Object;$state=$api.GetState()|ConvertFrom-Json
  $process=@(Get-Process @{Word='WINWORD';Excel='EXCEL';PowerPoint='POWERPNT'}[$hostName]);if($process.Count -ne 1){throw 'Ambiguous fixture process.'}
  $nativeProcess=$process[0];$started=$nativeProcess.StartTime.ToUniversalTime().ToString('o');$processId=$nativeProcess.Id
  $api.Close([long]$state.views[0].id)|Out-Null
  Release-OotOfficeReferences @($api,$docs,$app)
  $api=$null;$docs=$null;$app=$null;[GC]::Collect();[GC]::WaitForPendingFinalizers()
  if(-not $nativeProcess.WaitForExit(30000)){throw "Owned fixture did not exit normally: $hostName"}
  $report.stages+=@{name=('fixture-exit-'+$hostName);pid=$processId;startedUtc=$started;status='passed'};Report
  }finally{
   Release-OotOfficeReferences (@($owned)+@($candidate,$api,$docs,$app))
   $owned=@();$candidate=$null;$api=$null;$docs=$null;$app=$null
   [GC]::Collect();[GC]::WaitForPendingFinalizers()
  }
 }
}
if($Action -eq 'RecoverFixtures'){
 $originalResult=Join-Path $jobDirectory 'result.json'
 $before=Get-Content $originalResult -Raw|ConvertFrom-Json
 if($before.jobId -ne $jobId -or $before.status -eq 'running'){throw 'Only completed jobs may recover owned fixtures.'}
 $report=@{jobId=$jobId;status='running';stages=@();action='recover-fixtures'}
 # Keep the initial failed result immutable. Recovery has its own report.
 function Report {Write-Report 'recovery.json'}
 try{Report;Ready;Close-Fixtures -RecoverLifecycle;$report.status='passed'}catch{$report.status='failed';$report.error=$_.Exception.Message;$report.stack=$_.ScriptStackTrace}finally{Report}
 return
}
$mutex=[Threading.Mutex]::new($false,'Local\openOfficetab.OfficeVmRuntime');$held=$false;$awake=0
try{
 if($Action -ne 'Probe'){Report};try{$held=$mutex.WaitOne(0)}catch [Threading.AbandonedMutexException]{$held=$true}
 if(-not $held){throw 'Another guest runtime job holds the serial executor.'}
 $ready=Preflight;$report.preflight=$ready
 if(-not $ready.unlocked -or $ready.session -eq 0 -or $ready.officeCount -or $ready.centerCount){$report.failureKind='environment';throw 'Guest is locked, noninteractive or busy.'}
 $awake=[OfficeVmDesktop]::SetThreadExecutionState(2147483651);if(-not $awake){$report.failureKind='environment';throw 'Wake request failed.'}
 if($Action -eq 'Probe'){
  foreach($field in 'installerSha256','packageSha256','x86Sha256','x64Sha256'){
   if($request.$field -notmatch '^[A-Fa-f0-9]{64}$'){throw 'Probe requires a frozen release candidate identity.'}
   $report[$field]=$request.$field
  }
  $report.marker=-join @([char]0x68C0,[char]0x67E5,[char]0x70B9)
  $report.environmentKey=$request.x86Sha256.ToUpperInvariant()
  $evidenceDirectory=Join-Path $jobDirectory 'probe-evidence/native-runtime/guest-transport/verified'
  [void][IO.Directory]::CreateDirectory($evidenceDirectory)
  $probeEvidence=Join-Path $evidenceDirectory 'checkpoint-round-trip-powershell-and-vmware-tools.txt'
  [IO.File]::WriteAllText($probeEvidence,"$jobId $($report.marker)",[Text.UTF8Encoding]::new($true))
  $report.stages+=@{name='transport-probe';pid=$PID;startedUtc=$report.startedUtc;exitCode=0;status='passed';resumeKey=$report.environmentKey}
  $report.status='passed'
  return
 }
 foreach($pair in @(@('setup.exe','installerSha256'),@('package.zip','packageSha256'),@('qa.zip','qaSha256'))){if((Get-FileHash (Join-Path $jobDirectory $pair[0])).Hash -ne $request.($pair[1])){throw 'Input file hash mismatch.'}}
 Expand-Archive (Join-Path $jobDirectory 'package.zip') $root -Force;Expand-Archive (Join-Path $jobDirectory 'qa.zip') $root -Force
 . (Join-Path $root 'tests/runtime-checkpoint.ps1')
 $requestedStages=if($request.suite -eq 'focused'){@(Get-OotFocusedStages $request.stages)}
 if($requestedStages){$report.requestedStages=@($requestedStages)}
 $report.suite=if($request.suite){$request.suite}else{'full'}
 Report
 # Reusable public fixtures survive removal of this job's temporary package.
 $review=Join-Path 'C:\OOT-QA\fixtures' $jobId
 if(Test-Path -LiteralPath $review){throw 'Review fixture directory already exists; preserved.'}
 New-Item -ItemType Directory -Path $review|Out-Null
 foreach($name in 'word-demo.docx','excel-demo.xlsx','powerpoint-demo.pptx'){Copy-Item -LiteralPath (Join-Path $root ('tests/fixtures/'+$name)) -Destination $review}
 $report.reviewFixtureDirectory=$review
 New-Item -ItemType Directory -Force (Join-Path $root 'artifacts')|Out-Null
 foreach($architecture in 'x86','x64'){if((Get-FileHash (Join-Path $root "dist/$architecture/openOfficetab.dll")).Hash -ne $request.($architecture+'Sha256')){throw 'Native payload hash mismatch.'}}
 Add-Type -Path (Join-Path $root 'service/openOfficetab.Service.dll')
 if([OpenOfficeTab.Desktop.Api]::OfficeArchitecture() -ne 'x86'){throw 'Actual Office PE architecture must be x86.'}
 $report.architecture='x86';$report.os=(Get-CimInstance Win32_OperatingSystem|Select-Object Caption,Version,BuildNumber)
 foreach($field in 'installerSha256','packageSha256','x86Sha256','x64Sha256'){$report[$field]=$request.$field}
 $officeVersion=(Get-ItemProperty -LiteralPath 'HKLM:\SOFTWARE\Microsoft\Office\ClickToRun\Configuration' -Name VersionToReport -ErrorAction SilentlyContinue).VersionToReport
 $updateRevision=(Get-ItemProperty -LiteralPath 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion' -Name UBR -ErrorAction SilentlyContinue).UBR
 if($officeVersion -and $null -ne $updateRevision){
  $report.environmentKey=Get-OotRuntimeKey ([ordered]@{os=$report.os.Version;revision=$updateRevision;office=$officeVersion;architecture='x86';dpi=$ready.dpi;profile=[Security.Principal.WindowsIdentity]::GetCurrent().User.Value;culture=$PSUICulture;width=[OfficeVmDesktop]::GetSystemMetrics(0);height=[OfficeVmDesktop]::GetSystemMetrics(1)})
 }
 Ready
 $report.activeStage='unified-install';Report
 $setup=Start-Process (Join-Path $jobDirectory 'setup.exe') -ArgumentList @('--silent','--allow-missing-office','--language','en','--result-file',('"'+(Join-Path $jobDirectory 'install-result.json')+'"')) -WindowStyle Hidden -PassThru
 $null=$setup.Handle
 if(-not (Wait-Child $setup 120000)){
  $report.failureKind='stage-timeout'
  $report.stages+=@{name='unified-install';pid=$setup.Id;status='blocked';reason='stage-timeout'}
  throw 'Unified installer timed out; the process was preserved.'
 }
 if($setup.ExitCode -ne 0){throw 'Unified installer returned a failure exit code.'}
 $installed=Get-Content (Join-Path $jobDirectory 'install-result.json') -Raw|ConvertFrom-Json
 if(-not $installed.ok){throw 'Unified installer reported failure.'}
 $report.activeStage=$null
 $report.stages+=@{name='unified-install';pid=$setup.Id;exitCode=$setup.ExitCode;status='passed'};Report
 Run 'registration' (Join-Path $root 'tests/desktop-install-runtime.ps1') @('-Architecture','x86','-ExpectedVersion',$request.version)
 if($request.suite -eq 'word-appearance'){
  if($request.wordOfficeTheme -notin @('default','black')){throw 'Invalid Word theme for appearance testing.'}
  $report.suite='word-appearance'
  Run 'tab-customization-Word' (Join-Path $root 'tests/tab-customization-runtime.ps1') @('-HostName','Word','-Architecture','x86','-WordOfficeTheme',$request.wordOfficeTheme)
  $report.status='passed';return
 }
 if($request.suite -eq 'group-sort'){
  $report.suite='group-sort'
  $requestedHosts=if($request.sortHosts){@($request.sortHosts)}else{@('Word','Excel','PowerPoint')}
  if(@($requestedHosts|Where-Object {$_ -notin @('Word','Excel','PowerPoint')}).Count){throw 'Invalid sort host list.'}
  foreach($hostName in $requestedHosts){
   $stageArgs=@('-HostName',$hostName,'-Architecture','x86')
   if($hostName -eq 'Word' -and $request.probeWordWorkspace -eq $true){$stageArgs+='-ProbeWordWorkspace'}
   Run ('group-sort-'+$hostName) (Join-Path $root 'tests/group-sort-runtime.ps1') $stageArgs
  }
  $report.status='passed';return
 }
 Run 'automation-cleanup' (Join-Path $root 'tests/office-automation-cleanup-runtime.ps1') @('-Architecture','x86')
 if($request.suite -ne 'mixed-office'){
 foreach($hostName in 'Word','Excel','PowerPoint'){Run ('tab-customization-'+$hostName) (Join-Path $root 'tests/tab-customization-runtime.ps1') @('-HostName',$hostName,'-Architecture','x86')}
 foreach($hostName in 'Word','Excel','PowerPoint'){Run ('lifecycle-'+$hostName) (Join-Path $root 'tests/lifecycle-process-runtime.ps1') @('-HostName',$hostName)}
 Run 'save' (Join-Path $root 'tests/save-suite-runtime.ps1') @('-Architecture','x86','-Root',$root)
 if(Selected 'language'){
  Run 'open-fixtures' (Join-Path $root 'tests/desktop-install-runtime.ps1') @('-Architecture','x86','-ExpectedVersion',$request.version,'-OpenFixtures')
  try{Run 'language' (Join-Path $root 'tests/language-runtime.ps1') @('-Architecture','x86','-ExpectedVersion',$request.version)}finally{Close-Fixtures}
 }
 }
 $report.suite=if($request.suite){$request.suite}else{'full'}
 Run 'ribbon-icons' (Join-Path $root 'tests/ribbon-icons-runtime.ps1') @('-Architecture','x86')
 foreach($hostName in 'Word','Excel','PowerPoint'){Run ('dense-'+$hostName) (Join-Path $root 'tests/dense-tabs-process-runtime.ps1') @('-HostName',$hostName,'-Architecture','x86')}
 $mixedArguments=@('-Architecture','x86')
 if($request.officeFocusWaitSeconds){$mixedArguments+=@('-FocusWaitSeconds',[string]$request.officeFocusWaitSeconds)}
 Run 'mixed-office' (Join-Path $root 'tests/mixed-office-runtime.ps1') $mixedArguments
 Run 'mixed-office-automatic' (Join-Path $root 'tests/mixed-office-runtime.ps1') ($mixedArguments+@('-Automatic'))
 Run 'powerpoint-live-rename' (Join-Path $root 'tests/powerpoint-live-rename-runtime.ps1') @('-Architecture','x86')
 if(Selected 'center-entry-and-exit'){
 # Full center UI coverage is on the x64 host.
 $report.activeStage='center-entry-and-exit';Report
 $centerPath=(Get-ItemProperty HKCU:\Software\openOfficetab).CenterPath
 if((Get-FileHash $centerPath).Hash -ne $request.installerSha256){throw 'Installed center hash mismatch.'}
 $center=Start-Process $centerPath -ArgumentList @('--page','overview') -PassThru;$null=$center.Handle
 $until=[DateTime]::UtcNow.AddSeconds(25)
 do{$windows=@([OfficeVmDesktop]::CenterWindows($center.Id));if($windows.Count -eq 1){break};Start-Sleep -Milliseconds 150}while([DateTime]::UtcNow -lt $until)
 if($windows.Count -ne 1){throw 'Unique visible management-center window not found.'}
 if(-not [OfficeVmDesktop]::Close($windows[0],$center.Id) -or -not (Wait-Child $center 30000)){throw 'Owned center did not close and exit normally.'}
 $report.activeStage=$null
 $report.stages+=@{name='center-entry-and-exit';pid=$center.Id;hwnd=$windows[0];exitCode=$center.ExitCode;status='passed'};Report
 }
 Run 'repair' (Join-Path $root 'scripts/diagnose.ps1') @('-Repair','-Language','en')
 if(Selected 'maintenance'){
 $ini=Join-Path $env:LOCALAPPDATA 'openOfficetab/settings.ini';$settingsHash=if(Test-Path $ini){(Get-FileHash $ini).Hash}else{$null}
 $arpPath='HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\openOfficetab'
 $arp=Get-ItemProperty -LiteralPath $arpPath
 $quietScript=Join-Path $arp.InstallLocation 'scripts\uninstall.ps1'
 if($arp.DisplayVersion -ne $request.version -or $arp.QuietUninstallString -notlike ('* -File "'+$quietScript+'" -Quiet')){throw 'Quiet uninstall registration did not match this version.'}
 Run 'uninstall' $quietScript @('-Quiet','-Language','en')
 if(Test-Path -LiteralPath $arpPath){throw 'The uninstall command returned before it removed the installed registration.'}
 if($settingsHash -and (Get-FileHash $ini).Hash -ne $settingsHash){throw 'Settings-preserving uninstall changed the INI.'}
 Run 'reinstall' (Join-Path $root 'scripts/install.ps1') @('-Language','auto','-DesktopShortcut')
 Run 'final-registration' (Join-Path $root 'tests/desktop-install-runtime.ps1') @('-Architecture','x86','-ExpectedVersion',$request.version)
 }
 foreach($requested in $requestedStages){
  $requiredStage=if($requested -eq 'maintenance'){'final-registration'}else{$requested}
  if(!@($report.stages|Where-Object {$_.name -eq $requiredStage -and $_.status -in @('passed','reused')}).Count){
   throw "Requested stage did not complete: $requested"
  }
 }
 $report.status='passed'
}catch{$report.status=if($report.failureKind -in @('environment','driver','stage-timeout')){'blocked'}else{'failed'};$report.error=$_.Exception.Message;$report.stack=$_.ScriptStackTrace}
finally{
 if($awake){[void][OfficeVmDesktop]::SetThreadExecutionState($awake)}
 if($held){$mutex.ReleaseMutex()};$mutex.Dispose();$report.wakeReleased=$true;$report.endedUtc=[DateTime]::UtcNow.ToString('o')
 if($Action -eq 'Probe'){
  $probeReport=Join-Path $jobDirectory 'probe-result.json'
  Write-Report 'probe-result.json'
  if($report.status -eq 'passed'){Write-EvidenceIndex 'probe-evidence-index.json' @(Get-Item -LiteralPath $probeReport,$probeEvidence)}
 }else{
  Report
  $probeEvidenceRoot=(Join-Path $jobDirectory 'probe-evidence')+[IO.Path]::DirectorySeparatorChar
  $inputs=Get-ChildItem $jobDirectory -File -Recurse|Where-Object {$_.Length -gt 0 -and $_.Extension -in '.json','.log','.error','.png' -and $_.Name -notin @('evidence-index.json','probe-evidence-index.json','probe-result.json') -and !$_.FullName.StartsWith($probeEvidenceRoot,[StringComparison]::OrdinalIgnoreCase)}
  Write-EvidenceIndex 'evidence-index.json' $inputs
 }

}
