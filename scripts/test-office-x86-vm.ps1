param(
 [ValidateSet('Preflight','Run','Collect','Cleanup','Shutdown','RecoverFixtures','Inspect')][string]$Action='Preflight',
 [string]$JobId=('office-x86-'+[DateTime]::UtcNow.ToString('yyyyMMddTHHmmss')+'-'+[guid]::NewGuid().ToString('N').Substring(0,8)),
 [string]$VMX='D:\VMs\Win11-LTSC-OfficeX86\Win11-LTSC-OfficeX86.vmx',
 [string]$Vmrun='C:\Program Files\VMware\VMware Workstation\vmrun.exe',
 [string]$CredentialPath=(Join-Path $env:USERPROFILE 'AppData\Local\openOfficetab.Development\office-x86.credential.xml'),
 [string]$DeliveryDirectory,[switch]$KeepVMRunning,[int]$TimeoutMinutes=20,[ValidateSet('focused','full','mixed-office','group-sort','word-appearance')][string]$Suite='focused',
 [string[]]$Stages,[ValidateRange(30,300)][int]$HeartbeatTimeoutSeconds=90,
 [ValidateSet('Word','Excel','PowerPoint')][string[]]$SortHosts=@('Word','Excel','PowerPoint'),[switch]$ProbeWordWorkspace,
 [ValidateSet('default','black')][string]$WordOfficeTheme='default',
 [string]$ResumeFromJobId,[ValidateRange(0,120)][int]$OfficeFocusWaitSeconds
)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
if($JobId -notmatch '^[A-Za-z0-9][A-Za-z0-9._-]{0,95}$'){throw 'Invalid jobId.'}
if($ResumeFromJobId -and ($Action -ne 'Run' -or $ResumeFromJobId -eq $JobId -or $ResumeFromJobId -notmatch '^[A-Za-z0-9][A-Za-z0-9._-]{0,95}$')){throw 'Resume requires a different, valid jobId and the Run action.'}
. (Join-Path $root 'tests/vm/runtime-checkpoint.ps1')
$version=(Get-Content (Join-Path $root 'desktop/package.json') -Raw|ConvertFrom-Json).version
$directory=[IO.Path]::GetFullPath((Join-Path $root ('artifacts/runtime-vm/'+$JobId)));New-Item -ItemType Directory -Force $directory|Out-Null
function Host-Phase([string]$name){
 @{jobId=$JobId;phase=$name;utc=[DateTime]::UtcNow.ToString('o');pid=$PID}|ConvertTo-Json|Set-Content (Join-Path $directory 'host-phase.json') -Encoding UTF8
}
$guestDirectory='C:\OOT-QA\runs\'+$JobId
if($Action -eq 'Run'){
 if($Stages -and $Suite -ne 'focused'){throw '-Stages is only valid with -Suite focused.'}
 if($Suite -eq 'focused'){$Stages=@(Get-OotFocusedStages $Stages)}
 Host-Phase 'host-office-preflight'
 & (Join-Path $PSScriptRoot 'test-office-host-preflight.ps1') -ReportPath (Join-Path $directory 'host-preflight.json')|Out-Null
}
if(-not(Test-Path -LiteralPath $VMX) -or -not(Test-Path -LiteralPath $Vmrun)){throw 'Configured VMX or vmrun is missing.'}
if(-not(Test-Path -LiteralPath $CredentialPath)){throw 'VM credential record missing. Run scripts/set-office-vm-credential.ps1 once in desktop-user PowerShell; never recover secrets automatically from history.'}
Host-Phase 'read-protected-credential'
$credential=Import-Clixml -LiteralPath $CredentialPath
Host-Phase 'credential-loaded'
if($credential -isnot [Management.Automation.PSCredential]){throw 'Invalid VM credential record.'}
function Invoke-Vmrun([string[]]$arguments,[int]$seconds){
 $start=[Diagnostics.ProcessStartInfo]::new($Vmrun)
 # Windows command-line quoting for Windows PowerShell 5.1.
 $start.Arguments=(@(foreach($value in $arguments){
  '"' + ([regex]::Replace($value,'(\\*)("|$)',{param($match)
    $slashes=$match.Groups[1].Value
    if($match.Groups[2].Value){return $slashes+$slashes+'\"'}
    return $slashes+$slashes
  })) + '"'
 }) -join ' ')
 $start.UseShellExecute=$false;$start.CreateNoWindow=$true
 $start.RedirectStandardOutput=$true;$start.RedirectStandardError=$true
 $process=[Diagnostics.Process]::Start($start)
 try{
  $stdout=$process.StandardOutput.ReadToEndAsync();$stderr=$process.StandardError.ReadToEndAsync()
  if(!$process.WaitForExit($seconds*1000)){
   if(!$process.HasExited){try{$process.Kill()}catch [InvalidOperationException]{}}
   throw 'vmrun helper did not respond before its deadline.'
  }
  if(![Threading.Tasks.Task]::WaitAll([Threading.Tasks.Task[]]@($stdout,$stderr),3000)){throw 'vmrun output did not close before its deadline.'}
  return @{exitCode=$process.ExitCode;text=($stdout.Result+$stderr.Result).Trim()}
 }finally{$process.Dispose()}
}
function Vm([string]$operation,[string[]]$parameters){
 $seconds=switch($operation){'fileExistsInGuest'{12};'copyFileFromGuestToHost'{15};'checkToolsState'{12};'captureScreen'{12};default{60}}
 $result=Invoke-Vmrun (@('-T','ws','-gu',$credential.UserName,'-gp',$credential.GetNetworkCredential().Password,$operation,$VMX)+$parameters) $seconds
 if($operation -eq 'fileExistsInGuest' -and $result.text -eq 'The file does not exist.'){return $result.text}
 if($result.exitCode -ne 0){$safe=$result.text;$secret=$credential.GetNetworkCredential().Password;if($secret){$safe=$safe.Replace($secret,'[redacted]')};$secret=$null;$safe=$safe.Replace($credential.UserName,'[user]');throw "VM operation failed: $operation. $safe No force reset was attempted."}
 return $result.text
}
function Download([string]$guest,[string]$local){
 $local=[IO.Path]::GetFullPath($local)
 if(-not $local.StartsWith($directory+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw 'Download target must stay in this job directory.'}
 # VMware Tools can reject a long staging path even when the evidence path fits.
 $temporary=Join-Path $directory ('.fetch-'+[guid]::NewGuid().ToString('N')+'.tmp')
 try{[void](Vm 'copyFileFromGuestToHost' @($guest,$temporary));Move-Item -LiteralPath $temporary -Destination $local -Force}finally{if(Test-Path $temporary){Remove-Item -LiteralPath $temporary -Force}}
}
function Fetch([string]$relative,[string]$local){Download ($guestDirectory+'\'+$relative.Replace('/','\')) $local}
function Push([string]$local,[string]$relative){
 if($relative -match '[\\/:]|\.\.'){throw 'Only a job input filename is allowed.'}
 $target=$guestDirectory+'\'+$relative
 if((Vm 'fileExistsInGuest' @($target)) -eq 'The file exists.'){[void](Vm 'deleteFileInGuest' @($target))}
 [void](Vm 'copyFileFromHostToGuest' @([IO.Path]::GetFullPath($local),$target))
}
function Sync-Executor {
 $source=[IO.Path]::GetFullPath((Join-Path $root 'tests/vm/office-runtime-job.ps1'));$hash=(Get-FileHash $source).Hash
 $target='C:\OOT-QA\office-runtime-executor.ps1';$record=Join-Path ([IO.Path]::GetDirectoryName($CredentialPath)) 'office-x86-executor.json'
 $replace=$true
 if((Vm 'fileExistsInGuest' @($target)) -eq 'The file exists.'){
  Download $target (Join-Path $directory 'executor-current.ps1');$existing=(Get-FileHash (Join-Path $directory 'executor-current.ps1')).Hash
  if($existing -eq $hash){$replace=$false}else{
   if(-not(Test-Path $record)){throw 'Unknown existing executor preserved; inspect its ownership before replacement.'}
   $previous=Get-Content $record -Raw|ConvertFrom-Json
   if($previous.vmx -ne [IO.Path]::GetFullPath($VMX) -or $previous.sha256 -ne $existing){throw 'Executor ownership/hash changed; replacement stopped.'}
   if((Vm 'listProcessesInGuest' @()) -match '(?im)cmd=.*office-runtime-executor\.ps1'){throw 'Guest executor is still running.'}
   [void](Vm 'deleteFileInGuest' @($target))
  }
 }
 if($replace){[void](Vm 'copyFileFromHostToGuest' @($source,$target))}
 @{vmx=[IO.Path]::GetFullPath($VMX);guestPath=$target;sha256=$hash}|ConvertTo-Json|Set-Content -LiteralPath $record -Encoding UTF8
}
function Start-Worker([string]$mode){
 $script:OperationId=[guid]::NewGuid().ToString('N')
 [void](Vm 'runProgramInGuest' @('-noWait','-interactive',"C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe",'-NoProfile','-ExecutionPolicy','Bypass','-File','C:\OOT-QA\office-runtime-executor.ps1','-Action',$mode,'-JobDirectory',$guestDirectory,'-OperationId',$script:OperationId))
}
function Save-ResumeCheckpoint($data,[string]$name='resume-checkpoint.json'){
 if(!$data.environmentKey -or !@($data.stages|Where-Object {$_.resumeKey -and $_.status -in @('passed','reused')}).Count){return}
 $requestPath=Join-Path $directory 'request.json';$target=Join-Path $directory $name;$temporary=$target+'.tmp'
 $checkpoint=@{schema=1;vmx=[IO.Path]::GetFullPath($VMX);requestSha256=(Get-FileHash -LiteralPath $requestPath).Hash;capturedUtc=[DateTime]::UtcNow.ToString('o');report=$data}
 [IO.File]::WriteAllText($temporary,($checkpoint|ConvertTo-Json -Depth 16),[Text.UTF8Encoding]::new($true))
 if(Test-Path -LiteralPath $target){[IO.File]::Replace($temporary,$target,[Management.Automation.Language.NullString]::Value)}else{[IO.File]::Move($temporary,$target)}
}
function Stop-GuestWait([string]$reason,[string]$file,$last,[string]$detail){
 $checkpoint=Join-Path $directory 'resume-checkpoint.json'
 $saved=if(Test-Path -LiteralPath $checkpoint){Get-Content -LiteralPath $checkpoint -Raw -Encoding UTF8|ConvertFrom-Json}
 $result=@{jobId=$JobId;operationId=$script:OperationId;status='blocked';reason=$reason;checkedUtc=[DateTime]::UtcNow.ToString('o');file=$file;activeStage=$last.activeStage;lastHeartbeatUtc=$last.heartbeatUtc;detail=$detail;retainedStages=@($saved.report.stages|Where-Object {$_.status -in @('passed','reused')}|ForEach-Object name)}
 # Keep this separate from result.json, which is the last real guest report.
 $result|ConvertTo-Json -Depth 5|Set-Content -LiteralPath (Join-Path $directory 'interruption.json') -Encoding UTF8
 try{[void](Invoke-Vmrun @('-T','ws','captureScreen',$VMX,(Join-Path $directory 'interruption.png')) 10)}catch{}
 throw "Guest job blocked: $reason ($file). Evidence: $directory. Existing guest processes and completed checkpoints were preserved."
}
function Wait-Report([string]$filename,[int]$seconds){
 $until=[DateTime]::UtcNow.AddSeconds($seconds);$misses=0;$stageCount=-1;$activeStage=$null
 $last=$null;$lastHeartbeat=[DateTime]::UtcNow;$heartbeatValue=$null;$detail=$null
 $stallSeconds=if($filename -eq 'result.json'){$HeartbeatTimeoutSeconds}else{0}
 do{
  try{
   if((Vm 'fileExistsInGuest' @($guestDirectory+'\'+$filename)) -eq 'The file exists.'){
    $pollPath=Join-Path $directory ('.poll-'+$script:OperationId+'.tmp')
    try{
     Fetch $filename $pollPath
     $data=Get-Content -LiteralPath $pollPath -Raw -Encoding UTF8|ConvertFrom-Json
     if($data.jobId -ne $JobId){throw 'Guest report belongs to another job.'}
     if($data.operationId -eq $script:OperationId){Move-Item -LiteralPath $pollPath -Destination (Join-Path $directory $filename) -Force}
    }finally{if(Test-Path -LiteralPath $pollPath){Remove-Item -LiteralPath $pollPath -Force}}
    if($data.operationId -eq $script:OperationId){
     $last=$data
     if($filename -eq 'result.json'){
      if($data.heartbeatUtc -and $heartbeatValue -ne $data.heartbeatUtc){$heartbeatValue=$data.heartbeatUtc;$lastHeartbeat=[DateTime]::UtcNow}
      if($activeStage -ne $data.activeStage){$activeStage=$data.activeStage;if($activeStage){Write-Host "[$JobId] $activeStage"}}
      if(@($data.stages).Count -ne $stageCount -or $data.status -ne 'running'){
       Save-ResumeCheckpoint $data;$stageCount=@($data.stages).Count
      }
     }
     if($data.status -ne 'running'){return $data}
    }
   }
   $misses=0;$detail=$null
  }catch{$misses++;$detail=$_.Exception.Message}
  $reason=Get-OotGuestInterruption ([DateTime]::UtcNow) $lastHeartbeat $misses $until $stallSeconds
  if($reason){Stop-GuestWait $reason $filename $last $detail}
  Start-Sleep -Seconds 2
 }while($true)
}
function Get-IndexedEvidence([string]$indexFile,[string]$subdirectory,[string]$operationId){
 Fetch $indexFile (Join-Path $directory $indexFile)
 $index=Get-Content -LiteralPath (Join-Path $directory $indexFile) -Raw -Encoding UTF8|ConvertFrom-Json
 if($index.jobId -ne $JobId -or ($operationId -and $index.operationId -ne $operationId)){throw 'Evidence index identity mismatch.'}
 foreach($file in $index.files){
  if($file.path -match '(^[\\/]|\.\.|:)' -or $file.length -le 0 -or $file.sha256 -notmatch '^[a-fA-F0-9]{64}$'){throw 'Unsafe evidence path or digest.'}
  $local=Join-Path $directory ($subdirectory+'/'+$file.path);New-Item -ItemType Directory -Force ([IO.Path]::GetDirectoryName($local))|Out-Null
  if((Test-Path -LiteralPath $local -PathType Leaf) -and (Get-Item -LiteralPath $local).Length -eq $file.length -and
     (Get-FileHash -LiteralPath $local).Hash -eq $file.sha256){continue}
  Fetch $file.path $local
  if((Get-Item $local).Length -ne $file.length -or (Get-FileHash $local).Hash -ne $file.sha256){throw 'Collected evidence hash mismatch.'}
 }
 return $index
}
function Confirm-GuestTransport($request) {
 Host-Phase 'guest-transport-probe'
 Start-Worker 'Probe'
 $probe=Wait-Report 'probe-result.json' 55
 if($probe.status -ne 'passed' -or !$probe.wakeReleased){throw ('Guest transport probe failed: '+$probe.error)}
 Wait-Report 'probe-evidence-index.json' 15|Out-Null
 $index=Get-IndexedEvidence 'probe-evidence-index.json' 'probe' $script:OperationId
 $files=@($index.files|ForEach-Object path)
 if($files.Count -ne 2 -or 'probe-result.json' -notin $files -or @($files|Where-Object {$_ -like 'probe-evidence/*'}).Count -ne 1){throw 'Guest probe returned an unexpected evidence set.'}
 $collected=Get-Content -LiteralPath (Join-Path $directory 'probe/probe-result.json') -Raw -Encoding UTF8|ConvertFrom-Json
 if($collected.operationId -ne $script:OperationId -or $collected.jobId -ne $JobId -or $collected.status -ne 'passed'){throw 'Collected probe result identity mismatch.'}
 Save-ResumeCheckpoint $collected 'probe-checkpoint.json'
 $verified=Read-OotRuntimeCheckpoint $directory $JobId ([IO.Path]::GetFullPath($VMX)) $request 'probe-checkpoint.json'
 $testText=-join @([char]0x68C0,[char]0x67E5,[char]0x70B9)
 $markerPath=Join-Path $directory ('probe/'+($files|Where-Object {$_ -like 'probe-evidence/*'}))
 if($verified.operationId -ne $script:OperationId -or $verified.marker -cne $testText -or [IO.File]::ReadAllText($markerPath) -cne "$JobId $testText" -or
    @($verified.stages|Where-Object {$_.name -eq 'transport-probe' -and $_.status -eq 'passed'}).Count -ne 1){throw 'Guest checkpoint UTF-8 round trip failed.'}
 Write-Host "[$JobId] Guest transport probe passed (checkpoint plus $($files.Count) hashed files)."
}
function Collect {
 $until=[DateTime]::UtcNow.AddSeconds(30)
 while((Vm 'fileExistsInGuest' @($guestDirectory+'\evidence-index.json')) -ne 'The file exists.'){
  if([DateTime]::UtcNow -ge $until){throw 'Final evidence index is not ready.'};Start-Sleep -Seconds 2
 }
 $index=Get-IndexedEvidence 'evidence-index.json' 'guest' $script:OperationId
 $resultPath=Join-Path $directory 'guest/result.json'
 $data=Get-Content -LiteralPath $resultPath -Raw -Encoding UTF8|ConvertFrom-Json
 if($data.jobId -ne $JobId -or ($index.operationId -and $data.operationId -ne $index.operationId) -or $data.status -notin @('passed','failed','blocked') -or !(($index.files|Where-Object path -eq 'result.json'))){throw 'Indexed runtime result is missing or does not match the job.'}
 Copy-Item -LiteralPath $resultPath -Destination (Join-Path $directory 'result.json') -Force
 $inputPath=Join-Path $directory 'request.json'
 if((Test-Path -LiteralPath $inputPath) -and ($index.files|Where-Object path -eq 'request.json') -and
    (Get-FileHash -LiteralPath $inputPath).Hash -eq (Get-FileHash -LiteralPath (Join-Path $directory 'guest/request.json')).Hash){Save-ResumeCheckpoint $data}
 return $data
}
function Cleanup {
 $guestRecord='C:\OOT-QA\cleanup-'+$JobId+'.json'
 if((Vm 'fileExistsInGuest' @($guestRecord)) -eq 'The file exists.'){
  Download $guestRecord (Join-Path $directory 'cleanup.json')
  $existing=Get-Content (Join-Path $directory 'cleanup.json') -Raw|ConvertFrom-Json
  if($existing.jobId -eq $JobId -and $existing.status -eq 'passed'){return}
 }
 Start-Worker 'Cleanup'
 for($attempt=0;$attempt -lt 2;$attempt++){
  Start-Sleep -Seconds 3
  try{Download $guestRecord (Join-Path $directory 'cleanup.json');break}catch{if($attempt -eq 1){throw}}
 }
 $cleanup=Get-Content (Join-Path $directory 'cleanup.json') -Raw|ConvertFrom-Json
 if($cleanup.jobId -ne $JobId -or $cleanup.status -ne 'passed'){throw 'Guest cleanup did not pass.'}
}
try{
 Host-Phase 'dispatch'
 if($Action -eq 'Collect'){Collect|ConvertTo-Json -Depth 12;return}
 if($Action -eq 'Cleanup'){
  Cleanup;Get-Content (Join-Path $directory 'cleanup.json');return
 }
 if($Action -eq 'Shutdown'){
  $processes=Vm 'listProcessesInGuest' @()
  if($processes -match '(?im)cmd=.*(WINWORD|EXCEL|POWERPNT|openOfficetab\.Center)\.exe'){throw 'Guest applications are still running; shutdown stopped.'}
  [void](Vm 'stop' @('soft'));Write-Output 'Normal guest shutdown requested.';return
 }
 Host-Phase 'list-virtual-machines'
 $running=(Invoke-Vmrun @('-T','ws','list') 15).text
 if($running -notmatch [regex]::Escape($VMX)){
  if($Action -eq 'Inspect'){throw 'Inspection requires an already-running VM; no VM was started.'}
  [void](Vm 'start' @('nogui'))
 }
 Host-Phase 'check-tools'
 $tools=Vm 'checkToolsState' @()
 $guestOperations=$tools -eq 'running'
 if(!$guestOperations){$guestOperations=try{(Vm 'listProcessesInGuest' @()) -match '^Process list:\s*[1-9]\d*'}catch{$false}}
 if(!$guestOperations){
  try{[void](Invoke-Vmrun @('-T','ws','captureScreen',$VMX,(Join-Path $directory 'boot-state.png')) 10)}catch{}
  @{jobId=$JobId;status='blocked';reason='guest_operations_unavailable';tools=$tools}|ConvertTo-Json|Set-Content (Join-Path $directory 'preflight.json')
  throw 'Guest operations are unavailable. Inspect the desktop before deciding whether to wait or recover; no reset was attempted.'
 }
 # Shared executor is fixed; every actual run holds a guest mutex and has a
 # unique directory. These directory creations are idempotent checks.
 Host-Phase 'guest-directories'
 foreach($path in 'C:\OOT-QA','C:\OOT-QA\runs',$guestDirectory){try{[void](Vm 'createDirectoryInGuest' @($path))}catch{[void](Vm 'listDirectoryInGuest' @($path))}}
 Host-Phase 'sync-executor'
 Sync-Executor
 if($Action -eq 'Inspect'){Start-Worker 'Inspect';$inspection=Wait-Report 'inspection.json' 30;$inspection|ConvertTo-Json -Depth 8;return}
 if($Action -eq 'RecoverFixtures'){Start-Worker 'RecoverFixtures';$recovery=Wait-Report 'recovery.json' 120;if($recovery.status -ne 'passed'){throw 'Owned fixture recovery failed; documents preserved.'};$recovery|ConvertTo-Json -Depth 8;return}
 $request=@{schema=1;jobId=$JobId;version=$version;suite=$Suite;createdUtc=[DateTime]::UtcNow.ToString('o')}
 if($OfficeFocusWaitSeconds){$request.officeFocusWaitSeconds=$OfficeFocusWaitSeconds}
 if($Action -eq 'Run' -and $Suite -eq 'focused'){$request.stages=$Stages}
 if($Suite -eq 'group-sort'){$request.sortHosts=@($SortHosts | Select-Object -Unique);$request.probeWordWorkspace=[bool]$ProbeWordWorkspace}
 if($Suite -eq 'word-appearance'){$request.wordOfficeTheme=$WordOfficeTheme}
 if($Action -eq 'Run'){
  if(Test-Path (Join-Path $directory 'result.json')){throw 'This jobId already has runtime evidence. Use Collect or a fresh jobId.'}
  if((Vm 'fileExistsInGuest' @($guestDirectory+'\result.json')) -eq 'The file exists.'){throw 'Guest runtime evidence already exists; use Collect or a fresh jobId.'}
  if(-not $DeliveryDirectory){$DeliveryDirectory=Join-Path $root ('delivery/beta-'+$version)}
  $installer=Join-Path $DeliveryDirectory "openOfficetab-$version-setup-x64.exe";$archive=Join-Path $DeliveryDirectory "openOfficetab-$version-win-x64.zip"
  foreach($path in $installer,$archive){if(-not(Test-Path $path)){throw 'Build/package both Office payloads before VM Run.'}}
  $request.installerSha256=(Get-FileHash $installer).Hash;$request.packageSha256=(Get-FileHash $archive).Hash
  $request.x86Sha256=(Get-FileHash (Join-Path $root 'dist/x86/openOfficetab.dll')).Hash
  $request.x64Sha256=(Get-FileHash (Join-Path $root 'dist/x64/openOfficetab.dll')).Hash
  if($ResumeFromJobId){
   $priorDirectory=Join-Path $root ('artifacts/runtime-vm/'+$ResumeFromJobId)
   $request.resume=Get-OotRuntimeResume $priorDirectory $ResumeFromJobId ([IO.Path]::GetFullPath($VMX)) $request
  }
  $qa=Join-Path $directory 'qa';New-Item -ItemType Directory -Force "$qa/tests/fixtures","$qa/build"|Out-Null
  foreach($name in 'common.ps1','lifecycle-runtime.ps1','lifecycle-process-runtime.ps1','office-automation-cleanup-runtime.ps1','save-runtime.ps1','save-suite-runtime.ps1','language-runtime.ps1','desktop-install-runtime.ps1','mixed-office-runtime.ps1','powerpoint-live-rename-runtime.ps1','ribbon-icons-runtime.ps1','dense-tabs-runtime.ps1','dense-tabs-process-runtime.ps1','tab-customization-runtime.ps1') {Copy-Item (Join-Path $root "tests/$name") "$qa/tests"}
  Copy-Item (Join-Path $root 'tests/vm/runtime-checkpoint.ps1') "$qa/tests"
  if($Suite -eq 'group-sort'){Copy-Item (Join-Path $root 'tests/group-sort-runtime.ps1') "$qa/tests"}
  foreach($name in 'word-demo.docx','excel-demo.xlsx','powerpoint-demo.pptx'){Copy-Item (Join-Path $root "tests/fixtures/$name") "$qa/tests/fixtures"}
  Compress-Archive -Path "$qa/*" -DestinationPath (Join-Path $directory 'qa.zip') -Force
  $request.qaSha256=(Get-FileHash (Join-Path $directory 'qa.zip')).Hash
 }
 $request|ConvertTo-Json -Depth 8|Set-Content (Join-Path $directory 'request.json') -Encoding UTF8;Push (Join-Path $directory 'request.json') 'request.json'
 try{Start-Worker 'Preflight';$ready=Wait-Report 'preflight.json' 30}catch{
  @{jobId=$JobId;status='blocked';reason='preflight_session_or_transport_unavailable';error=$_.Exception.Message}|ConvertTo-Json|Set-Content (Join-Path $directory 'preflight.json') -Encoding UTF8
  throw
 }
 if(-not $ready.unlocked -or $ready.session -eq 0 -or $ready.officeCount -ne 0 -or $ready.centerCount -ne 0){
  $ready.status='blocked';$ready|Add-Member -NotePropertyName reason -NotePropertyValue 'interactive_desktop_unavailable_or_busy' -Force
  $ready|ConvertTo-Json -Depth 6|Set-Content (Join-Path $directory 'preflight.json') -Encoding UTF8
  throw 'Guest desktop locked, noninteractive, or busy. Resolve the prerequisite and preserve unknown windows; no payloads were uploaded.'
 }
 if($Action -eq 'Preflight'){$ready|ConvertTo-Json -Depth 8;return}
 Confirm-GuestTransport $request
 Host-Phase 'transfer-verified-payloads'
 Push $installer 'setup.exe';Push $archive 'package.zip';Push (Join-Path $directory 'qa.zip') 'qa.zip'
 Start-Worker 'Run';Wait-Report 'result.json' ($TimeoutMinutes*60)|Out-Null
 $result=Collect
 if($result.status -ne 'passed'){throw "VM run $JobId is $($result.status). Evidence: $directory. Use a new jobId and -ResumeFromJobId after resolving the reported stage."}
 Cleanup
 if(-not $KeepVMRunning){[void](Vm 'stop' @('soft'))}
 $result|ConvertTo-Json -Depth 12
}finally{$credential=$null}
