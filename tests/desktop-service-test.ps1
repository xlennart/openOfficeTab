param()
$ErrorActionPreference='Stop'
$ootRoot=Split-Path $PSScriptRoot -Parent
$ootOutput=Join-Path $ootRoot ('artifacts\desktop-service-test-'+[guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force $ootOutput | Out-Null
$ootCompiler=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'
$ootSources=@(Get-ChildItem (Join-Path $ootRoot 'desktop\service') -Filter '*.cs'|ForEach-Object FullName)+@((Join-Path $PSScriptRoot 'desktop-service-test.cs'))
$ootTest=Join-Path $ootOutput 'service-test.exe'
$ootCatalogRoot=Join-Path $ootRoot 'desktop/src'
$ootLanguageList=Join-Path $ootCatalogRoot 'languages.json'
$ootLanguageResources=@("/resource:$ootLanguageList,openOfficetab.languages.json")
foreach($language in (Get-Content -Encoding UTF8 -Raw -LiteralPath $ootLanguageList | ConvertFrom-Json)){
    if($language.catalog){$ootLanguageResources+=("/resource:"+(Join-Path $ootCatalogRoot $language.catalog)+',openOfficetab.'+$language.catalog)}
}
& $ootCompiler /nologo /codepage:65001 /target:exe /optimize+ ("/out:$ootTest") ("/resource:"+(Join-Path $ootRoot 'desktop\service\update-public-key.xml')+',openOfficetab.UpdatePublicKey') ("/resource:"+(Join-Path $ootRoot 'desktop\service\update-sources.json')+',openOfficetab.UpdateSources') @ootLanguageResources /reference:System.Web.Extensions.dll $ootSources
if($LASTEXITCODE -ne 0){throw 'Service test compilation failed.'}
& $ootTest (Join-Path $ootOutput 'native-shared-state')
if($LASTEXITCODE -ne 0){throw 'Service regression failed.'}
. (Join-Path $ootRoot 'scripts\desktop-service.ps1') -Library -TestRoot (Join-Path $ootOutput 'isolated-settings')
$count=0
function Assert($value,$label){if(-not $value){throw $label};$script:count++}
Assert ((Get-OotState).appearance.maxTabRows -eq 4) 'Missing row limit defaults to four'
$rows=Invoke-OotDesktopAction appearance ('{"changes":{"maxTabRows":6}}'|ConvertFrom-Json)
Assert ($rows.appearance.maxTabRows -eq 6) 'Maximum rows persists'
Assert ((Get-OotState).appearance.wrapTabs) 'Missing overflow preference defaults to wrapping'
$scroll=Invoke-OotDesktopAction appearance ('{"changes":{"wrapTabs":false}}'|ConvertFrom-Json)
Assert (-not $scroll.appearance.wrapTabs) 'Single-row choice persists as a boolean'
$unrelated=Invoke-OotDesktopAction appearance ('{"changes":{"tabWidth":120}}'|ConvertFrom-Json)
Assert (-not $unrelated.appearance.wrapTabs) 'Unrelated changes preserve single-row choice'
$wrapped=Invoke-OotDesktopAction appearance ('{"changes":{"wrapTabs":true}}'|ConvertFrom-Json)
Assert ($wrapped.appearance.wrapTabs) 'Wrapping can be restored'
$warning=Invoke-OotInstallIntegration $script:DataRoot 'install-start-menu' {throw [IO.FileNotFoundException]::new('PRIVATE_SHORTCUT_PROBE')}
Assert ($warning -eq 'install-start-menu') 'Optional shortcut failure yields a warning'
Assert (-not (Invoke-OotInstallIntegration $script:DataRoot 'install-update-task' {})) 'Successful integration yields no warning'
$timeline=[OpenOfficeTab.Desktop.Api]::DiagnosticTimeline($script:DataRoot)|ConvertFrom-Json
Assert (@($timeline.events|Where-Object {$_.event -eq 'service.install-start-menu.error' -and $_.hr -eq -2147024894}).Count -eq 1) 'Optional failure preserves its stage and HRESULT'
Assert ((ConvertTo-Json $timeline -Depth 8) -notmatch 'PRIVATE_SHORTCUT_PROBE') 'Optional failure does not expose the exception message'
$request='{"changes":{"tabWidth":184,"themeMode":2,"autoHide":true}}'|ConvertFrom-Json
$state=Invoke-OotDesktopAction appearance $request
Assert ($state.appearance.tabWidth -eq 184 -and $state.appearance.themeMode -eq 2 -and $state.appearance.autoHide) 'Appearance writes shared INI values'
$guided=Invoke-OotDesktopAction appearance ('{"changes":{"group":false,"position":3,"frameCloseAction":2}}'|ConvertFrom-Json)
Assert (-not $guided.appearance.group -and $guided.appearance.position -eq 3 -and $guided.appearance.frameCloseAction -eq 2) 'Guide choices persist through the normal service'
$sideDock=Invoke-OotDesktopAction appearance ('{"changes":{"position":2,"visible":false,"sidebarEdgeReveal":true,"sidebarWidth":212,"accentPosition":0,"barColor":"#DD8877","customBarColor":true}}'|ConvertFrom-Json)
Assert ($sideDock.appearance.position -eq 2 -and !$sideDock.appearance.visible -and $sideDock.appearance.sidebarEdgeReveal -and $sideDock.appearance.sidebarWidth -eq 212 -and $sideDock.appearance.tabWidth -eq 184 -and
        $sideDock.appearance.accentPosition -eq 0 -and $sideDock.appearance.barColor -eq '#DD8877' -and $sideDock.appearance.customBarColor) 'The management center reads back every new shared setting'
[void](Invoke-OotDesktopAction appearance ('{"changes":{"visible":true,"sidebarEdgeReveal":false,"accentPosition":1,"barColor":"#F0F0F0","customBarColor":false}}'|ConvertFrom-Json))
$invalidDock=$false;try{[void](Invoke-OotDesktopAction appearance ('{"changes":{"position":4}}'|ConvertFrom-Json))}catch{$invalidDock=$true}
Assert $invalidDock 'Unsupported Office docking position is rejected'
$preferences=Invoke-OotDesktopAction preferences ('{"autoCheck":false,"autoDownload":false,"autoInstall":false}'|ConvertFrom-Json)
Assert (-not $preferences.preferences.autoCheck) 'Update preference persistence'
$preferences=Invoke-OotDesktopAction preferences ('{"autoCheck":false,"autoDownload":false,"autoInstall":false,"updateChannel":"beta"}'|ConvertFrom-Json)
Assert ($preferences.preferences.updateChannel -eq 'beta') 'Beta channel preference persists'
$preferences=Invoke-OotDesktopAction preferences ('{"autoCheck":false,"autoDownload":false,"autoInstall":false}'|ConvertFrom-Json)
Assert ($preferences.preferences.updateChannel -eq 'beta') 'Old clients preserve the selected update channel'
$channelRejected=$false;try{Invoke-OotDesktopAction preferences ('{"autoCheck":false,"autoDownload":false,"autoInstall":false,"updateChannel":"alpha"}'|ConvertFrom-Json)|Out-Null}catch{$channelRejected=$true}
Assert $channelRejected 'Only stable and beta are user selectable'
$before=[OpenOfficeTab.Desktop.Api]::Hash((Join-Path $script:DataRoot 'settings.ini'))
foreach($json in @('{"changes":{"tabWidth":79}}','{"changes":{"themeMode":99}}','{"changes":{"futureKey":1}}','{"changes":{"autoHide":"false"}}','{"changes":{"wrapTabs":"false"}}','{"changes":{"wrapTabs":0}}','{"changes":{"maxTabRows":1}}','{"changes":{"maxTabRows":7}}')){
    $rejected=$false;try{[void](Invoke-OotDesktopAction appearance ($json|ConvertFrom-Json))}catch{$rejected=$true}
    Assert $rejected 'Reject invalid settings'
    Assert ([OpenOfficeTab.Desktop.Api]::Hash((Join-Path $script:DataRoot 'settings.ini')) -eq $before) 'Rejected input must not alter settings'
}
$rejected=$false;try{[void](Invoke-OotDesktopAction install ([pscustomobject]@{hosts=@('Word')}))}catch{$rejected=$true}
Assert $rejected 'Test root cannot mutate Office or registry'
$languageState=Invoke-OotDesktopAction language ('{"mode":2}'|ConvertFrom-Json)
Assert ($languageState.language.mode -eq 2 -and $languageState.language.locale -eq 'en') 'English persisted in shared native language preference'
$languageState=Invoke-OotDesktopAction language ('{"mode":1}'|ConvertFrom-Json)
Assert ($languageState.language.locale -eq 'zh-CN' -and $languageState.appearance.tabWidth -eq 184) 'Chinese switch preserves appearance'
$languageState=Invoke-OotDesktopAction language ('{"mode":3}'|ConvertFrom-Json)
Assert ($languageState.language.mode -eq 3 -and $languageState.language.locale -eq 'fr-FR') 'French persists in the shared native preference'
$localeTags=@('zh-CN','en','fr-FR','ru-RU','de-DE','ja-JP','ko-KR','es-ES','zh-TW','pt-BR')
for($mode=4;$mode -le $localeTags.Length;$mode++){
    $tag=$localeTags[$mode-1]
    $languageState=Invoke-OotDesktopAction language ([pscustomobject]@{mode=$mode})
    Assert ($languageState.language.mode -eq $mode -and $languageState.language.locale -eq $tag) "Persist language ${tag}"
    $errorMessage=[OpenOfficeTab.Desktop.Api]::LocalizedError('Invalid settings value.',$tag,-1)
    Assert ($errorMessage -ne 'Invalid settings value. (0xFFFFFFFF)' -and $errorMessage.EndsWith('(0xFFFFFFFF)')) "Localized service error in ${tag}"
}
$languageState=Invoke-OotDesktopAction language ('{"mode":0}'|ConvertFrom-Json)
Assert ($languageState.language.mode -eq 0) 'Follow Windows persisted'
Assert (-not $languageState.preferences.autoCheck) 'Language change preserves update preferences'
$before=[OpenOfficeTab.Desktop.Api]::Hash((Join-Path $script:DataRoot 'settings.ini'))
foreach($json in @('{"mode":-1}','{"mode":11}','{"mode":9223372036854775807}','{"mode":"2"}','{"mode":true}','{"mode":1.5}')){
    $rejected=$false;try{[void](Invoke-OotDesktopAction language ($json|ConvertFrom-Json))}catch{$rejected=$true}
    Assert $rejected 'Invalid language mode rejected'
    Assert ([OpenOfficeTab.Desktop.Api]::Hash((Join-Path $script:DataRoot 'settings.ini')) -eq $before) 'Rejected language does not alter settings'
}
$systemLocales=@('zh-Hans-SG','en-GB','fr-CA','ru-RU','de-AT','ja-JP','ko-KR','es-MX','zh-Hant-HK','pt-PT')
for($index=0;$index -lt $systemLocales.Length;$index++){
    Assert ([OpenOfficeTab.Desktop.Api]::ResolveLanguage(0,$systemLocales[$index]) -eq $localeTags[$index]) "Automatic language $($systemLocales[$index])"
}
Assert ([OpenOfficeTab.Desktop.Api]::ResolveLanguage(0,'zh-TW') -eq 'zh-TW') 'Taiwan Windows display language'
Assert ([OpenOfficeTab.Desktop.Api]::ResolveLanguage(0,'zh-MO') -eq 'zh-TW') 'Macao Windows display language'
Assert ([OpenOfficeTab.Desktop.Api]::ResolveLanguage(0,'it-IT') -eq 'en') 'Other Windows display language'
Assert ([OpenOfficeTab.Desktop.Api]::LocalizedError('Tab shortcuts must be distinct.','fr-FR',-1) -match '^Attribuez un raccourci') 'French localized shortcut error'
$appearance=Invoke-OotDesktopAction appearance ('{"changes":{"centerThemeMode":2,"boldActiveTab":true,"shortcutNext":9,"shortcutPrevious":8,"shortcutToggle":0}}'|ConvertFrom-Json)
Assert ($appearance.appearance.centerThemeMode -eq 2 -and $appearance.appearance.boldActiveTab -and $appearance.appearance.shortcutNext -eq 9 -and $appearance.appearance.shortcutPrevious -eq 8) 'Appearance and shortcut preferences persist together'
$appearance=Invoke-OotDesktopAction appearance ('{"changes":{"barStyle":0,"grayPanel":true,"accentHover":true,"shortcutNext":265,"shortcutPrevious":1912,"shortcutToggle":1345}}'|ConvertFrom-Json)
Assert ($appearance.appearance.barStyle -eq 0 -and $appearance.appearance.grayPanel -and $appearance.appearance.accentHover -and $appearance.appearance.shortcutNext -eq 265 -and $appearance.appearance.shortcutPrevious -eq 9 -and $appearance.appearance.shortcutToggle -eq 1345) 'Panel, hover underline, and canonical shortcuts round trip'
foreach($json in @('{"changes":{"shortcutToggle":9}}','{"changes":{"shortcutNext":9,"shortcutPrevious":8,"shortcutToggle":1912}}','{"changes":{"shortcutNext":1,"shortcutPrevious":8,"shortcutToggle":0}}','{"changes":{"grayPanel":false,"shortcutNext":627,"shortcutPrevious":8,"shortcutToggle":0}}','{"changes":{"shortcutNext":1089,"shortcutPrevious":8,"shortcutToggle":0}}')){
    $before=[OpenOfficeTab.Desktop.Api]::Hash((Join-Path $script:DataRoot 'settings.ini'))
    $rejected=$false;try{[void](Invoke-OotDesktopAction appearance ($json|ConvertFrom-Json))}catch{$rejected=$true}
    Assert $rejected 'Incomplete, duplicate and invalid shortcut assignments are rejected'
    Assert ([OpenOfficeTab.Desktop.Api]::Hash((Join-Path $script:DataRoot 'settings.ini')) -eq $before) 'Rejected shortcuts do not alter settings'
}
Assert ([OpenOfficeTab.Desktop.Api]::LocalizedError('更新清单签名无效。','en',-1) -match '^The update manifest signature is invalid') 'Localized signed update failure'
Assert ([OpenOfficeTab.Desktop.Api]::LocalizedError('private-file-path','en',-1) -eq 'The operation could not be completed. Retry or export diagnostics and logs. (0xFFFFFFFF)') 'Unknown backend error is localized without exposing private paths'
$sidebar=Invoke-OotDesktopAction appearance ('{"changes":{"shortcutSidebar":834}}'|ConvertFrom-Json)
Assert ($sidebar.appearance.shortcutSidebar -eq 834 -and $sidebar.appearance.shortcutNext -eq 265) 'Setting the sidebar shortcut keeps the original three shortcuts'
$duplicateSidebar=$false
try{[void](Invoke-OotDesktopAction appearance ('{"changes":{"shortcutSidebar":265}}'|ConvertFrom-Json))}catch{$duplicateSidebar=$true}
Assert $duplicateSidebar 'The sidebar shortcut cannot conflict with another tab command'
$search=Invoke-OotDesktopAction appearance ('{"changes":{"shortcutSearch":338}}'|ConvertFrom-Json)
Assert ($search.appearance.shortcutSearch -eq 338 -and $search.appearance.shortcutSidebar -eq 834) 'The search shortcut persists without changing the sidebar shortcut'
Assert (!$search.appearance.autoMixedGroup) 'Profiles without the setting retain manual mixed groups'
$autoMixed=Invoke-OotDesktopAction appearance ('{"changes":{"autoMixedGroup":true}}'|ConvertFrom-Json)
Assert ($autoMixed.appearance.autoMixedGroup) 'Automatic mixed grouping persists'
foreach($json in @('{"changes":{"shortcutSearch":834}}','{"changes":{"shortcutSidebar":338}}')){
    $before=[OpenOfficeTab.Desktop.Api]::Hash((Join-Path $script:DataRoot 'settings.ini'))
    $rejected=$false
    try{[void](Invoke-OotDesktopAction appearance ($json|ConvertFrom-Json))}catch{$rejected=$true}
    Assert $rejected 'The search and sidebar shortcut cannot share a binding'
    Assert ([OpenOfficeTab.Desktop.Api]::Hash((Join-Path $script:DataRoot 'settings.ini')) -eq $before) 'Rejecting a search shortcut conflict does not alter settings'
}
$initialRoot=$script:DataRoot
[void](Invoke-OotDesktopAction language ([pscustomobject]@{mode=2}))
[void](Invoke-OotDesktopAction appearance ('{"changes":{"accentPosition":2,"barColor":"#DDEEFF","customBarColor":true,"position":0}}'|ConvertFrom-Json))
[OpenOfficeTab.Desktop.Api]::Merge($initialRoot,'openOfficetab','{"unrelatedPath":"PRIVATE_PATH"}')
$profile=(Invoke-OotDesktopAction export-settings @{} | ConvertTo-Json -Depth 5)
Assert ($profile -notmatch 'PRIVATE_PATH|updateChannel|autoInstall|document') 'Export includes only portable preferences'
try{
    $script:DataRoot=Join-Path $ootOutput 'target-settings'
    [OpenOfficeTab.Desktop.Api]::Merge($script:DataRoot,'desktop','{"updateChannel":"stable","autoCheck":"0"}')
    $imported=Invoke-OotDesktopAction import-settings ([pscustomobject]@{profile=($profile|ConvertFrom-Json)})
    Assert ($imported.language.mode -eq 2 -and $imported.language.locale -eq 'en' -and $imported.appearance.tabWidth -eq 184 -and $imported.appearance.shortcutNext -eq 265 -and $imported.appearance.position -eq 0) 'Language, appearance, side docking and shortcut preferences migrate together'
    Assert ($imported.preferences.updateChannel -eq 'stable' -and -not $imported.preferences.autoCheck) 'Import keeps the target update preferences'
    Assert ($imported.appearance.shortcutSidebar -eq 834) 'The sidebar shortcut migrates to another profile'
    Assert ($imported.appearance.shortcutSearch -eq 338) 'The search shortcut migrates to another profile'
    Assert ($imported.appearance.autoMixedGroup) 'Automatic mixed grouping migrates to another profile'
    Assert ((Invoke-OotDesktopAction export-settings @{} | ConvertTo-Json -Depth 5) -eq $profile) 'Portable preferences round trip, including the custom color and underline position'
    $before=[OpenOfficeTab.Desktop.Api]::Hash((Join-Path $script:DataRoot 'settings.ini'))
    foreach($invalid in @(
        '{"schemaVersion":2,"language":1,"appearance":{"tabWidth":100}}',
        '{"schemaVersion":1,"language":1,"appearance":{"barColor":"red"}}',
        '{"schemaVersion":1,"language":1,"appearance":{"shortcutNext":9}}',
        '{"schemaVersion":1,"language":1,"appearance":{"updateChannel":"beta"}}'
    )){
        $rejected=$false
        try{[void](Invoke-OotDesktopAction import-settings ([pscustomobject]@{profile=($invalid|ConvertFrom-Json)}))}catch{$rejected=$true}
        Assert $rejected 'Invalid portable settings are rejected'
        Assert ([OpenOfficeTab.Desktop.Api]::Hash((Join-Path $script:DataRoot 'settings.ini')) -eq $before) 'A rejected import leaves all settings unchanged'
    }
}finally{$script:DataRoot=$initialRoot}
[ordered]@{passed=$true;powerShellChecks=$count;registryModified=$false;officeStarted=$false;networkUsed=$false}|ConvertTo-Json|Set-Content (Join-Path $ootOutput 'result.json') -Encoding UTF8
Write-Output "PowerShell service checks passed: $count"
Write-Output $ootOutput

$ootDiagnostics=Invoke-OotDesktopAction diagnostics @{}
if($ootDiagnostics.runtimeTimeline.maxEvents -ne 4096 -or $ootDiagnostics.documentDataIncluded -ne $false){throw "Diagnostic export contract missing"}
Write-Output "PowerShell diagnostic timeline integration passed"
