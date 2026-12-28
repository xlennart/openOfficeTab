param([ValidateSet('x64','x86')][string]$Architecture='x64',[string]$OutputDirectory,
      [ValidateSet('Word','Excel','PowerPoint')][string[]]$Hosts=@('Word','Excel','PowerPoint'))
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
. (Join-Path $root 'scripts/desktop-context.ps1')
if(Invoke-DesktopContextScript -ScriptPath $PSCommandPath -Arguments @{Architecture=$Architecture;OutputDirectory=$OutputDirectory;Hosts=$Hosts}){return}
. (Join-Path $PSScriptRoot 'common.ps1')
. (Join-Path $root 'scripts/office-architecture.ps1');Initialize-OotArchitecture
$processNames=@{Word='WINWORD';Excel='EXCEL';PowerPoint='POWERPNT'}
$selected=@($Hosts|Select-Object -Unique)
if(Get-Process -Name @($selected|ForEach-Object {$processNames[$_]}) -ErrorAction SilentlyContinue){throw 'Existing Office processes preserved.'}
if(-not $OutputDirectory){$OutputDirectory=Join-Path $root ('artifacts/ribbon-runtime-'+[guid]::NewGuid().ToString('N'))}
$run=[IO.Path]::GetFullPath($OutputDirectory);New-Item -ItemType Directory $run|Out-Null
$candidate=(Resolve-Path (Join-Path $root "dist/$Architecture/openOfficetab.dll")).Path
$hash=(Get-FileHash $candidate).Hash
Add-Type -AssemblyName UIAutomationClient,UIAutomationTypes,System.Drawing
Add-Type @'
using System;using System.Runtime.InteropServices;
[ComVisible(true),ClassInterface(ClassInterfaceType.AutoDispatch)]
public class RibbonLabelProbe {public string Id {get;set;}}
public static class RibbonWindow {
 [DllImport("user32.dll")]public static extern bool SetForegroundWindow(IntPtr w);
 [DllImport("user32.dll")]public static extern IntPtr GetForegroundWindow();
 [DllImport("user32.dll")]static extern void SwitchToThisWindow(IntPtr w,bool alt);
 [DllImport("user32.dll")]public static extern bool IsWindowEnabled(IntPtr w);
 public static void Front(IntPtr w){SwitchToThisWindow(w,false);SetForegroundWindow(w);}
}
'@
$view=if($Architecture -eq 'x64'){'Registry64'}else{'Registry32'}
$registry=[Microsoft.Win32.RegistryKey]::OpenBaseKey('CurrentUser',$view)
$backups=@();$rows=@();$failure=$null
function Progress([string]$phase,[string]$hostName){@{phase=$phase;host=$hostName;workerPid=$PID;utc=[DateTime]::UtcNow.ToString('o')}|ConvertTo-Json|Set-Content (Join-Path $run 'progress.json')}
try{
 foreach($id in '{65f17021-3b6b-4c5e-b54b-512806431710}','{865f57da-724b-4f9c-a6d6-ac2065c70238}'){
  $path='Software\Classes\CLSID\'+$id+'\InprocServer32';$key=$registry.OpenSubKey($path,$true)
  if(-not $key){throw 'Existing installed registration required.'}
  try{$backups+=@{path=$path;value=$key.GetValue('')};$backups|Export-Clixml (Join-Path $run 'registration-before.xml');$key.SetValue('',$candidate)}finally{$key.Dispose()}
 }
 foreach($hostName in $selected){
  $app=$null;$docs=$null;$doc=$null;$addin=$null;$api=$null;$officePid=0;$started=$null
  $row=@{host=$hostName;loaded=$false;labels=$false;ribbonVisible=$false;exited=$false}
  try{
   Progress 'create' $hostName
   $app=New-Object -ComObject ($hostName+'.Application')
   $name=$processNames[$hostName]
   $process=@(Get-Process $name);if($process.Count -ne 1){throw 'Ambiguous Office instance.'}
   $officePid=$process[0].Id;$started=$process[0].StartTime.ToUniversalTime();$row.pid=$officePid;$row.startedUtc=$started.ToString('o');$row.officeVersion=$process[0].FileVersion
   $row|ConvertTo-Json|Set-Content (Join-Path $run ($hostName+'-owner.json'))
   $fixture=@{Word='word-demo.docx';Excel='excel-demo.xlsx';PowerPoint='powerpoint-demo.pptx'}[$hostName]
   $file=Join-Path $run $fixture;Copy-Item (Join-Path $root ('tests/fixtures/'+$fixture)) $file
   Progress 'open' $hostName
   if($hostName -eq 'Word'){$app.Visible=$true;$docs=$app.Documents;$doc=$docs.Open($file)}
   elseif($hostName -eq 'Excel'){$app.Visible=$true;$docs=$app.Workbooks;$doc=$docs.Open($file)}
   else{$app.Visible=-1;$docs=$app.Presentations;$doc=$docs.Open($file,0,0,-1)}
   $addin=$app.COMAddIns.Item('openOfficetab.Connect');$api=$addin.Object
   if(-not $addin.Connect -or -not $api){throw 'Add-in not connected.'}
   $modules=@([OpenOfficeTab.Desktop.Api]::ModulePaths($officePid)|Where-Object {$_ -ieq $candidate})
   if($modules.Count -ne 1 -or (Get-FileHash $modules[0]).Hash -ne $hash){throw 'Loaded DLL does not match candidate.'};$row.loaded=$true
   Progress 'ribbon' $hostName
   $state=$api.GetState()|ConvertFrom-Json;$window=[IntPtr][long]$state.views[0].hwnd
   [RibbonWindow]::Front($window);Start-Sleep -Milliseconds 500
   $element=[Windows.Automation.AutomationElement]::FromHandle($window)
   $condition=[Windows.Automation.AndCondition]::new([Windows.Automation.PropertyCondition]::new([Windows.Automation.AutomationElement]::NameProperty,'openOfficeTab'),[Windows.Automation.PropertyCondition]::new([Windows.Automation.AutomationElement]::ControlTypeProperty,[Windows.Automation.ControlType]::TabItem))
   $tab=$element.FindFirst([Windows.Automation.TreeScope]::Descendants,$condition)
   if(-not $tab){throw 'Custom Ribbon tab not found.'}
   $tab.GetCurrentPattern([Windows.Automation.SelectionItemPattern]::Pattern).Select();Start-Sleep -Milliseconds 500
   if(-not [RibbonWindow]::IsWindowEnabled($window)){throw 'A modal dialog blocked the Ribbon.'}
   $row.ribbonVisible=$tab.GetCurrentPattern([Windows.Automation.SelectionItemPattern]::Pattern).Current.IsSelected
   $commands=@('ootGroup','ootMixed','ootRestore','ootRecover','ootPinnedGroups');$labels=@()
   foreach($id in $commands){$probe=New-Object RibbonLabelProbe;$probe.Id=$id;$label=$api.GetLabel($probe);if(-not $label){throw 'Missing command label.'};$labels+=$label}
   $row.labels=$true;$row.labelValues=$labels
   if([RibbonWindow]::GetForegroundWindow() -ne $window){$row.screenshot='blocked-foreground-mismatch'}else{
    $bounds=$element.Current.BoundingRectangle
    $bitmap=[Drawing.Bitmap]::new([int]$bounds.Width,[int]$bounds.Height);$graphics=[Drawing.Graphics]::FromImage($bitmap)
    try{$graphics.CopyFromScreen([int]$bounds.X,[int]$bounds.Y,0,0,$bitmap.Size);$bitmap.Save((Join-Path $run ($hostName+'.png')));$row.screenshot='captured'}finally{$graphics.Dispose();$bitmap.Dispose()}
   }
  }finally{
   Progress 'cleanup' $hostName
   try{
    if($doc){if($doc.FullName -ine $file -or -not [bool]$doc.Saved){throw 'Unexpected/edited fixture preserved.'};if($hostName -eq 'Word'){[object]$choice=0;$doc.Close([ref]$choice)}elseif($hostName -eq 'Excel'){$doc.Close($false)}else{$doc.Close()}}
    if($app -and $docs -and $docs.Count -eq 0){Invoke-OotOfficeQuit -Application $app -HostName $hostName -WordSaveChanges 0}
   }finally{Release-OotOfficeReferences @($api,$addin,$doc,$docs,$app);$api=$null;$addin=$null;$doc=$null;$docs=$null;$app=$null;[GC]::Collect();[GC]::WaitForPendingFinalizers()}
   if($officePid){$row.exited=Wait-OotOfficeProcessExit -ProcessId $officePid -ProcessStartUtc $started}
   $rows+=$row
   if(-not $row.exited){throw 'Owned Office process remains.'}
  }
 }
}catch{$failure=$_.Exception.Message}
finally{
 foreach($backup in $backups){$key=$registry.OpenSubKey($backup.path,$true);try{if($key.GetValue('') -eq $candidate){$key.SetValue('',$backup.value)}else{$failure='Concurrent registration change preserved.'}}finally{$key.Dispose()}}
 $registry.Dispose()
 @{status=$(if($failure){'failed'}else{'passed'});error=$failure;architecture=$Architecture;dllSha256=$hash;hosts=$rows;errorReportingEnabled=$false}|ConvertTo-Json -Depth 6|Set-Content (Join-Path $run 'result.json') -Encoding UTF8
}
Write-Output $run
if($failure){throw $failure}
