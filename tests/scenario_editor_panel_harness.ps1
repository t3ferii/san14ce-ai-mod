# Panel raster check of the scenario editor (tests/scenario_editor_panel_harness.cpp): builds the harness, draws every panel state at
# 2560x1600, 1920x1080 and 1280x720 with the bundled Noto Sans KR into build\development\scenario_editor_panel\*.png and fails on a
# text-fit miss or a missing glyph. A mock check without the game, not an in-game check.
param([switch]$KeepPictures)
$ErrorActionPreference='Stop'
$taskProject=Split-Path -Parent $PSScriptRoot
$taskBuild=Join-Path $taskProject 'build\development\scenario_editor_panel'
[void][IO.Directory]::CreateDirectory($taskBuild)
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231'
$taskSdk='C:\Program Files (x86)\Windows Kits\10';$taskVersion='10.0.26100.0'
$taskSavedPath=$env:PATH;$taskSavedInclude=$env:INCLUDE;$taskSavedLib=$env:LIB
try {
    $env:PATH="$taskVc\bin\Hostx64\x64;$taskSavedPath"
    $env:INCLUDE="$taskVc\include;$taskSdk\Include\$taskVersion\ucrt;$taskSdk\Include\$taskVersion\shared;$taskSdk\Include\$taskVersion\um"
    $env:LIB="$taskVc\lib\x64;$taskSdk\Lib\$taskVersion\ucrt\x64;$taskSdk\Lib\$taskVersion\um\x64"
    Push-Location -LiteralPath $taskBuild
    try {
        Get-ChildItem -LiteralPath $taskBuild -Filter '*.png' -ErrorAction SilentlyContinue | Remove-Item -Force
        $taskFlags=@('/nologo','/W4','/WX','/wd4505','/utf-8','/O2','/MT','/std:c++17','/EHsc','/I',(Join-Path $taskProject 'src'))
        & cl.exe @taskFlags (Join-Path $PSScriptRoot 'scenario_editor_panel_harness.cpp') '/Fescenario_editor_panel_harness.exe' /link kernel32.lib user32.lib gdi32.lib imm32.lib d3d11.lib dxgi.lib
        if($LASTEXITCODE -ne 0){throw 'Panel harness compilation failed.'}
        $taskResult=& '.\scenario_editor_panel_harness.exe' (Join-Path $taskProject 'distribution\fonts') (Join-Path $taskBuild 'png')
        $taskCode=$LASTEXITCODE
        $taskResult
        $taskSummary=$taskResult | Select-Object -Last 1
        [IO.File]::WriteAllText((Join-Path $taskBuild 'result.json'),$taskSummary,(New-Object Text.UTF8Encoding($false)))
        if($taskCode -ne 0){throw 'Panel harness: wrong face or missing glyphs.'}
        if(($taskSummary | ConvertFrom-Json).misses -ne 0){throw 'Panel harness: text-fit misses.'}
    } finally {
        Pop-Location
        if(-not $KeepPictures){Remove-Item -LiteralPath (Join-Path $taskBuild 'png') -Recurse -Force -ErrorAction SilentlyContinue}
    }
} finally {$env:PATH=$taskSavedPath;$env:INCLUDE=$taskSavedInclude;$env:LIB=$taskSavedLib}
