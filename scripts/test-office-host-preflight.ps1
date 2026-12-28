param([string]$ReportPath)
$ErrorActionPreference='Stop'
$processes=@(foreach($process in (Get-Process WINWORD,EXCEL,POWERPNT,openOfficetab.Center -ErrorAction SilentlyContinue)){
 try{
  [pscustomobject]@{name=$process.ProcessName;pid=$process.Id;session=$process.SessionId;startedUtc=$process.StartTime.ToUniversalTime().ToString('o');hasMainWindow=($process.MainWindowHandle -ne 0)}
 }catch{
  [pscustomobject]@{name=$process.ProcessName;pid=$process.Id;identity='unavailable'}
 }
})
$state=[ordered]@{status=$(if($processes.Count){'blocked'}else{'ready'});checkedUtc=[DateTime]::UtcNow.ToString('o');session=(Get-Process -Id $PID).SessionId;processes=$processes}
if($state.session -eq 0){$state.status='blocked';$state.reason='noninteractive-session'}
$json=$state|ConvertTo-Json -Depth 4
if($ReportPath){[IO.File]::WriteAllText([IO.Path]::GetFullPath($ReportPath),$json,[Text.UTF8Encoding]::new($true))}
$json
if($state.status -ne 'ready'){throw 'Host Office preflight blocked. Existing processes (including background instances) were preserved. Review the PID list before restarting tests.'}
