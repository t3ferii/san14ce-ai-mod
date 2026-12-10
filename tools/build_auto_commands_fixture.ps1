param()
# 2026-12-08 (위임 창): auto_commands pure policy (의리 단계, 포상 대상, 탐색 제외, 쪽, .autocmd v1/v2).
$ErrorActionPreference='Stop'
$taskProject=Split-Path -Parent $PSScriptRoot
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231'
$taskSdk='C:\Program Files (x86)\Windows Kits\10';$taskVersion='10.0.26100.0'
$taskSavedPath=$env:PATH;$taskSavedInclude=$env:INCLUDE;$taskSavedLib=$env:LIB
try {
    $env:PATH="$taskVc\bin\Hostx64\x64;$taskSavedPath"
    $env:INCLUDE="$taskVc\include;$taskSdk\Include\$taskVersion\ucrt;$taskSdk\Include\$taskVersion\shared;$taskSdk\Include\$taskVersion\um"
    $env:LIB="$taskVc\lib\x64;$taskSdk\Lib\$taskVersion\ucrt\x64;$taskSdk\Lib\$taskVersion\um\x64"
    $taskOut=Join-Path $taskProject 'build/development'
    New-Item -ItemType Directory -Force $taskOut | Out-Null
    Push-Location -LiteralPath $taskOut
    try {
        & cl.exe /nologo /W4 /WX /utf-8 /O2 /MT /std:c++17 /EHsc (Join-Path $taskProject 'tests/auto_commands_policy_fixture.cpp') /Feauto_commands_policy_fixture.exe | Out-Null
        if($LASTEXITCODE -ne 0){throw 'Auto commands fixture build failed'}
        $taskResult=& './auto_commands_policy_fixture.exe'
        if($LASTEXITCODE -ne 0){throw 'Auto commands fixture failed'}
        $taskResult
    } finally {Pop-Location}
} finally {$env:PATH=$taskSavedPath;$env:INCLUDE=$taskSavedInclude;$env:LIB=$taskSavedLib}
