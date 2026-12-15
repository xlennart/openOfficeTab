param([switch]$Repair,[ValidateSet('auto','zh-CN','en','fr-FR','ru-RU','de-DE','ja-JP','ko-KR','es-ES','zh-TW','pt-BR')][string]$Language='auto')
$ErrorActionPreference='Stop'
if($env:OPENOFFICETAB_SETUP_UTF8){[Console]::OutputEncoding=New-Object Text.UTF8Encoding($false);$OutputEncoding=[Console]::OutputEncoding}
. (Join-Path $PSScriptRoot 'localization.ps1')
. (Join-Path $PSScriptRoot 'desktop-context.ps1')
. (Join-Path $PSScriptRoot 'office-architecture.ps1')
if(Invoke-DesktopContextScript -ScriptPath $PSCommandPath -Arguments @{Language=$Language;Repair=[bool]$Repair}){return}
if($Repair){
    & (Join-Path $PSScriptRoot 'install.ps1') -Architecture auto -Language $Language
    Write-Output (Get-OotText '注册已修复，请重新打开 Office。文档、设置和 Office 安全策略保留。' 'Registration repaired. Reopen Office. Documents, settings, and Office security policy are preserved.' 'L''inscription a été réparée. Rouvrez Office. Vos documents, paramètres et stratégies de sécurité Office sont conservés.')
    return
}
$taskRoot=Split-Path $PSScriptRoot -Parent
Initialize-OotArchitecture
$architecture=[OpenOfficeTab.Desktop.Api]::OfficeArchitecture()
$installed=[OpenOfficeTab.Desktop.Api]::RegisteredDll($architecture)
$exists=$installed -and (Test-Path -LiteralPath $installed -PathType Leaf)
$matches=[OpenOfficeTab.Desktop.Api]::MatchesPayload($taskRoot,$architecture)
$hosts=@([OpenOfficeTab.Desktop.Api]::InspectHosts()|ConvertFrom-Json)
[pscustomobject]@{Version='0.3.2-beta.1';Scope='Current desktop user';Architecture=$architecture;DllExists=[bool]$exists;MatchesThisInstaller=[bool]$matches;OfficeProcessCount=@(Get-Process WINWORD,EXCEL,POWERPNT -ErrorAction SilentlyContinue).Count;Hosts=@($hosts);Privacy='No account names, document names, paths, content or raw logs'} | ConvertTo-Json -Depth 4
Write-Output (Get-OotText '若已加载但标签隐藏：在 Office 功能区选择“恢复标签栏与窗口”。' 'If loaded but tabs are hidden, select Recover tabs and windows on the openOfficeTab ribbon.' 'Si le complément est chargé mais que les onglets sont masqués, sélectionnez Rétablir les onglets et les fenêtres dans le ruban openOfficeTab.')
Write-Output (Get-OotText '若注册缺失或 DLL 不匹配：保存并关闭 Office，然后点击安装器的“修复注册”。' 'If registration is missing or the DLL does not match, save and exit Office, then select Repair registration in the installer.' 'Si l''inscription est manquante ou que la DLL diffère, enregistrez vos documents, quittez Office, puis sélectionnez Réparer l''inscription dans le programme d''installation.')
Write-Output (Get-OotText '受保护视图或组织策略可能限制加载；保留 Office 的原生安全提示。' 'Protected View or organizational policy can restrict loading. Keep Office security prompts enabled.' 'Le mode protégé ou une stratégie d''entreprise peut empêcher le chargement. Laissez les avertissements de sécurité Office activés.')
