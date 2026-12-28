$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent;$testRoot=Join-Path $root ('artifacts/vm-runner-test-'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force $testRoot,(Join-Path $testRoot 'guest')|Out-Null
$vmx=Join-Path $testRoot 'fixture.vmx';[IO.File]::WriteAllText($vmx,'offline fixture')
$stub=Join-Path $testRoot 'vmrun-stub.exe'
& "$env:WINDIR\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /target:exe ("/out:"+$stub) /reference:System.Web.Extensions.dll (Join-Path $PSScriptRoot 'vm/vmrun-stub.cs')
if($LASTEXITCODE -ne 0){throw 'VM protocol double compilation failed.'}
$secret=[Security.SecureString]::new();foreach($character in 'unused-test-value'.ToCharArray()){$secret.AppendChar($character)}
$credentialPath=Join-Path $testRoot 'credential.xml'
[pscredential]::new('offline-test',$secret)|Export-Clixml $credentialPath;$secret.Dispose()
$oldRoot=$env:OOT_VM_TEST_ROOT;$oldVMX=$env:OOT_VM_TEST_VMX
$env:OOT_VM_TEST_ROOT=$testRoot;$env:OOT_VM_TEST_VMX=$vmx
$jobId='vm-runner-offline-'+[guid]::NewGuid().ToString('N')
$arguments=@{JobId=$jobId;VMX=$vmx;Vmrun=$stub;CredentialPath=$credentialPath}
try{
 $fixtureRoot=Join-Path $testRoot 'host'
 New-Item -ItemType Directory -Force "$fixtureRoot/scripts","$fixtureRoot/desktop","$fixtureRoot/dist/x86","$fixtureRoot/dist/x64","$fixtureRoot/tests/vm","$fixtureRoot/tests/fixtures","$fixtureRoot/delivery"|Out-Null
 Copy-Item "$root/scripts/test-office-x86-vm.ps1" "$fixtureRoot/scripts"
 Copy-Item "$root/desktop/package.json" "$fixtureRoot/desktop"
 Copy-Item "$root/tests/vm/*.ps1" "$fixtureRoot/tests/vm"
 Copy-Item "$root/tests/*.ps1" "$fixtureRoot/tests"
 Copy-Item "$root/tests/fixtures/*-demo.*" "$fixtureRoot/tests/fixtures"
 # Stub host availability without opening Office or depending on the desktop session.
 '[CmdletBinding()]param([string]$ReportPath); if(Test-Path (Join-Path $env:OOT_VM_TEST_ROOT "host-blocked")){throw "Fixture host Office busy"}; Set-Content -LiteralPath $ReportPath "ready"' |
  Set-Content "$fixtureRoot/scripts/test-office-host-preflight.ps1" -Encoding UTF8
 $version=(Get-Content "$fixtureRoot/desktop/package.json" -Raw|ConvertFrom-Json).version
 foreach($path in "dist/x86/openOfficetab.dll","dist/x64/openOfficetab.dll","delivery/openOfficetab-$version-setup-x64.exe","delivery/openOfficetab-$version-win-x64.zip"){
  Set-Content -LiteralPath (Join-Path $fixtureRoot $path) "offline fixture $path"
 }
 $runner=Join-Path $fixtureRoot 'scripts/test-office-x86-vm.ps1'
 & $runner -Action Preflight @arguments|Out-Null
 & $runner -Action Preflight @arguments|Out-Null
 # Reusing a completed cleanup receipt must not launch the now-deleted job.
 & $runner -Action Cleanup @arguments|Out-Null
 & $runner -Action Cleanup @arguments|Out-Null
 & $runner -Action Shutdown @arguments|Out-Null
 if(-not(Test-Path (Join-Path $testRoot 'normal-shutdown.txt'))){throw 'Normal shutdown was not requested.'}
 $transfers=Join-Path $testRoot 'transfers.log'
 $operations=Join-Path $testRoot 'operations.log'
 $setupArgs=@{VMX=$vmx;Vmrun=$stub;CredentialPath=$credentialPath;DeliveryDirectory=(Join-Path $fixtureRoot 'delivery');KeepVMRunning=$true}
 $before=(Get-Item $operations).Length
 try{& $runner -Action Run -JobId 'missing-scope' @setupArgs|Out-Null;throw 'Scope validation was bypassed.'}catch{if($_.Exception.Message -notmatch 'valid affected stages'){throw}}
 $blockedFlag=Join-Path $testRoot 'host-blocked';New-Item -ItemType File $blockedFlag|Out-Null
 try{& $runner -Action Run -JobId 'host-busy' -Stages 'lifecycle-Word' @setupArgs|Out-Null;throw 'Host preflight was bypassed.'}catch{if($_.Exception.Message -ne 'Fixture host Office busy'){throw}}
 Remove-Item -LiteralPath $blockedFlag
 if((Get-Item $operations).Length -ne $before){throw 'Guest contacted before scope and host readiness were confirmed.'}
 Clear-Content $transfers
 $result=& $runner -Action Run -JobId 'targeted' -Stages 'lifecycle-Word' @setupArgs|ConvertFrom-Json
 if($result.status -ne 'passed' -or ($result.requestedStages -join ',') -ne 'lifecycle-Word'){throw 'Focused request/result mismatch.'}
 $order=(Get-Content $transfers -Raw) -replace '\r',''
 if($order -notmatch 'Preflight\nProbe\nsetup.exe\npackage.zip\nqa.zip\nRun'){throw 'Guest probe did not precede all candidate uploads.'}
 if(!(Test-Path "$fixtureRoot/artifacts/runtime-vm/targeted/probe-checkpoint.json")){throw 'Probe checkpoint missing.'}
 Clear-Content $transfers
 $corruptFlag=Join-Path $testRoot 'corrupt-probe';New-Item -ItemType File $corruptFlag|Out-Null
 try{& $runner -Action Run -JobId 'bad-probe' -Stages 'lifecycle-Word' @setupArgs|Out-Null;throw 'Corrupt probe was accepted.'}catch{if($_.Exception.Message -notmatch 'evidence hash mismatch'){throw}}
 Remove-Item -LiteralPath $corruptFlag
 if((Get-Content $transfers -Raw) -match 'setup.exe|package.zip|qa.zip'){throw 'Candidate upload continued after a bad probe.'}
 New-Item -ItemType File (Join-Path $testRoot 'miss-polls')|Out-Null
 try{& $runner -Action Run -JobId 'interrupted' -Stages 'lifecycle-Word','tab-customization-Word' @setupArgs|Out-Null;throw 'Transport interruption was ignored.'}catch{if($_.Exception.Message -notmatch 'guest_transport_unavailable'){throw}}
 $interruptedRoot=Join-Path $fixtureRoot 'artifacts/runtime-vm/interrupted'
 $interrupted=Get-Content "$interruptedRoot/interruption.json" -Raw|ConvertFrom-Json
 $partial=Get-Content "$interruptedRoot/result.json" -Raw|ConvertFrom-Json
 . (Join-Path $root 'tests/vm/runtime-checkpoint.ps1')
 $inputs=Get-Content "$interruptedRoot/request.json" -Raw|ConvertFrom-Json
 $resume=Get-OotRuntimeResume $interruptedRoot 'interrupted' $vmx @{version=$inputs.version;installerSha256=$inputs.installerSha256;packageSha256=$inputs.packageSha256;x86Sha256=$inputs.x86Sha256;x64Sha256=$inputs.x64Sha256}
 if($interrupted.activeStage -ne 'tab-customization-Word' -or ($interrupted.retainedStages -join ',') -ne 'lifecycle-Word' -or
    $partial.status -ne 'running' -or $resume.stages.Count -ne 1 -or $resume.stages[0].originJobId -ne 'interrupted'){throw 'Interruption did not preserve the completed stage and last report.'}
 # An unexpected executor replacement must be preserved, rather than erased.
 $executor=Join-Path $testRoot 'guest/C_/OOT-QA/office-runtime-executor.ps1';[IO.File]::WriteAllText($executor,'third-party fixture')
 $rejected=$false
 try{& $runner -Action Preflight @arguments|Out-Null}catch{if($_.Exception.Message -notmatch 'ownership/hash changed'){throw};$rejected=$true}
 if(-not $rejected -or [IO.File]::ReadAllText($executor) -ne 'third-party fixture'){throw 'Executor ownership guard failed.'}
 Write-Output 'VM runner protocol passed: negative existence, no-overwrite transfers, repeated preflight, idempotent cleanup, normal shutdown, executor ownership, focused routing, probe ordering and integrity, and checkpoint retention on interruption.'
}finally{$env:OOT_VM_TEST_ROOT=$oldRoot;$env:OOT_VM_TEST_VMX=$oldVMX}
