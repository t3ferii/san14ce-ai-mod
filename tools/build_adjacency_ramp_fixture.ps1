param([string]$Image="",[string]$World="")
# adjramp1226: region charges, file format. -Image <unpacked EXE> -World <recorded world>: the original machine code with our hooks in it.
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
        & cl.exe /nologo /W4 /WX /utf-8 /O2 /MT /std:c++17 /EHsc (Join-Path $taskProject 'tests/adjacency_ramp_fixture.cpp') /Feadjacency_ramp_fixture.exe /link kernel32.lib user32.lib advapi32.lib
        if($LASTEXITCODE -ne 0){throw 'Adjacency ramp fixture build failed'}
        $taskResult=& './adjacency_ramp_fixture.exe' @(@($Image,$World) | Where-Object {$_})
        if($LASTEXITCODE -ne 0){$taskResult;throw 'Adjacency ramp fixture failed'}
        [IO.File]::WriteAllText((Join-Path $taskProject 'build/adjacency_ramp_fixture.json'),($taskResult | Select-Object -Last 1),(New-Object Text.UTF8Encoding($false)))
        $taskResult
    } finally {Pop-Location}
} finally {$env:PATH=$taskSavedPath;$env:INCLUDE=$taskSavedInclude;$env:LIB=$taskSavedLib}
