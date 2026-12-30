param()
# Traits 356..1355 and tactics 256..1255 (traits1227-5, 6): the tables and every place against the analysis copy of the EXE. Each exe also writes its relays for
# tools/extra_trait_bench.py and tools/extra_tactic_bench.py. Mock checks, never the live game.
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
        foreach($taskCase in @(
            @{name='extra_traits_fixture';source='extra_traits_fixture';defines=@();arguments=@($taskExe)},
            @{name='extra_tactics_fixture';source='extra_tactics_fixture';defines=@();arguments=@($taskExe)})) {
            $taskDefines=$taskCase.defines;$taskArguments=$taskCase.arguments
            & cl.exe /nologo /W4 /WX /utf-8 /O2 /MT /std:c++17 /EHsc $taskDefines (Join-Path $taskProject "tests/$($taskCase.source).cpp") "/Fe$($taskCase.name).exe" "/Fo$($taskCase.name).obj" /link kernel32.lib
            if($LASTEXITCODE -ne 0){throw "$($taskCase.name) build failed"}
            $taskResult=& "./$($taskCase.name).exe" $taskArguments
            $taskCode=$LASTEXITCODE;$taskResult
            if($taskCode -ne 0){throw "$($taskCase.name) failed"}
            $taskLines+=($taskResult | Select-Object -Last 1)
        }
        [IO.File]::WriteAllText((Join-Path $taskProject 'build/extra_traits_fixture.json'),('['+($taskLines -join ',')+']'),(New-Object Text.UTF8Encoding($false)))
    } finally {Pop-Location}
} finally {$env:PATH=$taskSavedPath;$env:INCLUDE=$taskSavedInclude;$env:LIB=$taskSavedLib}
