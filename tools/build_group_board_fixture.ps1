param()
# group_board: mock check of 부대 배치판 (list, round portraits, relay plan).
$ErrorActionPreference='Stop'
$taskProject=Split-Path -Parent $PSScriptRoot
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231'
$taskSdk='C:\Program Files (x86)\Windows Kits\10';$taskVersion='10.0.26100.0'
$taskSavedPath=$env:PATH;$taskSavedInclude=$env:INCLUDE;$taskSavedLib=$env:LIB
try {
    $env:PATH="$taskVc\bin\Hostx64\x64;$taskSavedPath"
    $env:INCLUDE="$taskVc\include;$taskSdk\Include\$taskVersion\ucrt;$taskSdk\Include\$taskVersion\shared;$taskSdk\Include\$taskVersion\um"
    $env:LIB="$taskVc\lib\x64;$taskSdk\Lib\$taskVersion\ucrt\x64;$taskSdk\Lib\$taskVersion\um\x64"
    Push-Location -LiteralPath (Join-Path $taskProject 'build/development')
    try {
        & cl.exe /nologo /W4 /WX /utf-8 /O2 /MT /std:c++17 /EHsc (Join-Path $taskProject 'tests/group_board_fixture.cpp') /Fegroup_board_fixture.exe /link kernel32.lib gdi32.lib user32.lib
        if($LASTEXITCODE -ne 0){throw 'Group board fixture build failed'}
        $taskResult=& './group_board_fixture.exe' '.'
        if($LASTEXITCODE -ne 0){throw 'Group board fixture failed'}
        [IO.File]::WriteAllText((Join-Path $taskProject 'build/group_board_fixture.json'),($taskResult | Select-Object -Last 1),(New-Object Text.UTF8Encoding($false)))
        $taskResult
        # the ten calls in the real EXE image (mapped, not run), with the package's own flags of tools/build_split.ps1
        $taskExe=Join-Path $taskProject 'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe'
        $taskLine=Get-Content -LiteralPath (Join-Path $taskProject 'tools/build_split.ps1') -Encoding UTF8 | Where-Object {$_.StartsWith('$taskFlags=')}
        Invoke-Expression $taskLine
        & cl.exe @taskFlags "/I$(Join-Path $taskProject 'src')" (Join-Path $taskProject 'tests/group_board_hooks_fixture.cpp') /Fegroup_board_hooks_fixture.exe /link kernel32.lib gdi32.lib user32.lib
        if($LASTEXITCODE -ne 0){throw 'Group board hook fixture build failed'}
        & './group_board_hooks_fixture.exe' $taskExe
        if($LASTEXITCODE -ne 0){throw 'Group board hook fixture failed'}
    } finally {Pop-Location}
} finally {$env:PATH=$taskSavedPath;$env:INCLUDE=$taskSavedInclude;$env:LIB=$taskSavedLib}
