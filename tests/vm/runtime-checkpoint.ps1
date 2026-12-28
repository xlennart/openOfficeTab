function Get-OotRuntimeKey($Identity) {
 $bytes=[Text.Encoding]::UTF8.GetBytes(($Identity|ConvertTo-Json -Depth 8 -Compress))
 $sha=[Security.Cryptography.SHA256]::Create()
 try{return [BitConverter]::ToString($sha.ComputeHash($bytes)).Replace('-','')}finally{$sha.Dispose()}
}

function Get-OotRuntimeStageKey([string]$Root,[string]$Label,[string]$File,[string[]]$Arguments,[string]$EnvironmentKey) {
 if(!$EnvironmentKey -or $Label -notmatch '^(automation-cleanup|tab-customization-(Word|Excel|PowerPoint)|lifecycle-(Word|Excel|PowerPoint)|save|ribbon-icons|dense-(Word|Excel|PowerPoint)|mixed-office(-automatic)?|powerpoint-live-rename|group-sort-(Word|Excel|PowerPoint))$'){return}
 $paths=@($File,(Join-Path $Root 'tests/common.ps1'),$PSCommandPath)
 switch -Wildcard ($Label){
  'dense-*' {$paths+=Join-Path $Root 'tests/dense-tabs-runtime.ps1'}
  'lifecycle-*' {$paths+=Join-Path $Root 'tests/lifecycle-runtime.ps1'}
  'save' {$paths+=Join-Path $Root 'tests/save-runtime.ps1'}
 }
 foreach($name in 'word-demo.docx','excel-demo.xlsx','powerpoint-demo.pptx'){$paths+=Join-Path $Root ('tests/fixtures/'+$name)}
 $inputs=@($paths|ForEach-Object {[ordered]@{name=[IO.Path]::GetFileName($_);sha256=(Get-FileHash -LiteralPath $_).Hash}})
 $argsKey=@($Arguments|ForEach-Object {$_.Replace($Root,'<package>')})
 return Get-OotRuntimeKey ([ordered]@{schema=1;environment=$EnvironmentKey;stage=$Label;inputs=$inputs;arguments=$argsKey})
}

function Read-OotRuntimeCheckpoint([string]$Directory,[string]$PreviousJobId,[string]$Vmx,[hashtable]$Request,[string]$FileName='resume-checkpoint.json') {
 $priorRequestPath=Join-Path $Directory 'request.json'
 $checkpoint=Get-Content -LiteralPath (Join-Path $Directory $FileName) -Raw -Encoding UTF8|ConvertFrom-Json
 $prior=Get-Content -LiteralPath $priorRequestPath -Raw -Encoding UTF8|ConvertFrom-Json
 $report=$checkpoint.report
 if($checkpoint.schema -ne 1 -or $checkpoint.vmx -ne $Vmx -or $prior.jobId -ne $PreviousJobId -or $report.jobId -ne $PreviousJobId -or
    $report.operationId -notmatch '^[a-f0-9]{32}$' -or $checkpoint.requestSha256 -ne (Get-FileHash -LiteralPath $priorRequestPath).Hash){throw 'Prior runtime checkpoint identity is invalid.'}
 foreach($field in 'version','installerSha256','packageSha256','x86Sha256','x64Sha256'){
  if(!$Request[$field] -or $prior.$field -ne $Request[$field] -or $report.$field -ne $Request[$field]){throw "Prior runtime checkpoint does not match the current $field."}
 }
 return $report
}

function Get-OotRuntimeResume([string]$Directory,[string]$PreviousJobId,[string]$Vmx,[hashtable]$Request) {
 $report=Read-OotRuntimeCheckpoint $Directory $PreviousJobId $Vmx $Request
 if($report.architecture -ne 'x86' -or $report.environmentKey -notmatch '^[A-F0-9]{64}$'){throw 'Prior runtime checkpoint has no verified x86 environment.'}
 $stages=@(foreach($stage in $report.stages){
  if($stage.status -notin @('passed','reused') -or $stage.exitCode -ne 0 -or $stage.resumeKey -notmatch '^[A-F0-9]{64}$' -or !$stage.pid -or !$stage.startedUtc){continue}
  $origin=if($stage.status -eq 'reused'){$stage.originJobId}else{$PreviousJobId}
  if($origin -notmatch '^[A-Za-z0-9][A-Za-z0-9._-]{0,95}$'){throw 'Prior stage has no original job identity.'}
  @{name=$stage.name;resumeKey=$stage.resumeKey;pid=$stage.pid;startedUtc=$stage.startedUtc;originJobId=$origin}
 })
 if(!$stages.Count){throw 'Prior runtime checkpoint does not contain reusable stages.'}
 return @{jobId=$PreviousJobId;operationId=$report.operationId;environmentKey=$report.environmentKey;stages=$stages}
}

function Find-OotRuntimeStage($Resume,[string]$Label,[string]$ResumeKey,[string]$EnvironmentKey) {
 if(!$Resume -or !$ResumeKey -or $Resume.environmentKey -ne $EnvironmentKey){return}
 $matches=@($Resume.stages|Where-Object {$_.name -eq $Label -and $_.resumeKey -eq $ResumeKey})
 if($matches.Count -eq 1){return $matches[0]}
}

function Get-OotFocusedStages([string[]]$Stages) {
 $pattern='^(automation-cleanup|tab-customization-(Word|Excel|PowerPoint)|lifecycle-(Word|Excel|PowerPoint)|save|language|ribbon-icons|dense-(Word|Excel|PowerPoint)|mixed-office(-automatic)?|powerpoint-live-rename|center-entry-and-exit|repair|maintenance)$'
 if(!$Stages.Count -or @($Stages|Where-Object {$_ -notmatch $pattern}).Count){throw 'Focused validation requires a nonempty list of valid affected stages (-Stages).'}
 return @($Stages|Select-Object -Unique)
}

function Get-OotGuestInterruption([datetime]$Now,[datetime]$LastHeartbeat,[int]$Misses,[datetime]$Deadline,[int]$StallSeconds) {
 if($Misses -ge 2){return 'guest_transport_unavailable'}
 if($Now -ge $Deadline){return 'job_deadline_exceeded'}
 if($StallSeconds -gt 0 -and ($Now-$LastHeartbeat).TotalSeconds -ge $StallSeconds){return 'guest_heartbeat_stalled'}
}
