param()
# Base number extension (development/archive/docs_20261227/BASE_EXT_PLAN.md): the pure model, then the stage 1 hooks on the analysis copy of the EXE (both DLL builds:
# diagnostic and public /DNO_RUNTIME_LOG). Mock checks, never the live game.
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
        $taskExe=Join-Path $taskProject 'build\ui_native_analysis\editor83_b25953386\game.exe.unpacked.exe'
        $taskLines=@()
        & python -X utf8 (Join-Path $taskProject 'tools/base_ext_sites.py') --check   # the list of patched places is current
        if($LASTEXITCODE -ne 0){throw 'base_ext_sites.inl is not current'}
        foreach($taskCase in @(
            @{name='base_ext_model_fixture';source='base_ext_model_fixture';defines=@();arguments=@()},
            @{name='base_ext_hooks_fixture';source='base_ext_hooks_fixture';defines=@();arguments=@($taskExe)},
            @{name='base_ext_hooks_public_fixture';source='base_ext_hooks_fixture';defines=@('/DNO_RUNTIME_LOG');arguments=@($taskExe)},
            @{name='duel_ground_fixture';source='duel_ground_fixture';defines=@();arguments=@($taskExe)},   # the duel stage on a changed map (docs/DUEL_STAGE_GROUND.md)
            @{name='duel_ground_public_fixture';source='duel_ground_fixture';defines=@('/DNO_RUNTIME_LOG');arguments=@($taskExe)})) {
            $taskDefines=$taskCase.defines;$taskArguments=$taskCase.arguments
            & cl.exe /nologo /W4 /WX /utf-8 /O2 /MT /std:c++17 /EHsc $taskDefines (Join-Path $taskProject "tests/$($taskCase.source).cpp") "/Fe$($taskCase.name).exe" "/Fo$($taskCase.name).obj" /link kernel32.lib
            if($LASTEXITCODE -ne 0){throw "$($taskCase.name) build failed"}
            $taskResult=& "./$($taskCase.name).exe" $taskArguments
            $taskCode=$LASTEXITCODE;$taskResult
            if($taskCode -ne 0){throw "$($taskCase.name) failed"}
            $taskLines+=($taskResult | Select-Object -Last 1)
        }
        [IO.File]::WriteAllText((Join-Path $taskProject 'build/base_ext_fixture.json'),('['+($taskLines -join ',')+']'),(New-Object Text.UTF8Encoding($false)))
    } finally {Pop-Location}
} finally {$env:PATH=$taskSavedPath;$env:INCLUDE=$taskSavedInclude;$env:LIB=$taskSavedLib}
