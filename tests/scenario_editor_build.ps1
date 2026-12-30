$ErrorActionPreference='Stop'
$taskProject=Split-Path -Parent $PSScriptRoot
$taskBuild=Join-Path $taskProject 'build\development\scenario_editor'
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
        # ships1226-14: the formation pictures of the new ships, on a real D3D11 device (WARP)
        & cl.exe /nologo /W4 /WX /wd4505 /utf-8 /O2 /MT /std:c++17 /EHsc (Join-Path $PSScriptRoot 'ship_marks_fixture.cpp') '/Foship_marks_fixture.obj' '/Feship_marks_fixture.exe' /link kernel32.lib d3d11.lib
        if($LASTEXITCODE -ne 0){throw 'Ship picture fixture compilation failed.'}
        & .\ship_marks_fixture.exe;if($LASTEXITCODE -ne 0){throw 'Ship picture fixture failed.'}
        # troops1227: the models of the troops on land, the pool they come from and the machine code of the relay
        & cl.exe /nologo /W4 /WX /wd4505 /utf-8 /O2 /MT /std:c++17 /EHsc (Join-Path $PSScriptRoot 'troop_look_fixture.cpp') '/Fotroop_look_fixture.obj' '/Fetroop_look_fixture.exe' /link kernel32.lib
        if($LASTEXITCODE -ne 0){throw 'Troop model fixture compilation failed.'}
        & .\troop_look_fixture.exe;if($LASTEXITCODE -ne 0){throw 'Troop model fixture failed.'}
        # edui1227: where the face stands in the nine windows of 얼굴 맞추기, and how a made face ends at its edges
        & cl.exe /nologo /W4 /WX /wd4505 /utf-8 /O2 /MT /std:c++17 /EHsc (Join-Path $PSScriptRoot 'face_screens_test.cpp') '/Foface_screens_test.obj' '/Feface_screens_test.exe' /link kernel32.lib user32.lib gdi32.lib
        if($LASTEXITCODE -ne 0){throw 'Face window test compilation failed.'}
        & .\face_screens_test.exe;if($LASTEXITCODE -ne 0){throw 'Face window test failed.'}
        # formrules1228: the formation rules for the original scenarios (values, text) and their window (presses, keys, words, pictures)
        foreach($taskName in 'scenario_common_forms_fixture','form_window_fixture') {
            & cl.exe /nologo /W4 /WX /wd4505 /utf-8 /O2 /MT /bigobj /std:c++17 /EHsc (Join-Path $PSScriptRoot "$taskName.cpp") "/Fo$taskName.obj" "/Fe$taskName.exe" /link kernel32.lib user32.lib gdi32.lib
            if($LASTEXITCODE -ne 0){throw "$taskName compilation failed."}
            & ".\$taskName.exe";if($LASTEXITCODE -ne 0){throw "$taskName failed."}
        }
        # both modes at once: each compiles to its own object file and runs on its own
        $taskRuns=@();foreach($taskMode in @('diagnostic','release')) {
            $taskFlags=@('/nologo','/W4','/WX','/wd4505','/utf-8','/O2','/MT','/std:c++17','/EHsc')
            if($taskMode -eq 'release'){$taskFlags+='/DNO_RUNTIME_LOG'}
            $taskExe="scenario_editor_${taskMode}.exe"
            $taskLine='cl.exe '+($taskFlags -join ' ')+' "'+(Join-Path $PSScriptRoot 'scenario_editor_fixture.cpp')+'" "/Fo'+"scenario_editor_$taskMode.obj"+'" "/Fe'+$taskExe+'" /link kernel32.lib && .\'+$taskExe
            $taskLog=Join-Path $taskBuild "${taskMode}_run.txt"
            $taskProcess=Start-Process cmd.exe -ArgumentList '/d','/s','/c',('"'+$taskLine+'"') -WorkingDirectory $taskBuild -NoNewWindow -PassThru -RedirectStandardOutput $taskLog -RedirectStandardError "$taskLog.err"
            $null=$taskProcess.Handle;$taskRuns+=@{mode=$taskMode;process=$taskProcess;log=$taskLog}
        }
        foreach($taskRun in $taskRuns){$taskRun.process.WaitForExit()}
        foreach($taskRun in $taskRuns) {
            $taskMode=$taskRun.mode;$taskResult=@(Get-Content -LiteralPath $taskRun.log -Encoding UTF8);$taskResult
            if($taskRun.process.ExitCode -ne 0){Get-Content -LiteralPath "$($taskRun.log).err" -Encoding UTF8;throw "Scenario editor $taskMode compilation or fixture failed."}
            [IO.File]::WriteAllText((Join-Path $taskBuild "${taskMode}_result.json"),($taskResult | Select-Object -Last 1),(New-Object Text.UTF8Encoding($false)))
        }
    } finally {Pop-Location}
} finally {$env:PATH=$taskSavedPath;$env:INCLUDE=$taskSavedInclude;$env:LIB=$taskSavedLib}
