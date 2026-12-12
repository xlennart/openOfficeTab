# Resolve console messages after the desktop context bridge, so automatic
# selection can read the same user's saved preference as the Office plug-in.
$script:OotLocale=$null
$script:OotConsoleMessages=$null
$script:OotConsoleCatalog=Join-Path $PSScriptRoot 'messages.console.json'
function Resolve-OotConsoleLocale([string]$SystemLocale){
    switch -Regex ($SystemLocale){
        '^zh-Hant(?:-|$)|^zh-(?:TW|HK|MO)(?:-|$)' {return 'zh-TW'}
        '^zh(?:-|$)' {return 'zh-CN'}
        '^fr(?:-|$)' {return 'fr-FR'}
        '^ru(?:-|$)' {return 'ru-RU'}
        '^de(?:-|$)' {return 'de-DE'}
        '^ja(?:-|$)' {return 'ja-JP'}
        '^ko(?:-|$)' {return 'ko-KR'}
        '^es(?:-|$)' {return 'es-ES'}
        '^pt(?:-|$)' {return 'pt-BR'}
        default {return 'en'}
    }
}
function Get-OotText {
    param([string]$Chinese,[string]$English,[string]$French,[hashtable]$Values=@{})
    if(-not $script:OotLocale){
        $script:OotLocale=$Language
        if($Language -eq 'auto'){
            try{
                if(-not ('OpenOfficeTab.Desktop.Api' -as [type])){Initialize-OotArchitecture}
                $script:OotLocale=([OpenOfficeTab.Desktop.Api]::Language((Join-Path $env:LOCALAPPDATA 'openOfficetab'))|ConvertFrom-Json).locale
            }catch{
                $script:OotLocale=Resolve-OotConsoleLocale ([Globalization.CultureInfo]::CurrentUICulture.Name)
            }
        }
    }
    $message=$English
    switch($script:OotLocale){
        'zh-CN' {$message=$Chinese}
        'en' {}
        'fr-FR' {if($French){$message=$French}}
        default {
            if($null -eq $script:OotConsoleMessages){
                $script:OotConsoleMessages=Get-Content -LiteralPath $script:OotConsoleCatalog -Encoding UTF8 -Raw | ConvertFrom-Json
            }
            $localeCatalog=$script:OotConsoleMessages.PSObject.Properties[$script:OotLocale]
            if($localeCatalog){
                $translation=$localeCatalog.Value.PSObject.Properties[$Chinese]
                if($translation){$message=$translation.Value}
            }
        }
    }
    return [regex]::Replace($message,'\{([A-Za-z]+)\}',{
        param($match)
        $name=$match.Groups[1].Value
        if($Values.ContainsKey($name)){return [string]$Values[$name]}
        return $match.Value
    })
}
