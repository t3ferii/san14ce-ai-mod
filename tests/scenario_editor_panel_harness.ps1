# Panel raster check of the scenario editor (tests/scenario_editor_panel_harness.cpp): builds the harness, draws every panel state at
# 2560x1600, 1920x1080 and 1280x720 with the bundled Noto Sans KR into build\development\scenario_editor_panel\*.png and fails on a
# text-fit miss or a missing glyph. A mock check without the game, not an in-game check.
# -Press presses every spot of every page instead (tests/scenario_editor_press_checks.inl, about 20 minutes in three processes; -Page <a part of a page's name> =
# only those pages) and leaves presses*.tsv for tools/editor_press_table.py --doc (docs/SCENARIO_EDITOR_WIRING.md).
# -Public = the same pages compiled as the public DLL is (/DNO_RUNTIME_LOG): it has the same screen since 2026-12-19 (baseid-128).
param([switch]$KeepPictures,[switch]$Press,[switch]$Public,[string]$Page='')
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
        if($Public){$taskFlags+='/DNO_RUNTIME_LOG'}
        & cl.exe @taskFlags (Join-Path $PSScriptRoot 'scenario_editor_panel_harness.cpp') '/Fescenario_editor_panel_harness.exe' /link kernel32.lib user32.lib gdi32.lib imm32.lib d3d11.lib dxgi.lib
        if($LASTEXITCODE -ne 0){throw 'Panel harness compilation failed.'}
        if($Press) {
            Remove-Item -Path '.\presses*.tsv','.\press_*.txt' -ErrorAction SilentlyContinue
            $taskRuns=0..2 | ForEach-Object {
                $taskArgs='"{0}" "{1}" press {2} 3 {3}' -f (Join-Path $taskProject 'distribution\fonts'),(Join-Path $taskBuild 'png'),$_,$Page
                $taskRun=Start-Process -FilePath '.\scenario_editor_panel_harness.exe' -ArgumentList $taskArgs -NoNewWindow -PassThru -RedirectStandardOutput "press_$_.txt";$null=$taskRun.Handle;$taskRun
            }
            $taskRuns | Wait-Process
            Get-Content -Path '.\press_*.txt' -Encoding UTF8 | Where-Object {$_ -match 'MISS|CRASH|presses:'}
            if($taskRuns | Where-Object {$_.ExitCode -ne 0}){throw 'Press check: a spot does something else than it shows.'}
            if(-not $Page){& python -X utf8 (Join-Path $taskProject 'tools\editor_press_table.py') --doc (Join-Path $taskBuild 'presses?.tsv')}   # section 6 of the wiring table
            return
        }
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
