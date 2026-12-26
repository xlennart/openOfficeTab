if(-not ('OfficeRot' -as [type])){
Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
using System.Runtime.InteropServices.ComTypes;
public static class OfficeRot {
 [DllImport("ole32.dll",CharSet=CharSet.Unicode)] static extern int CLSIDFromProgID(string s,out Guid g);
 [DllImport("oleaut32.dll")] static extern int GetActiveObject(ref Guid g,IntPtr reserved,[MarshalAs(UnmanagedType.IUnknown)] out object o);
 [DllImport("ole32.dll")] static extern int GetRunningObjectTable(int reserved,out IRunningObjectTable table);
 [DllImport("ole32.dll")] static extern int CreateBindCtx(int reserved,out IBindCtx context);
 public static object Attach(string name){Guid g;Marshal.ThrowExceptionForHR(CLSIDFromProgID(name+".Application",out g));object o;Marshal.ThrowExceptionForHR(GetActiveObject(ref g,IntPtr.Zero,out o));return o;}
 // BindToMoniker can launch another automation instance when a file is not
 // registered yet. Enumerate only already-running objects instead.
 public static object AttachFile(string path){
  IRunningObjectTable table=null;IBindCtx context=null;IEnumMoniker items=null;
  try{
   Marshal.ThrowExceptionForHR(GetRunningObjectTable(0,out table));
   Marshal.ThrowExceptionForHR(CreateBindCtx(0,out context));
   table.EnumRunning(out items);IMoniker[] current=new IMoniker[1];
   while(items.Next(1,current,IntPtr.Zero)==0){
    try{string name;current[0].GetDisplayName(context,null,out name);
     if(name.IndexOf(path,StringComparison.OrdinalIgnoreCase)>=0){object value;table.GetObject(current[0],out value);return value;}
    }catch(COMException){}finally{Marshal.ReleaseComObject(current[0]);}
   }
   throw new COMException("Fixture is not registered in the running object table yet.",unchecked((int)0x800401E3));
  }finally{if(items!=null)Marshal.ReleaseComObject(items);if(context!=null)Marshal.ReleaseComObject(context);if(table!=null)Marshal.ReleaseComObject(table);}
 }
}

'@
}

# These helpers are for isolated test clients. Callers must establish fixture
# ownership before requesting Quit; releasing references alone does not quit Office.
function Invoke-OotOfficeQuit {
 param([Parameter(Mandatory)]$Application,[Parameter(Mandatory)][ValidateSet('Word','Excel','PowerPoint')][string]$HostName,[int]$WordSaveChanges=-2)
 if($HostName -eq 'Word'){
  # Word's Application.Quit takes a by-reference VARIANT. Quit(0) can be
  # rejected by Windows PowerShell before Office receives the request.
  [object]$choice=$WordSaveChanges
  $Application.Quit([ref]$choice)
 }else{$Application.Quit()}
}

function Release-OotOfficeReferences {
 param([object[]]$References,[switch]$Borrowed)
 foreach($reference in $References){
  try{
  if($null -ne $reference -and [Runtime.InteropServices.Marshal]::IsComObject($reference)){
    if($Borrowed){[void][Runtime.InteropServices.Marshal]::ReleaseComObject($reference)}else{[void][Runtime.InteropServices.Marshal]::FinalReleaseComObject($reference)}
  }
  }catch [Runtime.InteropServices.InvalidComObjectException]{}
 }
}

function Wait-OotOfficeProcessExit {
 # The window may close before Excel finishes shutting down on the guest.
 param([Parameter(Mandatory)][int]$ProcessId,[Parameter(Mandatory)][datetime]$ProcessStartUtc,[ValidateRange(0,30000)][int]$TimeoutMilliseconds=30000)
 $process=Get-Process -Id $ProcessId -ErrorAction SilentlyContinue
 if(-not $process){return $true}
 try{
  if($process.StartTime.ToUniversalTime().Ticks -ne $ProcessStartUtc.ToUniversalTime().Ticks){return $true}
  return $process.WaitForExit($TimeoutMilliseconds)
 }finally{$process.Dispose()}
}

function Stop-OotOwnedEmptyOffice {
 param([Parameter(Mandatory)][ValidateSet('Word','Excel','PowerPoint')][string]$HostName,[Parameter(Mandatory)][int]$ProcessId,[Parameter(Mandatory)][datetime]$ProcessStartUtc)
 $result=[ordered]@{host=$HostName;pid=$ProcessId;startedUtc=$ProcessStartUtc.ToUniversalTime().ToString('o');status='preserved';reason='identity-mismatch'}
 $name=@{Word='WINWORD';Excel='EXCEL';PowerPoint='POWERPNT'}[$HostName]
 $process=Get-Process -Id $ProcessId -ErrorAction SilentlyContinue
 if(-not $process){$result.status='passed';$result.reason='already-exited';return [pscustomobject]$result}
 $app=$null;$documents=$null;$windows=$null;$protected=$null
 try{
  if($process.ProcessName -ne $name -or $process.StartTime.ToUniversalTime().Ticks -ne $ProcessStartUtc.ToUniversalTime().Ticks){return [pscustomobject]$result}
  # ROT binding is application-wide. Never attach if another instance could
  # be selected, and never dismiss an existing documentless start window.
  if(@(Get-Process $name -ErrorAction SilentlyContinue).Count -ne 1){$result.reason='ambiguous-process';return [pscustomobject]$result}
  if($process.MainWindowHandle -ne 0){$result.reason='window-present';return [pscustomobject]$result}
  $app=[OfficeRot]::Attach($HostName)
  # Assign inside the branch. Returning a COM collection through switch's
  # pipeline enumerates it and can substitute a Document for Documents.
  if($HostName -eq 'Word'){$documents=$app.Documents}elseif($HostName -eq 'Excel'){$documents=$app.Workbooks}else{$documents=$app.Presentations}
  $windows=$app.Windows;$protected=$app.ProtectedViewWindows
  $result.documents=$documents.Count;$result.windows=$windows.Count;$result.protectedViews=$protected.Count
  if($result.documents -ne 0 -or $result.windows -ne 0 -or $result.protectedViews -ne 0){$result.reason='documents-or-windows-present';return [pscustomobject]$result}
  $process.Refresh()
  if($process.HasExited){$result.status='passed';$result.reason='already-exited';return [pscustomobject]$result}
  if($process.MainWindowHandle -ne 0 -or $documents.Count -ne 0 -or $windows.Count -ne 0 -or $protected.Count -ne 0){$result.reason='state-changed';return [pscustomobject]$result}
  # Use Office's default save behavior even for an empty process: a document
  # arriving concurrently must not be silently discarded.
  $app.Quit()
  $result.status='pending';$result.reason='quit-returned'
 }catch{
  $result.status='failed';$result.reason='quit-or-inspection-failed';$result.hresult=$_.Exception.GetBaseException().HResult
 }finally{
  # An observer may share an RCW with its caller. Drop only the references
  # acquired above; FinalRelease here would invalidate the caller's objects.
  Release-OotOfficeReferences @($protected,$windows,$documents,$app) -Borrowed
  $protected=$null;$windows=$null;$documents=$null;$app=$null
  [GC]::Collect();[GC]::WaitForPendingFinalizers()
  $process.Dispose()
 }
 if($result.status -in @('pending','failed')){
  # Excel can exit between the process lookup and ROT attachment. An absent
  # ROT entry is not a cleanup failure if this exact process has exited.
  if(Wait-OotOfficeProcessExit -ProcessId $ProcessId -ProcessStartUtc $ProcessStartUtc){
   if($result.status -eq 'failed'){$result.reason='exited-during-inspection'}
   $result.status='passed'
  }else{$result.status='failed';if($result.reason -eq 'quit-returned'){$result.reason='process-remains'}}
 }
 return [pscustomobject]$result
}
