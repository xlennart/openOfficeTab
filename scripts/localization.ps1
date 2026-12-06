# Resolve console messages after the desktop context bridge, so automatic
# selection can read the same user's saved preference as the Office plug-in.
$script:OotLocale=$null
function Get-OotText {
    param([string]$Chinese,[string]$English,[string]$French)
    if(-not $script:OotLocale){
        $script:OotLocale=$Language
        if($Language -eq 'auto'){
            try{
                if(-not ('OpenOfficeTab.Desktop.Api' -as [type])){Initialize-OotArchitecture}
                $script:OotLocale=([OpenOfficeTab.Desktop.Api]::Language((Join-Path $env:LOCALAPPDATA 'openOfficetab'))|ConvertFrom-Json).locale
            }catch{
                $script:OotLocale=switch([Globalization.CultureInfo]::CurrentUICulture.TwoLetterISOLanguageName){
                    'zh'{'zh-CN'} 'fr'{'fr-FR'} default{'en'}
                }
            }
        }
    }
    switch($script:OotLocale){
        'zh-CN'{return $Chinese}
        'fr-FR'{if($French){return $French}}
    }
    return $English
}
