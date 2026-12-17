param()
# game_view: the generated header matches its inputs and rules, then every accessor reads what the raw read it replaces reads.
$ErrorActionPreference='Stop'
$taskProject=Split-Path -Parent $PSScriptRoot
& python -B -X utf8 (Join-Path $taskProject 'tools/gen_game_view.py') --selftest
if($LASTEXITCODE -ne 0){throw 'game_view generator selftest failed'}
& python -B -X utf8 (Join-Path $taskProject 'tools/gen_game_view.py') --check
if($LASTEXITCODE -ne 0){throw 'game_view header check failed'}
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231'
$taskSdk='C:\Program Files (x86)\Windows Kits\10';$taskVersion='10.0.26100.0'
$taskSavedPath=$env:PATH;$taskSavedInclude=$env:INCLUDE;$taskSavedLib=$env:LIB
try {
    $env:PATH="$taskVc\bin\Hostx64\x64;$taskSavedPath"
    $env:INCLUDE="$taskVc\include;$taskSdk\Include\$taskVersion\ucrt;$taskSdk\Include\$taskVersion\shared;$taskSdk\Include\$taskVersion\um"
    $env:LIB="$taskVc\lib\x64;$taskSdk\Lib\$taskVersion\ucrt\x64;$taskSdk\Lib\$taskVersion\um\x64"
    $taskOut=Join-Path $taskProject 'build/development'
    New-Item -ItemType Directory -Force -Path $taskOut | Out-Null
    Push-Location -LiteralPath $taskOut
    try {
        & cl.exe /nologo /W4 /WX /utf-8 /O2 /MT /std:c++17 /EHsc (Join-Path $taskProject 'tests/game_view_fixture.cpp') /Fegame_view_fixture.exe /link kernel32.lib
        if($LASTEXITCODE -ne 0){throw 'game_view fixture build failed'}
        $taskResult=& './game_view_fixture.exe'
        if($LASTEXITCODE -ne 0){throw 'game_view fixture failed'}
        [IO.File]::WriteAllText((Join-Path $taskProject 'build/game_view_fixture.json'),($taskResult | Select-Object -Last 1),(New-Object Text.UTF8Encoding($false)))
        $taskResult
    } finally {Pop-Location}
} finally {$env:PATH=$taskSavedPath;$env:INCLUDE=$taskSavedInclude;$env:LIB=$taskSavedLib}
