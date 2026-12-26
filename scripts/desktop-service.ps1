param(
    [ValidateSet('state','mixed-group','language','appearance','document-settings','export-settings','import-settings','hosts','install','repair','diagnostics','preferences','check-update','probe-routes','download-update','apply-update','background-update','uninstall','finish-uninstall')][string]$Action='state',
    [switch]$Library,[string]$TestRoot,[int]$WaitForProcess,[string]$ParentStartTicks,[switch]$RemoveSettings,[string]$ResultFile,
    [ValidateSet('auto','zh-CN','en','fr-FR','ru-RU','de-DE','ja-JP','ko-KR','es-ES','zh-TW','pt-BR')][string]$Language='auto'
)
$ErrorActionPreference='Stop'
[Console]::InputEncoding=[Text.UTF8Encoding]::new($false)
[Console]::OutputEncoding=[Text.UTF8Encoding]::new($false)
$OutputEncoding=[Console]::OutputEncoding
$script:PackageRoot=Split-Path $PSScriptRoot -Parent
$script:DataRoot=if($TestRoot){[IO.Path]::GetFullPath($TestRoot)}else{Join-Path $env:LOCALAPPDATA 'openOfficetab'}
$serviceAssembly=Join-Path $script:PackageRoot 'service\openOfficetab.Service.dll'
if(-not(Test-Path -LiteralPath $serviceAssembly)){$serviceAssembly=Join-Path $script:PackageRoot 'build\desktop-service\openOfficetab.Service.dll'}
Add-Type -Path $serviceAssembly
. (Join-Path $PSScriptRoot 'desktop-install.ps1')
function Get-OotPreferences {
    $data=[OpenOfficeTab.Desktop.Api]::Read($script:DataRoot) | ConvertFrom-Json
    return [ordered]@{autoCheck=$data.desktop.autoCheck -ne '0';autoDownload=$data.desktop.autoDownload -eq '1';autoInstall=$data.desktop.autoInstall -eq '1';updateChannel=$(if($data.desktop.updateChannel -eq 'beta'){'beta'}else{'stable'})}
}
function Read-OotThemeValue([string]$Path,[string]$Name) {
    if($TestRoot){return $null}
    try{return Get-ItemPropertyValue -LiteralPath $Path -Name $Name -ErrorAction Stop}
    catch{return $null}
}
function ConvertTo-OotShortcut([int]$Value) {
    if($Value -ge 2 -and $Value -le 12){return $Value}
    if($Value -lt 0x100 -or $Value -gt 0x7ff){return 0}
    $key=$Value -band 0xff
    $modifiers=$Value -shr 8
    if(-not ($modifiers -band 3)){return 0}
    if($modifiers -eq 7 -and $key -ge 0x71 -and $key -le 0x7b){return ($key - 0x6f)}
    if(($modifiers -band 2) -and $key -in @(0x09,0x73)){return 0}
    if($key -in (0x41..0x5a) -or $key -in (0x30..0x39) -or $key -in (0x70..0x7b) -or $key -in (0x21..0x28) -or $key -eq 0x09){return $Value}
    return 0
}
function Get-OotState {
    $data=[OpenOfficeTab.Desktop.Api]::Read($script:DataRoot) | ConvertFrom-Json
    $native=$data.openOfficetab
    function Number($key,$fallback){$parsed=0;if([int]::TryParse([string]$native.$key,[ref]$parsed)){return $parsed};return $fallback}
    $hosts=if($TestRoot){@()}else{@(foreach($hostStatus in ([OpenOfficeTab.Desktop.Api]::InspectHosts() | ConvertFrom-Json)){$hostStatus})}
    $architecture=if($TestRoot){'unknown'}else{[OpenOfficeTab.Desktop.Api]::OfficeArchitecture()}
    $center=if($TestRoot){$null}else{(Get-ItemProperty 'HKCU:\Software\openOfficetab' -ErrorAction SilentlyContinue).CenterPath}
    $officeTheme=Read-OotThemeValue 'HKCU:\Software\Microsoft\Office\16.0\Common' 'UI Theme'
    $lightApps=Read-OotThemeValue 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize' 'AppsUseLightTheme'
    $windowsDark=$lightApps -eq 0
    $officeDark=if($officeTheme -in @(3,4)){$true}elseif($officeTheme -in @(0,5)){$false}else{$windowsDark}
    $next=ConvertTo-OotShortcut (Number 'shortcutNext' 0)
    $previous=ConvertTo-OotShortcut (Number 'shortcutPrevious' 0)
    $toggle=ConvertTo-OotShortcut (Number 'shortcutToggle' 0)
    $sidebar=ConvertTo-OotShortcut (Number 'shortcutSidebar' 0)
    $search=ConvertTo-OotShortcut (Number 'shortcutSearch' 0)
    if($previous -eq $next){$previous=0}
    if($toggle -eq $next -or $toggle -eq $previous){$toggle=0}
    if($sidebar -in @($next,$previous,$toggle)){$sidebar=0}
    if($search -in @($next,$previous,$toggle,$sidebar)){$search=0}
    $state=[ordered]@{
        version='0.3.3';installed=@($hosts|Where-Object {$_.registered -and $_.dllExists}).Count -gt 0
        centerInstalled=[bool]($center -and (Test-Path -LiteralPath $center -PathType Leaf))
        architecture=$architecture;compatible=[Environment]::Is64BitOperatingSystem -and $architecture -in @('x64','x86');officeRunning=if($TestRoot){$false}else{[OpenOfficeTab.Desktop.Api]::OfficeRunning()};hosts=$hosts
        appearance=[ordered]@{themeMode=(Number 'themeMode' 0);barStyle=(Number 'barStyle' 1);grayPanel=(Number 'grayPanel' 0) -eq 1;accentHover=$native.accentHover -eq '1';tabWidth=(Number 'tabWidth' 120);widthMode=(Number 'widthMode' 2);wrapTabs=$native.wrapTabs -ne '0';maxTabRows=(Number 'maxTabRows' 4);autoHide=$native.autoHide -eq '1';doubleClose=$native.doubleClose -eq '1';group=$native.group -ne '0';position=(Number 'position' 1);frameCloseAction=(Number 'frameCloseAction' 0);boldActiveTab=$native.boldActiveTab -eq '1';centerThemeMode=(Number 'centerThemeMode' 0);shortcutNext=$next;shortcutPrevious=$previous;shortcutToggle=$toggle;shortcutSidebar=$sidebar}
        systemThemes=[ordered]@{windowsDark=$windowsDark;officeDark=$officeDark;officeDarkGray=$officeTheme -eq 3}
        preferences=(Get-OotPreferences);language=([OpenOfficeTab.Desktop.Api]::Language($script:DataRoot)|ConvertFrom-Json)
    }
    $validColor=[string]$native.barColor -match '^#?[0-9a-fA-F]{6}$'
    $state.appearance.visible=$native.visible -ne '0'
    $state.appearance.autoMixedGroup=$native.autoMixedGroup -eq '1'
    $state.appearance.shortcutSearch=$search
    $sidebarWidth=Number 'sidebarWidth' $state.appearance.tabWidth
    $state.appearance.sidebarWidth=if($sidebarWidth -ge 80 -and $sidebarWidth -le 360){$sidebarWidth}else{120}
    $state.appearance.sidebarEdgeReveal=$native.sidebarEdgeReveal -eq '1'
    $state.appearance.accentPosition=Number 'accentPosition' 1
    $state.appearance.barColor=if($validColor){'#'+([string]$native.barColor).TrimStart('#').ToUpperInvariant()}else{'#F0F0F0'}
    $state.appearance.customBarColor=$validColor -and $native.customBarColor -and $native.customBarColor -ne '0'
    return $state
}
function Assert-OotSystemMutation {
    if($TestRoot){throw 'System maintenance is disabled with a test data root.'}
}
function Assert-OotOfficeClosed {
    if([OpenOfficeTab.Desktop.Api]::OfficeRunning()){throw '请先保存并退出 Word、Excel 和 PowerPoint。操作尚未执行，不会关闭你的文档。'}
}
function Get-OotSelectedHosts($Request,[bool]$AllowEmpty=$true){
    $names=@($Request.hosts)
    if(((-not $AllowEmpty) -and $names.Count -eq 0) -or @($names|Where-Object {$_ -notin @('Word','Excel','PowerPoint')}).Count){throw 'Invalid Office host selection.'}
    return ,$names
}
function Get-OotAppearanceChanges($Appearance){
    $changes=@{}
    $existingShortcutKeys=@('shortcutNext','shortcutPrevious','shortcutToggle')
    $shortcutKeys=$existingShortcutKeys+@('shortcutSidebar','shortcutSearch')
    foreach($property in $Appearance.PSObject.Properties){
        $key=$property.Name;$value=$property.Value
        if($key -in @('visible','autoHide','doubleClose','group','autoMixedGroup','wrapTabs','boldActiveTab','grayPanel','accentHover','customBarColor','sidebarEdgeReveal')){if($value -isnot [bool]){throw 'Invalid boolean preference.'};$changes[$key]=[string][int]$value;continue}
        if($key -eq 'barColor'){
            if($value -isnot [string] -or $value -notmatch '^#[0-9a-fA-F]{6}$'){throw 'Invalid appearance preference.'}
            $changes[$key]=$value.ToUpperInvariant()
            continue
        }
        $range=switch($key){'themeMode'{@(0,3)} 'barStyle'{@(0,1)} 'accentPosition'{@(0,2)} {$_ -in @('tabWidth','sidebarWidth')}{@(80,360)} 'widthMode'{@(0,2)} 'maxTabRows'{@(2,6)} 'position'{@(0,3)} 'frameCloseAction'{@(0,2)} 'centerThemeMode'{@(0,2)} {$_ -in $shortcutKeys}{@(0,0x7ff)} default{throw 'Unknown appearance preference.'}}
        if(($value -isnot [int] -and $value -isnot [long]) -or $value -lt $range[0] -or $value -gt $range[1]){throw 'Invalid appearance preference.'}
        if($key -in $shortcutKeys -and $value -ne 0){
            $value=ConvertTo-OotShortcut $value
            if(-not $value){throw 'Unsupported tab shortcut.'}
        }
        $changes[$key]=[string]$value
    }
    $submitted=@($existingShortcutKeys|Where-Object {$changes.ContainsKey($_)})
    $optionalShortcuts=@('shortcutSidebar','shortcutSearch')
    if($submitted.Count -or @($optionalShortcuts|Where-Object {$changes.ContainsKey($_)}).Count){
        if($submitted.Count -ne 0 -and $submitted.Count -ne $existingShortcutKeys.Count){throw 'Tab shortcuts must be distinct.'}
        $assigned=@($submitted|ForEach-Object {[int]$changes[$_]}|Where-Object {$_ -ne 0})
        if(@($assigned|Sort-Object -Unique).Count -ne $assigned.Count){throw 'Tab shortcuts must be distinct.'}
        if(!$submitted.Count -or @($optionalShortcuts|Where-Object {!$changes.ContainsKey($_)}).Count){
            $stored=([OpenOfficeTab.Desktop.Api]::Read($script:DataRoot)|ConvertFrom-Json).openOfficetab
        }
        if(!$submitted.Count){
            $assigned=@($existingShortcutKeys|ForEach-Object {ConvertTo-OotShortcut ([int]$stored.$_)}|Where-Object {$_ -ne 0})
        }
        foreach($key in $optionalShortcuts){
            if($changes.ContainsKey($key)){
                $value=[int]$changes[$key]
                if($value -in $assigned){throw 'Tab shortcuts must be distinct.'}
            }else{
                $value=ConvertTo-OotShortcut ([int]$stored.$key)
                if($value -in $assigned){
                    if(!$submitted.Count -and $key -eq 'shortcutSearch'){throw 'Tab shortcuts must be distinct.'}
                    if($submitted.Count){$changes[$key]='0'}
                    $value=0
                }
            }
            if($value){$assigned+=$value}
        }
    }
    return $changes
}
function Invoke-OotDesktopAction([string]$Name,$Request){
    $script:OotLocale=([OpenOfficeTab.Desktop.Api]::Language($script:DataRoot)|ConvertFrom-Json).locale
    if($Language -ne 'auto'){$script:OotLocale=$Language}
    if($Request.language -is [string] -and [OpenOfficeTab.Desktop.Api]::SupportsLocale($Request.language)){$script:OotLocale=$Request.language}
    switch($Name){
        'state' {return Get-OotState}
        'document-settings' {
            Assert-OotSystemMutation
            if($Request.host -cnotin @('Word','Excel','PowerPoint') -or
               $Request.command -cnotin @('read','lock','independent','width','reset','reset-all')){throw 'Unsupported document setting.'}
            $app=$addins=$addin=$api=$null
            try{
                try{
                    $app=[Runtime.InteropServices.Marshal]::GetActiveObject($Request.host+'.Application')
                    $addins=$app.COMAddIns
                    $addin=$addins.Item('openOfficetab.Connect')
                    $api=$addin.Object
                    $officeState=$api.GetState()|ConvertFrom-Json
                }catch{throw '请先打开所选 Office 应用的文档，并确认插件已加载。'}
                $command=$Request.command
                if($command -notin @('read','reset-all')){
                    if($Request.id -isnot [int] -or ($Request.hwnd -isnot [int] -and $Request.hwnd -isnot [long])){throw 'Unsupported document setting.'}
                    $doc=@($officeState.views|Where-Object {$_.id -eq $Request.id -and $_.hwnd -eq $Request.hwnd})
                    if($doc.Count -ne 1){throw '文档窗口已变化，请重新读取。'}
                    if($command -in @('lock','independent') -and $Request.value -isnot [bool]){throw 'Unsupported document setting.'}
                    if($command -eq 'width' -and ($Request.value -isnot [int] -or ($Request.value -ne 0 -and ($Request.value -lt 80 -or $Request.value -gt 360)))){throw 'Unsupported document setting.'}
                }
                $ok=switch($command){
                    'lock' { [void]$api.SetLocked($Request.id,$Request.value); $true }
                    'independent' { $api.SetIndependent($Request.id,$Request.value) }
                    'width' { $api.SetViewWidth($Request.id,$Request.value) }
                    'reset' { $api.ResetFileSettings($Request.id) }
                    'reset-all' { $api.ResetAllFileSettings() }
                    'read' { $true }
                }
                if(!$ok){throw '无法应用文档标签设置。'}
                if($command -ne 'read'){$officeState=$api.GetState()|ConvertFrom-Json}
                return @{activeId=$officeState.activeId;documents=@($officeState.views | Select-Object id,hwnd,title,locked,independent,manualTabWidth)}
            }finally{
                foreach($reference in @($api,$addin,$addins,$app)){
                    if($reference -and [Runtime.InteropServices.Marshal]::IsComObject($reference)){[void][Runtime.InteropServices.Marshal]::ReleaseComObject($reference)}
                }
            }
        }
        'mixed-group' {
            Assert-OotSystemMutation
            if($Request.host -notin @('Word','Excel','PowerPoint')){throw 'Unsupported Office host.'}
            $officeApp=$null;$officeApi=$null
            try{
                $officeApp=[Runtime.InteropServices.Marshal]::GetActiveObject($Request.host+'.Application')
                $officeApi=$officeApp.COMAddIns.Item('openOfficetab.Connect').Object
                $officeState=$officeApi.GetState()|ConvertFrom-Json
                if(-not $officeState.views.Count){return @{opened=$false}}
                if(-not ('OotMixedForeground' -as [type])){
                    Add-Type -TypeDefinition @'
using System;using System.Runtime.InteropServices;
public static class OotMixedForeground {
 [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr w,out uint p);
 [DllImport("user32.dll")] static extern bool AllowSetForegroundWindow(uint p);
 public static void Grant(long window){uint pid;if(GetWindowThreadProcessId(new IntPtr(window),out pid)!=0)AllowSetForegroundWindow(pid);}
}
'@
                }
                $activeView=@($officeState.views|Where-Object id -eq $officeState.activeId)[0]
                if(-not $activeView){$activeView=@($officeState.views)[0]}
                [OotMixedForeground]::Grant([long]$activeView.hwnd)
                [void]$officeApi.ShowOfficeGroups()
                return @{opened=$true}
            }catch{
                [OpenOfficeTab.Desktop.Api]::RecordAction($script:DataRoot,'mixed-group','error',$_.Exception.GetBaseException().HResult,0)
                return @{opened=$false}
            }finally{$officeApi=$null;$officeApp=$null;[GC]::Collect();[GC]::WaitForPendingFinalizers()}
        }
        'language' {
            if(($Request.mode -isnot [int] -and $Request.mode -isnot [long]) -or -not [OpenOfficeTab.Desktop.Api]::IsLanguageMode($Request.mode)){throw 'Invalid interface language.'}
            [OpenOfficeTab.Desktop.Api]::Merge($script:DataRoot,'openOfficetab',(@{language=[string]$Request.mode}|ConvertTo-Json -Compress))
            return Get-OotState
        }
        'probe-routes' {if($TestRoot){throw 'Network probes are disabled with a test root.'};return ,@([OpenOfficeTab.Desktop.Api]::ProbeRoutes($script:DataRoot)|ConvertFrom-Json|ForEach-Object {foreach($route in $_){$route}})}
        'appearance' {
            $changes=Get-OotAppearanceChanges $Request.changes
            if($changes.Count){[OpenOfficeTab.Desktop.Api]::Merge($script:DataRoot,'openOfficetab',($changes|ConvertTo-Json -Compress))}
            return Get-OotState
        }
        'export-settings' {
            $state=Get-OotState
            return [ordered]@{schemaVersion=1;language=$state.language.mode;appearance=$state.appearance}
        }
        'import-settings' {
            $profile=$Request.profile
            try{
                if($profile -isnot [pscustomobject] -or $profile.schemaVersion -isnot [int] -or $profile.schemaVersion -ne 1 -or
                   $profile.language -isnot [int] -or -not [OpenOfficeTab.Desktop.Api]::IsLanguageMode($profile.language) -or
                   $profile.appearance -isnot [pscustomobject] -or @($profile.appearance.PSObject.Properties).Count -eq 0){
                    throw 'Invalid settings profile.'
                }
                $changes=Get-OotAppearanceChanges $profile.appearance
                if($changes.ContainsKey('tabWidth') -and !$changes.ContainsKey('sidebarWidth')){$changes.sidebarWidth=$changes.tabWidth}
            }catch{throw '无法导入设置，请选择有效的 openOfficeTab 设置文件。'}
            $changes['language']=[string]$profile.language
            [OpenOfficeTab.Desktop.Api]::Merge($script:DataRoot,'openOfficetab',($changes|ConvertTo-Json -Compress))
            return Get-OotState
        }
        'hosts' {
            Assert-OotSystemMutation;$selected=Get-OotSelectedHosts $Request
            foreach($name in @('Word','Excel','PowerPoint')){if(-not(Test-Path -LiteralPath "HKCU:\Software\Microsoft\Office\$name\Addins\openOfficetab.Connect")){throw '请先安装加载组件。'}}
            $mutex=Enter-OotMaintenance
            try{foreach($name in @('Word','Excel','PowerPoint')){Set-ItemProperty -LiteralPath "HKCU:\Software\Microsoft\Office\$name\Addins\openOfficetab.Connect" -Name LoadBehavior -Type DWord -Value $(if($name -in $selected){3}else{0})}}finally{$mutex.ReleaseMutex();$mutex.Dispose()}
            return Get-OotState
        }
        {$_ -in @('install','repair')} {
            Assert-OotSystemMutation;Assert-OotOfficeClosed
            $detected=[OpenOfficeTab.Desktop.Api]::OfficeArchitecture()
            if($Name -eq 'install' -and $Request.allowMissingOffice -eq $true -and $detected -eq 'missing' -and [Environment]::Is64BitOperatingSystem){
                $mutex=Enter-OotMaintenance
                try{
                    # Stage both payloads for later setup. With no Office installed,
                    # there is no native bitness to select and nothing to register.
                    $integration=Install-OotDesktop -TaskRoot $script:PackageRoot -SourceDll (Join-Path $script:PackageRoot 'dist/x64/openOfficetab.dll') -Architecture x64 -CenterSource $Request.exePath
                    $result=Get-OotState
                    if(!$result.centerInstalled){throw '安装结果未通过校验。'}
                    $result.integrationWarnings=@($integration.integrationWarnings|Where-Object {$_})
                    return $result
                }finally{$mutex.ReleaseMutex();$mutex.Dispose()}
            }
            $architecture=[OpenOfficeTab.Desktop.Api]::SelectArchitecture('auto',$detected,[Environment]::Is64BitOperatingSystem)
            $oldState=Get-OotState
            $selected=if($Request.preserveHosts -eq $true -or $Name -eq 'repair'){@($oldState.hosts|Where-Object enabled|ForEach-Object name)}else{Get-OotSelectedHosts $Request $false}
            if(@($oldState.hosts|Where-Object registered).Count -eq 0 -and $selected.Count -eq 0){$selected=@('Word','Excel','PowerPoint')}
            $selection=if($selected.Count){$selected -join ','}else{'None'}
            $integration=& (Join-Path $PSScriptRoot 'install.ps1') -Architecture $architecture -HostSelection $selection -CenterSource $Request.exePath -DesktopShortcut:($Request.shortcut -eq $true) -Language $script:OotLocale -PassThru
            $result=Get-OotState
            if(-not $result.installed -or -not $result.centerInstalled){throw '安装结果未通过校验。'}
            $result.integrationWarnings=@($integration.integrationWarnings | Where-Object {$_})
            return $result
        }
        'diagnostics' {
            $state=Get-OotState
            $match=[OpenOfficeTab.Desktop.Api]::MatchesPayload($script:PackageRoot,$state.architecture)
            $diagnosticHosts=if($TestRoot){@()}else{@(foreach($hostStatus in ([OpenOfficeTab.Desktop.Api]::InspectHostsWithFingerprints()|ConvertFrom-Json)){$hostStatus})}
            return [ordered]@{version=$state.version;architecture=$state.architecture;installed=$state.installed;matchesThisPackage=$match;hosts=$diagnosticHosts;runtimeTimeline=([OpenOfficeTab.Desktop.Api]::DiagnosticTimeline($script:DataRoot)|ConvertFrom-Json);documentDataIncluded=$false;privacy='Event codes, numeric identities and binary hashes only; no document names, paths, content, accounts, URLs or legacy raw logs'}
        }
        'preferences' {
            $preferences=@{};foreach($key in @('autoCheck','autoDownload','autoInstall')){if($Request.$key -isnot [bool]){throw 'Invalid update preference.'};$preferences[$key]=[string][int]$Request.$key}
            if($preferences.autoCheck -eq '0'){$preferences.autoDownload='0';$preferences.autoInstall='0'}
            if($preferences.autoInstall -eq '1'){$preferences.autoCheck='1';$preferences.autoDownload='1'}
            $old=Get-OotPreferences
            if($null -ne $Request.updateChannel -and $Request.updateChannel -notin @('stable','beta')){throw '更新通道无效。'}
            $preferences.updateChannel=if($null -eq $Request.updateChannel){$old.updateChannel}else{[string]$Request.updateChannel}
            try{
                if(-not $TestRoot){Set-OotUpdateTask ($preferences.autoCheck -eq '1' -and $preferences.autoDownload -eq '1')}
                [OpenOfficeTab.Desktop.Api]::Merge($script:DataRoot,'desktop',($preferences|ConvertTo-Json -Compress))
            }catch{if(-not $TestRoot){Set-OotUpdateTask ($old.autoCheck -and $old.autoDownload)};throw}
            return Get-OotState
        }
        {$_ -in @('check-update','download-update','apply-update','background-update')} {
            if($TestRoot){throw 'Network and installers are disabled with a test data root.'}
            $mutex=[Threading.Mutex]::new($false,('Local\openOfficetab.Update.'+[OpenOfficeTab.Desktop.Api]::Identity($script:DataRoot)))
            $held=$false
            try{
                $lockWait=if($Name -eq 'check-update'){30000}else{0}
                try{$held=$mutex.WaitOne($lockWait)}catch [Threading.AbandonedMutexException]{$held=$true}
                if(-not $held){throw '另一项更新检查正在运行，请稍后重试。'}
                $preferences=Get-OotPreferences
                if($Name -eq 'background-update' -and (-not $preferences.autoCheck -or -not $preferences.autoDownload)){return @{skipped=$true}}
                $release=[OpenOfficeTab.Desktop.Api]::CheckUpdate($script:DataRoot,($Name -eq 'check-update')) | ConvertFrom-Json
                if($Name -eq 'check-update' -or -not $release.available){return $release}
                if($Name -ne 'background-update' -and $Request.version -ne $release.version){throw '更新版本已经变化，请重新检查。'}
                [void][OpenOfficeTab.Desktop.Api]::DownloadUpdate($script:DataRoot,$release.version)
                if($Name -eq 'download-update'){return @{available=$true;version=$release.version;downloaded=$true}}
                if([OpenOfficeTab.Desktop.Api]::OfficeRunning()){return @{available=$true;version=$release.version;downloaded=$true;waitingForOffice=$true}}
                if($Name -eq 'background-update' -and -not $preferences.autoInstall){return @{downloaded=$true;version=$release.version}}
                [OpenOfficeTab.Desktop.Api]::InstallUpdate($script:DataRoot,$release.version)
                return @{installed=$true;version=$release.version}
            }finally{if($held){$mutex.ReleaseMutex()};$mutex.Dispose()}
        }
        'uninstall' {
            Assert-OotSystemMutation;Assert-OotOfficeClosed
            $parent=[Diagnostics.Process]::GetProcessById([int]$Request.callerPid)
            $temp=Join-Path ([IO.Path]::GetTempPath()) ('openOfficetab-remove-'+[guid]::NewGuid().ToString('N'))
            New-Item -ItemType Directory -Force (Join-Path $temp 'scripts'),(Join-Path $temp 'service') | Out-Null
            foreach($file in 'desktop-service.ps1','desktop-install.ps1','uninstall.ps1','desktop-context.ps1','localization.ps1','messages.console.json','office-architecture.ps1'){Copy-Item -LiteralPath (Join-Path $PSScriptRoot $file) -Destination (Join-Path $temp 'scripts')}
            Copy-Item -LiteralPath $serviceAssembly -Destination (Join-Path $temp 'service\openOfficetab.Service.dll')
            $arguments=@('-NoProfile','-ExecutionPolicy','Bypass','-File',('"'+(Join-Path $temp 'scripts\desktop-service.ps1')+'"'),'-Action','finish-uninstall','-WaitForProcess',[string]$parent.Id,'-ParentStartTicks',[string]$parent.StartTime.ToUniversalTime().Ticks,'-Language',$script:OotLocale,'-ResultFile',('"'+(Join-Path ([IO.Path]::GetTempPath()) 'openOfficetab-uninstall-result.json')+'"'))
            if($Request.removeSettings -eq $true){$arguments+='-RemoveSettings'}
            Start-Process -FilePath (Join-Path $env:WINDIR 'System32\WindowsPowerShell\v1.0\powershell.exe') -ArgumentList $arguments -WindowStyle Hidden | Out-Null
            $parent.Dispose();return @{exit=$true;message='管理中心关闭后完成卸载；结果记录在临时目录 openOfficetab-uninstall-result.json。'}
        }
        'finish-uninstall' {
            Assert-OotSystemMutation
            try{$parent=[Diagnostics.Process]::GetProcessById($WaitForProcess);if([string]$parent.StartTime.ToUniversalTime().Ticks -ne $ParentStartTicks){throw 'Uninstall parent identity changed.'};if(-not $parent.WaitForExit(30000)){throw '请先关闭管理中心。'}}catch [ArgumentException]{}finally{if($parent){$parent.Dispose()}}
            Assert-OotOfficeClosed
            & (Join-Path $PSScriptRoot 'uninstall.ps1') -RemoveSettings:$RemoveSettings -Language $script:OotLocale *>&1 | Out-Null
            return @{uninstalled=$true}
        }
        default {throw 'Unsupported action.'}
    }
}
if($Library){return}
try{
    $request=if($Action -eq 'finish-uninstall'){@{}}else{$text=[Console]::In.ReadToEnd();if($text){$text|ConvertFrom-Json}else{@{}}}
    $ootActionTimer=[Diagnostics.Stopwatch]::StartNew()
    if($Action -ne 'state'){[OpenOfficeTab.Desktop.Api]::RecordAction($script:DataRoot,$Action,'begin',0,0)}
    $result=Invoke-OotDesktopAction $Action $request
    if($Action -ne 'state'){[OpenOfficeTab.Desktop.Api]::RecordAction($script:DataRoot,$Action,'end',0,$ootActionTimer.ElapsedMilliseconds)}
    $response=@{ok=$true;data=$result}
    if($ResultFile){[IO.File]::WriteAllText($ResultFile,($response|ConvertTo-Json -Depth 12),[Text.UTF8Encoding]::new($false))}
    $response | ConvertTo-Json -Depth 12 -Compress
}catch{
    $ootFailure=$_
    try{[OpenOfficeTab.Desktop.Api]::RecordAction($script:DataRoot,$Action,'error',$ootFailure.Exception.GetBaseException().HResult,0)}catch{}
    $ootException=$ootFailure.Exception.GetBaseException()
    $ootLocale=if($script:OotLocale){$script:OotLocale}else{([OpenOfficeTab.Desktop.Api]::Language($script:DataRoot)|ConvertFrom-Json).locale}
    $stage=[string]$ootException.Data['OotInstallStage']
    $stageMessage=if($Action -in @('install','repair')){
        switch($stage){
            'install-payload'{'无法部署 Office 加载项文件。'}
            'install-registration'{'无法注册 Office 加载项。'}
            'install-center'{'无法部署管理中心。'}
        }
    }
    if($stageMessage){try{[OpenOfficeTab.Desktop.Api]::RecordAction($script:DataRoot,$stage,'error',$ootException.HResult,0)}catch{}}
    $message=if($stageMessage){$stageMessage}else{$ootException.Message}
    $response=@{ok=$false;error=[OpenOfficeTab.Desktop.Api]::LocalizedError($message,$ootLocale,$ootException.HResult);errorCode=$ootException.HResult}
    if($ResultFile){[IO.File]::WriteAllText($ResultFile,($response|ConvertTo-Json -Depth 12),[Text.UTF8Encoding]::new($false))}
    $response | ConvertTo-Json -Compress
    exit 1
}finally{
    if($Action -eq 'finish-uninstall'){$temp=[IO.Path]::GetFullPath($script:PackageRoot);if([IO.Path]::GetDirectoryName($temp) -eq [IO.Path]::GetTempPath().TrimEnd('\') -and [IO.Path]::GetFileName($temp) -match '^openOfficetab-remove-[0-9a-f]{32}$'){Remove-Item -LiteralPath $temp -Recurse -Force -ErrorAction SilentlyContinue}}
}
