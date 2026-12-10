# Builds build\ui_preview\ui_preview_tool.exe: tests\ui_preview_tool.cpp, the offline preview painter, with src\delegate_region_paint.h
# (the DLL's own region drawing code). Not a DLL and never installed; tools\ui_preview.py calls it.
$ErrorActionPreference = 'Stop'
$taskProject = Split-Path -Parent $PSScriptRoot
$taskOut = Join-Path $taskProject 'build\ui_preview'
$taskVc = 'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231'
$taskSdk = 'C:\Program Files (x86)\Windows Kits\10'
$taskSdkVersion = '10.0.26100.0'
$taskSavedPath = $env:PATH; $taskSavedInclude = $env:INCLUDE; $taskSavedLib = $env:LIB
try {
    $env:PATH = "$taskVc\bin\Hostx64\x64;$taskSavedPath"
    $env:INCLUDE = "$taskVc\include;$taskSdk\Include\$taskSdkVersion\ucrt;$taskSdk\Include\$taskSdkVersion\shared;$taskSdk\Include\$taskSdkVersion\um"
    $env:LIB = "$taskVc\lib\x64;$taskSdk\Lib\$taskSdkVersion\ucrt\x64;$taskSdk\Lib\$taskSdkVersion\um\x64"
    [void][IO.Directory]::CreateDirectory($taskOut)
    Push-Location -LiteralPath $taskOut
    try {
        & cl.exe /nologo /W4 /WX /wd4505 /utf-8 /O2 /MT /std:c++17 /EHsc ('/I' + (Join-Path $taskProject 'src')) (Join-Path $taskProject 'tests\ui_preview_tool.cpp') /Feui_preview_tool.exe /link kernel32.lib user32.lib gdi32.lib
        if ($LASTEXITCODE -ne 0) { throw "ui_preview_tool build failed ($LASTEXITCODE)" }
    } finally { Pop-Location }
} finally { $env:PATH = $taskSavedPath; $env:INCLUDE = $taskSavedInclude; $env:LIB = $taskSavedLib }
