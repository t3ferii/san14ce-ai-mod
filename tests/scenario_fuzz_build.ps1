# map1224-80: broken and random scenario files under the address checker (tests/scenario_fuzz_fixture.cpp). Three kinds at once, -Seconds each. Not an in-game check.
param([int]$Seconds=40,[int]$Seed=1,[string[]]$Files=@(),[string[]]$ArtFiles=@(),[switch]$NoBuild)
$ErrorActionPreference='Stop'
$taskBuild=Join-Path (Split-Path -Parent $PSScriptRoot) 'build\development\scenario_fuzz';[void][IO.Directory]::CreateDirectory($taskBuild)
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231';$taskSdk='C:\Program Files (x86)\Windows Kits\10';$taskVersion='10.0.26100.0'
$taskSavedPath=$env:PATH;$taskSavedInclude=$env:INCLUDE;$taskSavedLib=$env:LIB
try {
    $env:PATH="$taskVc\bin\Hostx64\x64;$taskSavedPath"
    $env:INCLUDE="$taskVc\include;$taskSdk\Include\$taskVersion\ucrt;$taskSdk\Include\$taskVersion\shared;$taskSdk\Include\$taskVersion\um"
    $env:LIB="$taskVc\lib\x64;$taskSdk\Lib\$taskVersion\ucrt\x64;$taskSdk\Lib\$taskVersion\um\x64"
    Push-Location -LiteralPath $taskBuild
    try {
        if(-not $NoBuild){& cl.exe /nologo /W4 /WX /wd4505 /wd5072 /utf-8 /O1 /Zi /MT /std:c++17 /EHsc /fsanitize=address (Join-Path $PSScriptRoot 'scenario_fuzz_fixture.cpp') /Fo:fuzz.obj /Fd:fuzz.pdb /Fe:fuzz.exe /link kernel32.lib;if($LASTEXITCODE){throw 'fuzz fixture did not compile'}}
        $taskRuns=@(foreach($taskKind in 'text','ops','art') {
            $taskGiven=@(if($taskKind -eq 'art'){$ArtFiles}elseif($taskKind -eq 'text'){$Files}) | ForEach-Object {'"'+$_+'"'}
            $p=Start-Process -FilePath (Join-Path $taskBuild 'fuzz.exe') -ArgumentList (@($taskKind,$Seed,$Seconds)+$taskGiven) -WorkingDirectory $taskBuild -NoNewWindow -PassThru -RedirectStandardOutput "$taskBuild\$taskKind.txt" -RedirectStandardError "$taskBuild\$taskKind.err"
            $null=$p.Handle;@{kind=$taskKind;p=$p}
        })
        $taskBad=0;foreach($r in $taskRuns){$r.p.WaitForExit();Get-Content -LiteralPath "$taskBuild\$($r.kind).txt" -Encoding UTF8 | Select-Object -Last 8
            if($r.p.ExitCode){$taskBad++;"FAILED $($r.kind) exit $($r.p.ExitCode), seed $(Get-Content -LiteralPath "$taskBuild\fuzz_$($r.kind)_last.txt")";Get-Content -LiteralPath "$taskBuild\$($r.kind).err" | Where-Object {$_ -match 'ERROR|READ|WRITE|#[0-9]+ '} | Select-Object -First 14}}
        if($taskBad){exit 1}
    } finally {Pop-Location}
} finally {$env:PATH=$taskSavedPath;$env:INCLUDE=$taskSavedInclude;$env:LIB=$taskSavedLib}
