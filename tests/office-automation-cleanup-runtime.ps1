param([ValidateSet('x64','x86')][string]$Architecture='x64',[ValidateSet('all','empty','preserve')][string]$Case='all')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
. (Join-Path $root 'scripts/desktop-context.ps1')
if(Invoke-DesktopContextScript -ScriptPath $PSCommandPath -Arguments @{Architecture=$Architecture;Case=$Case}){return}
. (Join-Path $PSScriptRoot 'common.ps1')
. (Join-Path $root 'scripts/office-architecture.ps1');Initialize-OotArchitecture
if(Get-Process WINWORD,EXCEL,POWERPNT -ErrorAction SilentlyContinue){throw 'Existing Office processes preserved.'}
$run=Join-Path $root ('artifacts/automation-cleanup-'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory $run|Out-Null
$rows=@();$failure=$null
try{
 if($Case -ne 'preserve'){foreach($hostName in 'Word','Excel','PowerPoint'){
  $app=$null;$processId=0;$started=$null;$cleanup=$null;$injected=$false;$quitRequested=$false
  try{
   $app=New-Object -ComObject ($hostName+'.Application')
   $name=@{Word='WINWORD';Excel='EXCEL';PowerPoint='POWERPNT'}[$hostName]
   $process=@(Get-Process $name)
   if($process.Count -ne 1){throw 'Ambiguous new automation process.'}
   $processId=$process[0].Id;$started=$process[0].StartTime.ToUniversalTime()
   $modules=@([OpenOfficeTab.Desktop.Api]::ModulePaths($processId)|Where-Object {[IO.Path]::GetFileName($_) -eq 'openOfficetab.dll'})
   if($modules.Count -ne 1 -or (Get-FileHash $modules[0]).Hash -ne (Get-FileHash (Join-Path $root "dist/$Architecture/openOfficetab.dll")).Hash){throw 'Actual add-in payload mismatch.'}
   $guard=Stop-OotOwnedEmptyOffice -HostName $hostName -ProcessId $processId -ProcessStartUtc $started.AddSeconds(1)
   if($guard.status -ne 'preserved' -or $guard.reason -ne 'identity-mismatch'){throw 'PID/start-time guard did not preserve the process.'}
   throw 'OOT_INJECTED_AUTOMATION_FAILURE'
  }catch{if($_.Exception.Message -eq 'OOT_INJECTED_AUTOMATION_FAILURE'){$injected=$true}else{throw}}
  finally{
   # Excel may defer publishing its application in the running object table.
   # Quit through the owned automation object while its reference is valid.
   if($injected -and $app){
    try{Invoke-OotOfficeQuit -Application $app -HostName $hostName;$quitRequested=$true}catch{}
   }
   # Multiple variables can alias one RCW. Terminal cleanup must tolerate the
   # already-disconnected alias without skipping the remaining cleanup path.
   Release-OotOfficeReferences @($app,$app);$app=$null
   [GC]::Collect();[GC]::WaitForPendingFinalizers()
   if($processId){
    if($injected -and (Wait-OotOfficeProcessExit -ProcessId $processId -ProcessStartUtc $started)){
     $reason=if($quitRequested){'owned-normal-quit'}else{'exited-after-owned-quit-attempt'}
     $cleanup=@{status='passed';reason=$reason;pid=$processId}
    }else{
     $cleanup=Stop-OotOwnedEmptyOffice -HostName $hostName -ProcessId $processId -ProcessStartUtc $started
    }
   }
  }
  $rows+=@{host=$hostName;pid=$processId;startedUtc=$started.ToString('o');failureInjected=$injected;identityGuardPassed=$true;duplicateReferenceRelease=$true;cleanup=$cleanup}
  if(-not $injected -or $cleanup.status -ne 'passed' -or -not (Wait-OotOfficeProcessExit -ProcessId $processId -ProcessStartUtc $started)){throw 'Injected-failure cleanup did not exit Office.'}
 }}
 # An unsaved document must survive the empty-process cleanup path. Only its
 # owner subsequently discards this exact generated marker using Word's ref ABI.
 if($Case -ne 'empty'){
 $app=$null;$documents=$null;$document=$null;$range=$null;$processId=0
 try{
  $app=New-Object -ComObject Word.Application;$process=Get-Process WINWORD
  $processId=$process.Id;$started=$process.StartTime.ToUniversalTime()
  @{host='Word';pid=$processId;startedUtc=$started.ToString('o');marker='OOT_OWNED_CLEANUP_REGRESSION'}|ConvertTo-Json|Set-Content (Join-Path $run 'owned-document.json') -Encoding UTF8
  $documents=$app.Documents;$document=$documents.Add();$range=$document.Content
  $range.Text='OOT_OWNED_CLEANUP_REGRESSION'
  $guard=Stop-OotOwnedEmptyOffice -HostName Word -ProcessId $processId -ProcessStartUtc $started
  if($guard.status -ne 'preserved' -or $documents.Count -ne 1 -or $range.Text.Trim() -ne 'OOT_OWNED_CLEANUP_REGRESSION'){throw 'Nonempty document was not preserved.'}
  $document.Close(0)
  Invoke-OotOfficeQuit -Application $app -HostName Word -WordSaveChanges 0
 }finally{
  Release-OotOfficeReferences @($range,$document,$documents,$app)
  $range=$null;$document=$null;$documents=$null;$app=$null
  [GC]::Collect();[GC]::WaitForPendingFinalizers()
 }
 $exited=Wait-OotOfficeProcessExit -ProcessId $processId -ProcessStartUtc $started
 $rows+=@{host='Word';case='preserve-unsaved-then-owned-ref-quit';pid=$processId;startedUtc=$started.ToString('o');documentPreserved=$true;processExited=$exited}
 if(-not $exited){throw 'Word ref-parameter Quit did not exit.'}
 }
}catch{$failure=$_.Exception.Message}
finally{
 @{status=$(if($failure){'failed'}else{'passed'});error=$failure;architecture=$Architecture;checks=$rows}|ConvertTo-Json -Depth 6|Set-Content (Join-Path $run 'result.json') -Encoding UTF8
}
Write-Output $run
if($failure){throw $failure}
