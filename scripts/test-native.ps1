param([ValidateSet('x64','x86')][string]$Architecture='x64')
$ErrorActionPreference='Stop'
$taskRoot=Split-Path $PSScriptRoot -Parent
$vswhere=Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$vsPath=& $vswhere -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if(-not $vsPath){throw 'C++ build tools are required.'}
$vcvars=Join-Path $vsPath 'VC\Auxiliary\Build\vcvarsall.bat'
$testBuild=Join-Path $taskRoot "build\native-tests\$Architecture"
New-Item -ItemType Directory -Force -Path $testBuild | Out-Null
$batch=@"
@echo off
call "$vcvars" $Architecture >nul
if not "%errorlevel%"=="0" exit /b 1
cd /d "$testBuild"
cl /nologo /std:c++17 /utf-8 /EHsc /W4 /WX /MT /DUNICODE /D_UNICODE "$taskRoot\tests\mixed-store-test.cpp" /Fe:"$testBuild\mixed-store-test.exe" /link user32.lib advapi32.lib
if not "%errorlevel%"=="0" exit /b 1
"$testBuild\mixed-store-test.exe"
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /W4 /WX /MT /DUNICODE /D_UNICODE "$taskRoot\tests\runtime-log-test.cpp" /Fe:"$testBuild\runtime-log-test.exe" /link ole32.lib shell32.lib user32.lib
if not "%errorlevel%"=="0" exit /b 1
"$testBuild\runtime-log-test.exe"
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /W4 /WX /MT "$taskRoot\tests\rename-test.cpp" /Fe:"$testBuild\rename-test.exe"
if not "%errorlevel%"=="0" exit /b 1
"$testBuild\rename-test.exe"
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /W4 /WX /MT "$taskRoot\tests\visual-groups-test.cpp" /Fe:"$testBuild\visual-groups-test.exe"
if not "%errorlevel%"=="0" exit /b 1
"$testBuild\visual-groups-test.exe"
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /W4 /WX /MT /DUNICODE /D_UNICODE "$taskRoot\tests\visual-workspace-test.cpp" "$taskRoot\src\visual-workspace.cpp" "$taskRoot\src\storage.cpp" /Fe:"$testBuild\visual-workspace-test.exe" /link ole32.lib user32.lib
if not "%errorlevel%"=="0" exit /b 1
"$testBuild\visual-workspace-test.exe"
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /W4 /WX /MT "$taskRoot\tests\layout-test.cpp" /Fe:"$testBuild\layout-test.exe"
if not "%errorlevel%"=="0" exit /b 1
"$testBuild\layout-test.exe"
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /W4 /WX /MT "$taskRoot\tests\ribbon-shadow-test.cpp" /Fe:"$testBuild\ribbon-shadow-test.exe" /link user32.lib comctl32.lib
if not "%errorlevel%"=="0" exit /b 1
"$testBuild\ribbon-shadow-test.exe"
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /W4 /WX /MT /DUNICODE /D_UNICODE "$taskRoot\tests\rename-session-test.cpp" "$taskRoot\src\addin.cpp" "$taskRoot\src\session.cpp" "$taskRoot\src\features.cpp" "$taskRoot\src\tabs.cpp" "$taskRoot\src\storage.cpp" "$taskRoot\src\settings.cpp" "$taskRoot\src\persistence.cpp" "$taskRoot\src\theme.cpp" "$taskRoot\src\window-coordinator.cpp" "$taskRoot\src\mixed-office.cpp" "$taskRoot\src\visual-groups.cpp" "$taskRoot\src\visual-workspace.cpp" /Fe:"$testBuild\rename-session-test.exe" /link ole32.lib oleaut32.lib user32.lib gdi32.lib gdiplus.lib comctl32.lib comdlg32.lib shell32.lib advapi32.lib uuid.lib
if not "%errorlevel%"=="0" exit /b 1
"$testBuild\rename-session-test.exe"
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /W4 /WX /MT /DUNICODE /D_UNICODE "$taskRoot\tests\appearance-test.cpp" "$taskRoot\src\addin.cpp" "$taskRoot\src\session.cpp" "$taskRoot\src\features.cpp" "$taskRoot\src\tabs.cpp" "$taskRoot\src\storage.cpp" "$taskRoot\src\settings.cpp" "$taskRoot\src\persistence.cpp" "$taskRoot\src\theme.cpp" "$taskRoot\src\window-coordinator.cpp" "$taskRoot\src\mixed-office.cpp" "$taskRoot\src\visual-groups.cpp" "$taskRoot\src\visual-workspace.cpp" /Fe:"$testBuild\appearance-test.exe" /link ole32.lib oleaut32.lib user32.lib gdi32.lib gdiplus.lib comctl32.lib comdlg32.lib shell32.lib advapi32.lib uuid.lib
if not "%errorlevel%"=="0" exit /b 1
"$testBuild\appearance-test.exe"
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /W4 /WX /MT /DUNICODE /D_UNICODE "$taskRoot\tests\window-state-test.cpp" "$taskRoot\src\addin.cpp" "$taskRoot\src\session.cpp" "$taskRoot\src\features.cpp" "$taskRoot\src\tabs.cpp" "$taskRoot\src\storage.cpp" "$taskRoot\src\settings.cpp" "$taskRoot\src\persistence.cpp" "$taskRoot\src\theme.cpp" "$taskRoot\src\window-coordinator.cpp" "$taskRoot\src\mixed-office.cpp" "$taskRoot\src\visual-groups.cpp" "$taskRoot\src\visual-workspace.cpp" /Fe:"$testBuild\window-state-test.exe" /link ole32.lib oleaut32.lib user32.lib gdi32.lib gdiplus.lib comctl32.lib comdlg32.lib shell32.lib advapi32.lib uuid.lib
if not "%errorlevel%"=="0" exit /b 1
"$testBuild\window-state-test.exe"
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /W4 /WX /MT /DUNICODE /D_UNICODE "$taskRoot\tests\persistence-test.cpp" "$taskRoot\src\addin.cpp" "$taskRoot\src\session.cpp" "$taskRoot\src\features.cpp" "$taskRoot\src\tabs.cpp" "$taskRoot\src\storage.cpp" "$taskRoot\src\settings.cpp" "$taskRoot\src\persistence.cpp" "$taskRoot\src\theme.cpp" "$taskRoot\src\window-coordinator.cpp" "$taskRoot\src\mixed-office.cpp" "$taskRoot\src\visual-groups.cpp" "$taskRoot\src\visual-workspace.cpp" /Fe:"$testBuild\persistence-test.exe" /link ole32.lib oleaut32.lib user32.lib gdi32.lib gdiplus.lib comctl32.lib comdlg32.lib shell32.lib advapi32.lib uuid.lib
if not "%errorlevel%"=="0" exit /b 1
"$testBuild\persistence-test.exe"
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /W4 /WX /MT /DUNICODE /D_UNICODE "$taskRoot\tests\frame-close-test.cpp" "$taskRoot\src\addin.cpp" "$taskRoot\src\session.cpp" "$taskRoot\src\features.cpp" "$taskRoot\src\tabs.cpp" "$taskRoot\src\storage.cpp" "$taskRoot\src\settings.cpp" "$taskRoot\src\persistence.cpp" "$taskRoot\src\theme.cpp" "$taskRoot\src\window-coordinator.cpp" "$taskRoot\src\mixed-office.cpp" "$taskRoot\src\visual-groups.cpp" "$taskRoot\src\visual-workspace.cpp" /Fe:"$testBuild\frame-close-test.exe" /link ole32.lib oleaut32.lib user32.lib gdi32.lib gdiplus.lib comctl32.lib comdlg32.lib shell32.lib advapi32.lib uuid.lib
if not "%errorlevel%"=="0" exit /b 1
"$testBuild\frame-close-test.exe"
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /W4 /WX /MT /DUNICODE /D_UNICODE "$taskRoot\tests\localization-test.cpp" "$taskRoot\src\addin.cpp" "$taskRoot\src\session.cpp" "$taskRoot\src\features.cpp" "$taskRoot\src\tabs.cpp" "$taskRoot\src\storage.cpp" "$taskRoot\src\settings.cpp" "$taskRoot\src\persistence.cpp" "$taskRoot\src\theme.cpp" "$taskRoot\src\window-coordinator.cpp" "$taskRoot\src\mixed-office.cpp" "$taskRoot\src\visual-groups.cpp" "$taskRoot\src\visual-workspace.cpp" /Fe:"$testBuild\localization-test.exe" /link ole32.lib oleaut32.lib user32.lib gdi32.lib gdiplus.lib comctl32.lib comdlg32.lib shell32.lib advapi32.lib uuid.lib
if not "%errorlevel%"=="0" exit /b 1
"$testBuild\localization-test.exe"
if not "%errorlevel%"=="0" exit /b 1
cl /nologo /std:c++17 /utf-8 /EHsc /W4 /WX /MT /DUNICODE /D_UNICODE "$taskRoot\tests\active-selection-test.cpp" "$taskRoot\src\addin.cpp" "$taskRoot\src\session.cpp" "$taskRoot\src\features.cpp" "$taskRoot\src\tabs.cpp" "$taskRoot\src\storage.cpp" "$taskRoot\src\settings.cpp" "$taskRoot\src\persistence.cpp" "$taskRoot\src\theme.cpp" "$taskRoot\src\window-coordinator.cpp" "$taskRoot\src\mixed-office.cpp" "$taskRoot\src\visual-groups.cpp" "$taskRoot\src\visual-workspace.cpp" /Fe:"$testBuild\active-selection-test.exe" /link ole32.lib oleaut32.lib user32.lib gdi32.lib gdiplus.lib comctl32.lib comdlg32.lib shell32.lib advapi32.lib uuid.lib
if not "%errorlevel%"=="0" exit /b 1
"$testBuild\active-selection-test.exe"
if not "%errorlevel%"=="0" exit /b 1
"@
$batchPath=Join-Path $testBuild 'test.cmd'
[IO.File]::WriteAllText($batchPath,$batch,[Text.UTF8Encoding]::new($false))
& $env:ComSpec /d /c $batchPath
if($LASTEXITCODE -ne 0){throw 'Native tests failed.'}
