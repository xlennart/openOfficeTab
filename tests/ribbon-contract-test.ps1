param([ValidateSet('x64','x86')][string]$Architecture='x64',[string]$OutputDirectory)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
if(-not $OutputDirectory){$OutputDirectory=Join-Path $root ('artifacts/ribbon-contract-'+$Architecture+'-'+[guid]::NewGuid().ToString('N'))}
New-Item -ItemType Directory -Force $OutputDirectory|Out-Null
$exe=Join-Path $OutputDirectory 'ribbon-contract.exe'
$platform=if($Architecture -eq 'x64'){'x64'}else{'x86'}
& "$env:WINDIR/Microsoft.NET/Framework64/v4.0.30319/csc.exe" /nologo ("/platform:"+$platform) ("/out:"+$exe) /reference:System.Xml.Linq.dll /reference:System.Web.Extensions.dll (Join-Path $PSScriptRoot 'ribbon-contract.cs')
if($LASTEXITCODE -ne 0){throw 'Ribbon contract probe compilation failed.'}
& $exe (Join-Path $root "dist/$Architecture/openOfficetab.dll") $OutputDirectory
if($LASTEXITCODE -ne 0){throw 'Ribbon XML or callback contract failed.'}
