# te1222 terrain editing v3: tests/terrain_shape_fixture.cpp, diagnostic and release. Mock check, no game.
$ErrorActionPreference='Stop'
$taskProject=Split-Path -Parent $PSScriptRoot
$taskBuild=Join-Path $taskProject 'build\development\terrain_shape'
[void][IO.Directory]::CreateDirectory($taskBuild)
$taskGame=''
$taskRootFile=Join-Path (Split-Path -Parent $taskProject) 'game_root.txt'
if(Test-Path -LiteralPath $taskRootFile){$taskGame=([IO.File]::ReadAllText($taskRootFile)).Trim()}   # the shipped maps are read only, and only when they are there
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231'
$taskSdk='C:\Program Files (x86)\Windows Kits\10';$taskVersion='10.0.26100.0'
$taskSavedPath=$env:PATH;$taskSavedInclude=$env:INCLUDE;$taskSavedLib=$env:LIB
try {
    $env:PATH="$taskVc\bin\Hostx64\x64;$taskSavedPath"
    $env:INCLUDE="$taskVc\include;$taskSdk\Include\$taskVersion\ucrt;$taskSdk\Include\$taskVersion\shared;$taskSdk\Include\$taskVersion\um"
    $env:LIB="$taskVc\lib\x64;$taskSdk\Lib\$taskVersion\ucrt\x64;$taskSdk\Lib\$taskVersion\um\x64"
    Push-Location -LiteralPath $taskBuild
    try {
        # Both builds at once: compile, then run (each about 10 seconds with the shipped maps).
        $taskRuns=foreach($taskMode in @('diagnostic','release')) {
            $taskFlags=@('/nologo','/W4','/WX','/wd4505','/utf-8','/O2','/MT','/std:c++17','/EHsc')
            if($taskMode -eq 'release'){$taskFlags+='/DNO_RUNTIME_LOG'}
            $taskExe="terrain_shape_${taskMode}.exe"
            & cl.exe @taskFlags (Join-Path $PSScriptRoot 'terrain_shape_fixture.cpp') "/Fe$taskExe" "/Foterrain_shape_${taskMode}.obj" /link kernel32.lib d3d11.lib d3dcompiler.lib | Out-Host
            if($LASTEXITCODE -ne 0){throw "Terrain shape $taskMode compilation failed."}
            $taskArgs='"{0}" "{1}"' -f (Join-Path $taskProject 'data\performance'),(Join-Path $taskGame '0000\MapExCe.bin')
            $taskRun=Start-Process -FilePath ".\$taskExe" -ArgumentList $taskArgs -NoNewWindow -PassThru -RedirectStandardOutput "$taskMode.txt" -RedirectStandardError "$taskMode.err.txt";$null=$taskRun.Handle
            $taskRun
        }
        $taskRuns | Wait-Process
        foreach($taskMode in @('diagnostic','release')){Get-Content -Encoding UTF8 "$taskMode.txt","$taskMode.err.txt"}
        if($taskRuns | Where-Object {$_.ExitCode -ne 0}){throw 'Terrain shape fixture failed.'}
    } finally {Pop-Location}
} finally {$env:PATH=$taskSavedPath;$env:INCLUDE=$taskSavedInclude;$env:LIB=$taskSavedLib}
