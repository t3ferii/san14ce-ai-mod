# Panel raster check of the scenario editor (tests/scenario_editor_panel_harness.cpp): builds the harness, draws every panel state at
# 2560x1600, 1920x1080 and 1280x720 with the bundled Noto Sans KR and fails on a text-fit miss or a missing glyph. -KeepPictures also
# writes the pages to build\development\scenario_editor_panel\png. A mock check without the game, not an in-game check.
# Drawing letters keeps every other part waiting (one page took 12.6 s alone and 85 s beside two others, 2026-12-25). So the plain check puts no letters on the pages
# (SEDIT_NO_INK: they are measured and judged all the same) and its parts run side by side; -Public draws the pages with their letters. The same letters over the same dots are asked of Windows once (ink_again, edui1228-33), so those run side by side too.
# A part that fails stops the others at once.
# tools/run_checks.py runs the parts itself, beside everything else (edui1228-34): -BuildOnly = only the program (once a run: SAN14_CHECK_RUN names the run), -Part '<name>' = one part of
# scenario_editor_panel_parts.json, -Press -Lane <0..5> = one sixth of the pages, -Press -Gather = what is judged over all six. The list of parts stands in that file alone.
# -Press presses every spot of every page instead (tests/scenario_editor_press_checks.inl); -Page <a part of a page's name> =
# only those pages) and leaves presses*.tsv for tools/editor_press_table.py --doc (docs/SCENARIO_EDITOR_WIRING.md).
# -Walk presses in long mixed rows (te1222-52, tests/scenario_editor_walk_checks.inl) from row -From for -Seconds; the plain check does the first ten. One process: two draw no faster.
# -Public = the same pages compiled as the public DLL is (/DNO_RUNTIME_LOG): it has the same screen since 2026-12-19 (baseid-128).
param([switch]$KeepPictures,[switch]$Press,[switch]$Public,[string]$Page='',[switch]$BuildOnly,[string]$Part='',[int]$Lane=-1,[switch]$Gather,[switch]$Walk,[int]$From=1000,[int]$Steps=80,[int]$Seconds=300)
$ErrorActionPreference='Stop'
$taskProject=Split-Path -Parent $PSScriptRoot
$taskBuild=Join-Path $taskProject $(if($Press){'build\development\scenario_editor_press'}elseif($Public){'build\development\scenario_editor_panel_public'}else{'build\development\scenario_editor_panel'})   # a folder each: they do not meet
[void][IO.Directory]::CreateDirectory($taskBuild)
$taskBuilt=$BuildOnly -or $Part -or $Lane -ge 0 -or $Gather;$taskLanesAll=6
if($taskBuilt){$taskExe=Join-Path $taskProject $(if($Public){'build\development\scenario_editor_panel_public'}else{'build\development\scenario_editor_panel'});$taskStamp=Join-Path $taskExe 'built.txt';[void][IO.Directory]::CreateDirectory($taskExe)}
if($BuildOnly -and $env:SAN14_CHECK_RUN -and (Test-Path -LiteralPath $taskStamp) -and [IO.File]::ReadAllText($taskStamp) -eq $env:SAN14_CHECK_RUN){'built in this run already';return}
function Start-Lane([int]$n,[int]$of,[string]$from) {   # one share of the pages, in a folder of its own
    $f=Join-Path $taskBuild "press$n";if(Test-Path -LiteralPath $f){Remove-Item -LiteralPath $f -Recurse -Force};[void][IO.Directory]::CreateDirectory($f);Copy-Item -LiteralPath $from -Destination $f
    $a='"{0}" "{1}" press {2} {3} {4}' -f (Join-Path $taskProject 'distribution\fonts'),(Join-Path $taskBuild 'png'),$n,$of,$Page
    $r=Start-Process -FilePath (Join-Path $f 'scenario_editor_panel_harness.exe') -WorkingDirectory $f -ArgumentList $a -NoNewWindow -PassThru -RedirectStandardOutput (Join-Path $taskBuild "press_$n.txt");$null=$r.Handle;try{$r.PriorityClass='BelowNormal'}catch{};$r
}
function Test-Presses {   # section 6 of the wiring table, and user 2026-12-27: nothing that was there may disappear
    & python -X utf8 (Join-Path $taskProject 'tools\editor_press_table.py') --doc (Join-Path $taskBuild 'presses?.tsv');if($LASTEXITCODE){throw 'The table of the presses was not made.'}
    & python -X utf8 (Join-Path $taskProject 'tools\editor_parity.py') (Join-Path $taskBuild 'presses?.tsv') | Select-String 'GONE|editor_parity';if($LASTEXITCODE){throw 'Something the editor could do before edui1227 is gone.'}
}
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231'
$taskSdk='C:\Program Files (x86)\Windows Kits\10';$taskVersion='10.0.26100.0'
$taskSavedPictures=$env:SEDIT_NO_PICTURES;$env:SEDIT_NO_PICTURES=if($KeepPictures){$null}else{'1'}   # hookret1225-9: 1.2 GB of pictures were written only to be deleted
$taskSavedInk=$env:SEDIT_NO_INK;$env:SEDIT_NO_INK=$null
$taskSavedPath=$env:PATH;$taskSavedInclude=$env:INCLUDE;$taskSavedLib=$env:LIB
try {
    $env:PATH="$taskVc\bin\Hostx64\x64;$taskSavedPath"
    $env:INCLUDE="$taskVc\include;$taskSdk\Include\$taskVersion\ucrt;$taskSdk\Include\$taskVersion\shared;$taskSdk\Include\$taskVersion\um"
    $env:LIB="$taskVc\lib\x64;$taskSdk\Lib\$taskVersion\ucrt\x64;$taskSdk\Lib\$taskVersion\um\x64"
    Push-Location -LiteralPath $taskBuild
    try {
        if($taskBuilt -and -not $BuildOnly) {
            $taskProgram=Join-Path $taskExe 'scenario_editor_panel_harness.exe';$taskMade=if(Test-Path -LiteralPath $taskStamp){[IO.File]::ReadAllText($taskStamp)}   # no stamp: the build was broken off and the program there is an old one
            if($null -eq $taskMade -or $taskMade -ne [string]$env:SAN14_CHECK_RUN){throw 'The program was not built in this run (-BuildOnly).'}
            if($Gather) {
                $taskGone=@(0..($taskLanesAll-1) | Where-Object {-not (Test-Path -LiteralPath ".\press$_\presses$_.tsv")});if($taskGone){throw "No presses of lane $taskGone."}
                Remove-Item -Path '.\presses*.tsv' -ErrorAction SilentlyContinue;0..($taskLanesAll-1) | ForEach-Object {Copy-Item -LiteralPath ".\press$_\presses$_.tsv" -Destination '.'};Test-Presses;return
            }
            if($Lane -ge 0) {
                if(-not $Press -or $Lane -ge $taskLanesAll){throw 'No such lane.'}
                $env:SEDIT_NO_INK='1';$taskRun=Start-Lane $Lane $taskLanesAll $taskProgram;$taskRun.WaitForExit();$taskText=@(Get-Content -LiteralPath ".\press_$Lane.txt" -Encoding UTF8)
                $taskText | Where-Object {$_ -match 'MISS|CRASH|presses:'};if($taskRun.ExitCode -ne 0){throw 'Press check: a spot does something else than it shows.'};return
            }
            $taskNames=@((Get-Content -LiteralPath (Join-Path $PSScriptRoot 'scenario_editor_panel_parts.json') -Raw -Encoding UTF8 | ConvertFrom-Json) | ForEach-Object {$_.name});$taskAt=[Array]::IndexOf($taskNames,$Part)
            if($taskAt -lt 0){throw "No part named $Part."}
            $taskFolder=Join-Path $taskBuild "part$taskAt";if(Test-Path -LiteralPath $taskFolder){Remove-Item -LiteralPath $taskFolder -Recurse -Force};[void][IO.Directory]::CreateDirectory($taskFolder);Copy-Item -LiteralPath $taskProgram -Destination $taskFolder
            $env:SEDIT_NO_INK=if($Public -and $Part -match '^(old|screen) '){$null}else{'1'}
            $taskRun=Start-Process -FilePath (Join-Path $taskFolder 'scenario_editor_panel_harness.exe') -WorkingDirectory $taskFolder -ArgumentList ('"{0}" "{1}" {2}' -f (Join-Path $taskProject 'distribution\fonts'),(Join-Path $taskFolder 'png'),$Part) -NoNewWindow -PassThru -RedirectStandardOutput "part$taskAt.txt"
            $null=$taskRun.Handle;$taskRun.WaitForExit();$taskText=@(Get-Content -LiteralPath ".\part$taskAt.txt" -Encoding UTF8);$taskText
            if($taskRun.ExitCode -ne 0){throw "Panel harness: part $taskAt ($Part) failed with $($taskRun.ExitCode): wrong face, missing glyphs, a crash or a failed check."}
            if(($taskText[-1] | ConvertFrom-Json).misses -ne 0){throw 'Panel harness: text-fit misses.'}
            return
        }
        if($taskBuilt){Remove-Item -LiteralPath $taskStamp -ErrorAction SilentlyContinue}
        Get-ChildItem -LiteralPath $taskBuild -Filter '*.png' -ErrorAction SilentlyContinue | Remove-Item -Force
        $taskFlags=@('/nologo','/W4','/WX','/wd4505','/utf-8','/O2','/MT','/bigobj','/std:c++17','/EHsc','/I',(Join-Path $taskProject 'src'))
        if($Public){$taskFlags+='/DNO_RUNTIME_LOG'}
        & cl.exe @taskFlags (Join-Path $PSScriptRoot 'scenario_editor_panel_harness.cpp') '/Fescenario_editor_panel_harness.exe' /link kernel32.lib user32.lib gdi32.lib imm32.lib d3d11.lib dxgi.lib
        if($LASTEXITCODE -ne 0){throw 'Panel harness compilation failed.'}
        if($BuildOnly){[IO.File]::WriteAllText($taskStamp,[string]$env:SAN14_CHECK_RUN);return}
        if($Walk) {
            $taskArgs='"{0}" "{1}" walk {2} 100000 {3} {4}' -f (Join-Path $taskProject 'distribution\fonts'),(Join-Path $taskBuild 'png'),$From,$Steps,$Seconds
            $taskRun=Start-Process -FilePath '.\scenario_editor_panel_harness.exe' -ArgumentList $taskArgs -NoNewWindow -PassThru -RedirectStandardOutput 'walk.txt';$null=$taskRun.Handle;$taskRun.WaitForExit()
            Get-Content -LiteralPath '.\walk.txt' -Encoding UTF8
            if($taskRun.ExitCode -ne 0){throw 'Walk check: a mixed row of presses went wrong.'}
            return
        }
        if($Press) {
            Remove-Item -Path '.\presses*.tsv','.\press_*.txt' -ErrorAction SilentlyContinue
            $taskLanes=if($Page -or (Get-Process -Name 'SAN14CE_KO' -ErrorAction SilentlyContinue)){1}else{6};if(-not $KeepPictures){$env:SEDIT_NO_INK='1'}   # the pages shared out; a dot stands for the words, so a press that changes only words is seen
            $taskRuns=@(0..($taskLanes-1) | ForEach-Object {Start-Lane $_ $taskLanes '.\scenario_editor_panel_harness.exe'})
            $taskRuns | ForEach-Object {$_.WaitForExit()};$env:SEDIT_NO_INK=$null
            0..($taskLanes-1) | ForEach-Object {Copy-Item -LiteralPath ".\press$_\presses$_.tsv" -Destination '.' -ErrorAction SilentlyContinue}
            Get-Content -Path '.\press_*.txt' -Encoding UTF8 | Where-Object {$_ -match 'MISS|CRASH|presses:'}
            if($taskRuns | Where-Object {$_.ExitCode -ne 0}){throw 'Press check: a spot does something else than it shows.'}
            if(-not $Page){Test-Presses}
            return
        }
        # the old panel and the new screen, a size each, each in a folder of its own (the check writes presets beside the exe)
        $taskParts=@((Get-Content -LiteralPath (Join-Path $PSScriptRoot 'scenario_editor_panel_parts.json') -Raw -Encoding UTF8 | ConvertFrom-Json) | ForEach-Object {$_.name})
        # edui1227-35: the wide rows at three sizes, one of them with everything full; 저장 with a disk that says no; broken files. layout (edui1227-30): no button of any page out of its row
        $taskJobs=if(Get-Process -Name 'SAN14CE_KO' -ErrorAction SilentlyContinue){3}else{[Math]::Min(8,[Math]::Max(2,[int]([Environment]::ProcessorCount/2)))}
        $taskWait=New-Object Collections.Generic.List[object];$taskRuns=@();$taskOn=@();$taskBad=$null;$taskClock=[Diagnostics.Stopwatch]::StartNew()
        # the longest first; ink = with its letters
        $taskLong=@('saving 0 3','saving 1 3','saving 2 3','names 1','names 0','screen 1','screen 0','screen 2','old 0','old 1','old 2')
        0..($taskParts.Count-1) | Sort-Object {$i=$taskLong.IndexOf($taskParts[$_]);if($i -lt 0){99}else{$i}},{$_} | ForEach-Object {$taskWait.Add([pscustomobject]@{index=$_;name=$taskParts[$_];ink=[bool]($KeepPictures -or ($Public -and $taskParts[$_] -match '^(old|screen) '));run=$null;from=0;seconds=0})}
        try {
            while($taskWait.Count -or $taskOn.Count) {
                foreach($taskOne in @($taskOn | Where-Object {$_.run.HasExited})) {
                    $taskOne.run.WaitForExit();$taskOne.seconds=$taskClock.Elapsed.TotalSeconds-$taskOne.from;$taskOn=@($taskOn | Where-Object {$_ -ne $taskOne});$taskRuns+=$taskOne
                    if($taskOne.run.ExitCode -ne 0 -and -not $taskBad){$taskBad=$taskOne}
                }
                if($taskBad){break}
                while($taskWait.Count -and $taskOn.Count -lt $taskJobs) {
                    $taskOne=$taskWait[0]
                    [void]$taskWait.Remove($taskOne);$taskFolder=Join-Path $taskBuild "part$($taskOne.index)"
                    if(Test-Path -LiteralPath $taskFolder){Remove-Item -LiteralPath $taskFolder -Recurse -Force}   # what a stopped run left there is not this run's
                    [void][IO.Directory]::CreateDirectory($taskFolder);Copy-Item -LiteralPath '.\scenario_editor_panel_harness.exe' -Destination $taskFolder
                    $env:SEDIT_NO_INK=if($taskOne.ink){$null}else{'1'}
                    $taskArgs='"{0}" "{1}" {2}' -f (Join-Path $taskProject 'distribution\fonts'),(Join-Path $taskBuild 'png'),$taskOne.name
                    $taskOne.from=$taskClock.Elapsed.TotalSeconds
                    $taskOne.run=Start-Process -FilePath (Join-Path $taskFolder 'scenario_editor_panel_harness.exe') -WorkingDirectory $taskFolder -ArgumentList $taskArgs -NoNewWindow -PassThru -RedirectStandardOutput "part$($taskOne.index).txt";$null=$taskOne.run.Handle
                    try{$taskOne.run.PriorityClass='BelowNormal'}catch{}
                    $taskOn+=$taskOne
                }
                Start-Sleep -Milliseconds 100
            }
        } finally {$env:SEDIT_NO_INK=$null;foreach($taskOne in $taskOn){if(-not $taskOne.run.HasExited){try{$taskOne.run.Kill();$taskOne.run.WaitForExit()}catch{}}}}
        $taskRuns | Sort-Object seconds -Descending | ForEach-Object {'  part {0} ({1}): {2:N0} s{3}' -f $_.index,$_.name,$_.seconds,$(if($_.ink){', with its letters'}else{''})}
        '  all parts: {0:N0} s, {1} at once' -f $taskClock.Elapsed.TotalSeconds,$taskJobs
        if($taskBad){Get-Content -LiteralPath ".\part$($taskBad.index).txt" -Encoding UTF8;throw "Panel harness: part $($taskBad.index) ($($taskBad.name)) failed with $($taskBad.run.ExitCode): wrong face, missing glyphs, a crash or a failed check. The other parts were stopped."}
        $taskTexts=0..($taskParts.Count-1) | ForEach-Object {,@(Get-Content -LiteralPath ".\part$_.txt" -Encoding UTF8)}
        $taskTexts | ForEach-Object {$_}
        $taskSummary=($taskTexts | ForEach-Object {$_[-1]}) -join "`n"
        [IO.File]::WriteAllText((Join-Path $taskBuild 'result.json'),$taskSummary,(New-Object Text.UTF8Encoding($false)))
        if($taskTexts | Where-Object {($_[-1] | ConvertFrom-Json).misses -ne 0}){throw 'Panel harness: text-fit misses.'}
    } finally {
        Pop-Location
        if(-not $KeepPictures){Remove-Item -LiteralPath (Join-Path $taskBuild 'png') -Recurse -Force -ErrorAction SilentlyContinue}
    }
} finally {$env:SEDIT_NO_PICTURES=$taskSavedPictures;$env:SEDIT_NO_INK=$taskSavedInk;$env:PATH=$taskSavedPath;$env:INCLUDE=$taskSavedInclude;$env:LIB=$taskSavedLib}
