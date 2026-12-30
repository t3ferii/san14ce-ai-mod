# The release DLLs with the editor's test service (SEDIT_LAB), for the tests of tools/original_bench.py that hand a scenario to the editor. Never shipped:
#   powershell -File tools/build_release_lab.ps1; python -X utf8 tools/original_bench.py --kind lab
# Before a public release (docs/PUBLISH.md 1). Flags = those of the release variant of tools/build_split.ps1.
$ErrorActionPreference='Stop'
$taskProject=Split-Path -Parent $PSScriptRoot;$taskSrc=Join-Path $taskProject 'src'
$taskFrom=Join-Path $taskProject 'build\development\loader_split';$taskTo=Join-Path $taskProject 'build\development\loader_split_lab'
[void][IO.Directory]::CreateDirectory($taskTo);Copy-Item -Path (Join-Path $taskFrom '*.dll') -Destination $taskTo -Force
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231';$taskSdk='C:\Program Files (x86)\Windows Kits\10';$taskVersion='10.0.26100.0'
$env:PATH="$taskVc\bin\Hostx64\x64;$env:PATH";$env:INCLUDE="$taskVc\include;$taskSdk\Include\$taskVersion\ucrt;$taskSdk\Include\$taskVersion\shared;$taskSdk\Include\$taskVersion\um"
$env:LIB="$taskVc\lib\x64;$taskSdk\Lib\$taskVersion\ucrt\x64;$taskSdk\Lib\$taskVersion\um\x64"
$taskText=Get-Content -LiteralPath (Join-Path $PSScriptRoot 'build_split.ps1') -Raw -Encoding UTF8
if($taskText -notmatch "(?m)^\`$taskFlags=@\(([^)]*)\)"){throw 'The flags of build_split.ps1 were not found.'}
$taskFlags=@([regex]::Matches($Matches[1],"'([^']+)'") | ForEach-Object {$_.Groups[1].Value} | ForEach-Object {if($_ -eq '/wd4505'){'/we4505'}else{$_}})
Push-Location $taskTo
try {
    & cl.exe @taskFlags /DNO_RUNTIME_LOG /DSEDIT_LAB /LD "/I$taskSrc" /bigobj /MP2 (Join-Path $taskSrc 'scenario_editor_dll.cpp') (Join-Path $taskSrc 'scenario_editor_rows.cpp') /FeSAN14_ScenarioEditor.dll /link kernel32.lib user32.lib gdi32.lib
    if($LASTEXITCODE -ne 0){throw 'The editor with its test service was not built.'}
} finally {Pop-Location}
