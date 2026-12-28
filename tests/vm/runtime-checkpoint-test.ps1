$ErrorActionPreference='Stop'
. (Join-Path $PSScriptRoot 'runtime-checkpoint.ps1')

function Assert-That($Value,[string]$Message){if(!$Value){throw $Message}}
function Expect-Rejection([scriptblock]$Run,[string]$Reason){
 try{& $Run|Out-Null}catch{if($_.Exception.Message.Contains($Reason)){return};throw}
 throw "Expected rejection: $Reason"
}

$temp=[IO.Path]::GetFullPath([IO.Path]::GetTempPath()).TrimEnd([IO.Path]::DirectorySeparatorChar)
$scratch=Join-Path $temp ('oot-runtime-checkpoint-test-'+[guid]::NewGuid().ToString('N'))
[void][IO.Directory]::CreateDirectory((Join-Path $scratch 'tests/fixtures'))
try{
 $tests=Join-Path $scratch 'tests'
 foreach($name in 'common.ps1','mixed-office-runtime.ps1','dense-tabs-process-runtime.ps1','dense-tabs-runtime.ps1','fixtures/word-demo.docx','fixtures/excel-demo.xlsx','fixtures/powerpoint-demo.pptx'){
  Set-Content -LiteralPath (Join-Path $tests $name) -Value $name
 }
 $pool=Join-Path $tests 'mixed-office-runtime.ps1';$dense=Join-Path $tests 'dense-tabs-process-runtime.ps1'
 $environment='A'*64;$arguments=@('-Architecture','x86')
 $mixedKey=Get-OotRuntimeStageKey $scratch 'mixed-office' $pool $arguments $environment
 $denseKey=Get-OotRuntimeStageKey $scratch 'dense-Word' $dense $arguments $environment
 Assert-That ($mixedKey -match '^[A-F0-9]{64}$') 'Independent stage has no evidence key.'
 Assert-That (!(Get-OotRuntimeStageKey $scratch 'repair' $pool $arguments $environment)) 'Repair must get a fresh run.'
 Assert-That (!(Get-OotRuntimeStageKey $scratch 'language' $pool $arguments $environment)) 'Language must run with its open fixtures.'
 Assert-That ($mixedKey -ne (Get-OotRuntimeStageKey $scratch 'mixed-office' $pool ($arguments+@('-FocusWaitSeconds','90')) $environment)) 'Driver arguments must distinguish evidence.'
 Assert-That ($mixedKey -ne (Get-OotRuntimeStageKey $scratch 'mixed-office' $pool $arguments ('B'*64))) 'Different guest environment reused evidence.'
 Add-Content -LiteralPath (Join-Path $tests 'dense-tabs-runtime.ps1') -Value 'updated child driver'
 Assert-That ($denseKey -ne (Get-OotRuntimeStageKey $scratch 'dense-Word' $dense $arguments $environment)) 'A child-driver edit escaped invalidation.'
 Assert-That ($mixedKey -eq (Get-OotRuntimeStageKey $scratch 'mixed-office' $pool $arguments $environment)) 'An unrelated child-driver edit invalidated this stage.'
 Add-Content -LiteralPath (Join-Path $tests 'fixtures/word-demo.docx') -Value 'updated fixture'
 Assert-That ($mixedKey -ne (Get-OotRuntimeStageKey $scratch 'mixed-office' $pool $arguments $environment)) 'A fixture edit escaped invalidation.'

 $candidate=@{version='0.3.3';installerSha256='1'*64;packageSha256='2'*64;x86Sha256='3'*64;x64Sha256='4'*64}
 $prior=$candidate.Clone();$prior.jobId='previous-qa'
 $requestPath=Join-Path $scratch 'request.json'
 $prior|ConvertTo-Json|Set-Content -LiteralPath $requestPath
 $report=$prior.Clone();$report.status='running';$report.operationId='a'*32;$report.architecture='x86';$report.environmentKey=$environment
 $report.stages=@(
  @{name='mixed-office';status='passed';exitCode=0;resumeKey=$mixedKey;pid=12;startedUtc='2026-01-01T00:00:00Z'},
  @{name='dense-Word';status='reused';exitCode=0;resumeKey=$denseKey;pid=13;startedUtc='2026-01-01T00:00:00Z';originJobId='first-qa'},
  @{name='mixed-office-automatic';status='blocked';exitCode=1;resumeKey=$mixedKey;pid=14;startedUtc='2026-01-01T00:00:00Z'}
 )
 $vm='D:\VMs\fixed.vmx'
 $record=@{schema=1;vmx=$vm;requestSha256=(Get-FileHash -LiteralPath $requestPath).Hash;report=$report}
 $record|ConvertTo-Json -Depth 8|Set-Content -LiteralPath (Join-Path $scratch 'resume-checkpoint.json')
 $resume=Get-OotRuntimeResume $scratch 'previous-qa' $vm $candidate
 Assert-That ($resume.stages.Count -eq 2) 'A blocked stage entered resume evidence.'
 Assert-That ((Find-OotRuntimeStage $resume 'mixed-office' $mixedKey $environment).originJobId -eq 'previous-qa') 'Original stage identity was lost.'
 Assert-That ((Find-OotRuntimeStage $resume 'dense-Word' $denseKey $environment).originJobId -eq 'first-qa') 'Reused origin was replaced with a later job.'
 Assert-That (!(Find-OotRuntimeStage $resume 'mixed-office' $mixedKey ('B'*64))) 'Resume accepted a changed environment.'
 Assert-That (!(Find-OotRuntimeStage $resume 'mixed-office-automatic' $mixedKey $environment)) 'Resume accepted a blocked stage.'
 $changed=$candidate.Clone();$changed.installerSha256='5'*64
 Expect-Rejection {Get-OotRuntimeResume $scratch 'previous-qa' $vm $changed} 'installerSha256'
 Expect-Rejection {Get-OotRuntimeResume $scratch 'previous-qa' 'D:\VMs\different.vmx' $candidate} 'identity'
 Add-Content -LiteralPath $requestPath -Value ' '
 Expect-Rejection {Get-OotRuntimeResume $scratch 'previous-qa' $vm $candidate} 'identity'
 $selected=@(Get-OotFocusedStages @('lifecycle-Word','lifecycle-Word','maintenance'))
 Assert-That (($selected -join ',') -eq 'lifecycle-Word,maintenance') 'Focused stages did not preserve the requested scope.'
 Expect-Rejection {Get-OotFocusedStages @('lifecycle-Word','unknown')} 'valid affected stages'
 $now=[datetime]'2026-01-01T00:10:00Z'
 $deadline=$now.AddMinutes(5)
 Assert-That (!(Get-OotGuestInterruption $now $now 1 $deadline 90)) 'A single transfer miss stopped the job.'
 Assert-That ((Get-OotGuestInterruption $now $now 2 $deadline 90) -eq 'guest_transport_unavailable') 'Repeated transfer errors did not stop the job.'
 Assert-That ((Get-OotGuestInterruption $now ($now.AddSeconds(-90)) 0 $deadline 90) -eq 'guest_heartbeat_stalled') 'A stale heartbeat did not stop the job.'
 Assert-That ((Get-OotGuestInterruption $now $now 0 $now 90) -eq 'job_deadline_exceeded') 'A fresh heartbeat hid the overall deadline.'
 'PASS: checkpoint identity and reuse, focused scope, and deadline, heartbeat and transport interruption detection.'
}finally{
 $resolved=(Resolve-Path -LiteralPath $scratch).Path
 if([IO.Path]::GetDirectoryName($resolved) -ne $temp -or [IO.Path]::GetFileName($resolved) -notmatch '^oot-runtime-checkpoint-test-[a-f0-9]{32}$'){throw 'Unsafe fixture cleanup path.'}
 Remove-Item -LiteralPath $resolved -Recurse -Force
}
