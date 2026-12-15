param([ValidateSet('auto','x64','x86')][string]$Architecture='auto',[switch]$AllowSideBySideWhileRunning,[ValidateSet('auto','zh-CN','en','fr-FR','ru-RU','de-DE','ja-JP','ko-KR','es-ES','zh-TW','pt-BR')][string]$Language='auto',[string]$HostSelection='Word,Excel,PowerPoint',[switch]$DesktopShortcut,[string]$CenterSource,[switch]$PassThru)
$ErrorActionPreference='Stop'
if($env:OPENOFFICETAB_SETUP_UTF8){[Console]::OutputEncoding=New-Object Text.UTF8Encoding($false);$OutputEncoding=[Console]::OutputEncoding}
. (Join-Path $PSScriptRoot 'localization.ps1')
. (Join-Path $PSScriptRoot 'desktop-context.ps1')
if(Invoke-DesktopContextScript -ScriptPath $PSCommandPath -Arguments @{Language=$Language;Architecture=$Architecture;AllowSideBySideWhileRunning=[bool]$AllowSideBySideWhileRunning;HostSelection=$HostSelection;DesktopShortcut=[bool]$DesktopShortcut;CenterSource=$CenterSource;PassThru=[bool]$PassThru}){return}
. (Join-Path $PSScriptRoot 'desktop-install.ps1')
. (Join-Path $PSScriptRoot 'office-architecture.ps1')
$selected=if($HostSelection -eq 'None'){@()}else{@($HostSelection -split ',')}
if(@($selected | Where-Object {$_ -notin @('Word','Excel','PowerPoint')}).Count){throw 'Select supported Office applications.'}
$maintenance=Enter-OotMaintenance
$stage=$null
try {
$taskRoot=Split-Path $PSScriptRoot -Parent
$running=@(Get-Process WINWORD,EXCEL,POWERPNT -ErrorAction SilentlyContinue)
if($running.Count){
    if(-not $AllowSideBySideWhileRunning){throw (Get-OotText '请先保存文档并退出 Word、Excel、PowerPoint，再运行安装。安装不会关闭你的 Office 窗口。' 'Save your work and fully exit Word, Excel, and PowerPoint before installing. The installer will not close Office windows.' 'Enregistrez votre travail et quittez complètement Word, Excel et PowerPoint avant l''installation. Le programme d''installation ne fermera pas les fenêtres Office.')}
}
$Architecture=Resolve-OotInstallArchitecture $Architecture
if([IntPtr]::Size -ne 8){throw (Get-OotText '请通过 Install.cmd 在 64 位 PowerShell 中运行安装。' 'Use Install.cmd to install from 64-bit PowerShell.' 'Utilisez Install.cmd pour lancer l''installation avec PowerShell 64 bits.')}
$stage='install-center'
if($CenterSource -and -not(Test-Path -LiteralPath $CenterSource -PathType Leaf)){throw [IO.FileNotFoundException]::new()}
$stage='install-payload'
$source=Join-Path $taskRoot "dist\$Architecture\openOfficetab.dll"
if(-not (Test-Path -LiteralPath $source)){throw (Get-OotText "找不到插件：{path}" "Add-in not found: {path}" "Complément introuvable : {path}" -Values @{path=$source})}
if([OpenOfficeTab.Desktop.Api]::ExecutableArchitecture($source) -ne $Architecture){throw (Get-OotText '插件文件位数与 Office 不匹配，未执行注册。' 'The add-in file architecture does not match Office. Registration was not performed.' 'L''architecture du complément ne correspond pas à celle d''Office. L''inscription a été annulée.')}
$sourceHash=(Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash
$buildHash=$sourceHash.Substring(0,12).ToLowerInvariant()
$destination=Join-Path $env:LOCALAPPDATA "openOfficetab\bin\0.3.2-beta.1-$buildHash\$Architecture"
Assert-OotNoReparse (Join-Path $env:LOCALAPPDATA 'openOfficetab')
New-Item -ItemType Directory -Force $destination | Out-Null
$installed=Join-Path $destination 'openOfficetab.dll'
if(Test-Path -LiteralPath $installed){
    if((Get-FileHash -LiteralPath $installed -Algorithm SHA256).Hash -ne $sourceHash){throw 'Existing version directory contains a different DLL; installation stopped.'}
}else{
    Copy-Item -LiteralPath $source -Destination $installed
    Unblock-File -LiteralPath $installed
}
$stage='install-registration'
$regsvr=Join-Path $env:WINDIR ($(if($Architecture -eq 'x64'){'System32'}else{'SysWOW64'})+'\regsvr32.exe')
$process=Start-Process -FilePath $regsvr -ArgumentList @('/s','/n','/i:user',('"'+$installed+'"')) -WindowStyle Hidden -Wait -PassThru
if($process.ExitCode -ne 0){throw (Get-OotText "插件注册失败，退出码 {code}。" "Add-in registration failed with exit code {code}." "Échec de l'inscription du complément (code {code})." -Values @{code=$process.ExitCode})}
$results=foreach($app in 'Word','Excel','PowerPoint'){
    $key="HKCU:\Software\Microsoft\Office\$app\Addins\openOfficetab.Connect"
    Set-ItemProperty -LiteralPath $key -Name LoadBehavior -Value $(if($app -in $selected){3}else{0}) -Type DWord
    $entry=Get-ItemProperty -LiteralPath $key
    if($entry.LoadBehavior -ne $(if($app -in $selected){3}else{0})){throw (Get-OotText "{app} 自动加载注册未通过。" "Automatic loading registration could not be verified for {app}." "Impossible de vérifier le chargement automatique pour {app}." -Values @{app=$app})}
    [pscustomobject]@{Application=$app;LoadBehavior=$entry.LoadBehavior}
}
$stage='install-center'
$integration=Install-OotDesktop -TaskRoot $taskRoot -SourceDll $source -Architecture $Architecture -CenterSource $CenterSource -DesktopShortcut:$DesktopShortcut
$stage=$null
if($PassThru){return $integration}
if($integration.integrationWarnings.Count){
    Write-Warning (Get-OotText '安装已完成，但部分系统集成未配置成功。可从 Office 功能区打开管理中心查看诊断。' 'Installation finished, but some system integrations could not be configured. Open the management center from the Office ribbon to review diagnostics.' 'L''installation est terminée, mais certaines intégrations système ont échoué. Ouvrez le centre de gestion depuis le ruban Office pour consulter les diagnostics.')
}
Write-Host (Get-OotText "openOfficeTab 0.3.2-beta.1 已安装到：{path}" "openOfficeTab 0.3.2-beta.1 installed to: {path}" "openOfficeTab 0.3.2-beta.1 a été installé dans : {path}" -Values @{path=$installed})
$results | Format-Table
Write-Host (Get-OotText '重新打开 Office 后，标签会出现在功能区下方。可从 openOfficeTab 功能区隐藏、设置或恢复窗口。' 'Reopen Office to see tabs below the ribbon. Use the openOfficeTab ribbon to configure, hide, or recover tabs and windows.' 'Rouvrez Office pour afficher les onglets sous le ruban. Le ruban openOfficeTab permet de les configurer, de les masquer ou de restaurer les fenêtres.')
} catch {
    if($stage){$_.Exception.GetBaseException().Data['OotInstallStage']=$stage}
    throw
} finally {$maintenance.ReleaseMutex();$maintenance.Dispose()}
