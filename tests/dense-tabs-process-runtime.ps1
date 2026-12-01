param([ValidateSet('Word','Excel','PowerPoint')][string]$HostName='Word',[ValidateSet('x64','x86')][string]$Architecture='x64',[ValidateSet(16,40)][int]$DocumentCount=16)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
. (Join-Path $PSScriptRoot 'common.ps1')
$run=Join-Path $root ('artifacts/dense-process-'+[guid]::NewGuid().ToString('N'));New-Item -ItemType Directory $run|Out-Null
$file=Join-Path $run 'result.json'
$start=[Diagnostics.ProcessStartInfo]::new('powershell.exe')
$start.Arguments='-NoProfile -ExecutionPolicy Bypass -File "'+(Join-Path $PSScriptRoot 'dense-tabs-runtime.ps1')+'" -HostName '+$HostName+' -Architecture '+$Architecture+' -DocumentCount '+$DocumentCount+' -DeferProcessExitCheck -ResultFile "'+$file+'"'
$start.UseShellExecute=$false;$start.CreateNoWindow=$true;$start.RedirectStandardOutput=$true;$start.RedirectStandardError=$true
$child=[Diagnostics.Process]::Start($start);$stdout=$child.StandardOutput.ReadToEndAsync();$stderr=$child.StandardError.ReadToEndAsync()
if(-not $child.WaitForExit(180000)){throw ('Dense automation timed out; client and Office retained: '+$run)}
[IO.File]::WriteAllText((Join-Path $run 'client.log'),$stdout.GetAwaiter().GetResult());[IO.File]::WriteAllText((Join-Path $run 'client.error'),$stderr.GetAwaiter().GetResult())
if($child.ExitCode -ne 0){throw ('Dense child did not pass; inspect '+$run)}
$report=Get-Content $file -Raw|ConvertFrom-Json
if($report.status -notin @('passed','client_completed')){throw 'Unexpected dense child state.'}
$exited=Wait-OotOfficeProcessExit -ProcessId $report.pid -ProcessStartUtc ([datetime]$report.processStartUtc) -TimeoutMilliseconds 15000
$report.processExited=$exited;$report|Add-Member processExitedAfterHarness $exited -Force
$report.status=if($exited){'passed'}else{'failed'}
$report|ConvertTo-Json -Depth 12|Set-Content $file -Encoding UTF8
$report|ConvertTo-Json -Depth 12|Set-Content (Join-Path $report.evidenceDirectory 'result.json') -Encoding UTF8
if(-not $exited){throw 'Office remains after dense automation client exit.'}
$file
