# Builds and checks a public release package in one command (docs/PUBLISH.md section 1). Publishes nothing.
#   powershell -File tools/build_release.ps1 -Version v18.8 -Previous v18.7.1 [-Layout build/input_package]
# 2026-12-17 (user 「시간 줄이기」): same checks as the separate commands, but the installer builds beside the DLLs, the two ZIP checks
# run together, and the diagnostic DLLs are not built (the public package never uses them). Everything runs without caches.
param([Parameter(Mandatory)][string]$Version,[Parameter(Mandatory)][string]$Previous,[string]$Layout='build/input_package')
$ErrorActionPreference='Stop'
$taskProject=Split-Path -Parent $PSScriptRoot;Set-Location -LiteralPath $taskProject
$taskId=$Version.Replace('.','_').Replace('-','_');$taskReport="build/share_package_$Version.json"
$taskLogs=Join-Path $taskProject 'build\release_logs';[void][IO.Directory]::CreateDirectory($taskLogs)
if(Test-Path -LiteralPath "build/public_${taskId}_package"){throw "build/public_${taskId}_package already exists; remove it before building $Version again."}
if(-not (Test-Path -LiteralPath "dist/SAN14_AI_${Previous}_integrated.zip")){throw "dist/SAN14_AI_${Previous}_integrated.zip is missing (update check)."}
$taskTimes=[ordered]@{};$taskAll=[Diagnostics.Stopwatch]::StartNew()
$taskPs='powershell.exe';$taskRun='-NoProfile -ExecutionPolicy Bypass -File '
# Runs every item at the same time; each is name, program, argument line. Output goes to build\release_logs\<name>.log.
function Invoke-Stage([string]$Stage,[object[]]$Items) {
    $w=[Diagnostics.Stopwatch]::StartNew();$run=@()
    foreach($i in $Items){
        $log=Join-Path $taskLogs ($i.Name+'.log')
        $p=Start-Process -FilePath $i.File -ArgumentList $i.Args -WorkingDirectory $taskProject -NoNewWindow -PassThru -RedirectStandardOutput $log -RedirectStandardError ($log+'.err')
        [void]$p.Handle;$run+=@{Name=$i.Name;Process=$p;Log=$log}
    }
    foreach($r in $run){$r.Process.WaitForExit()}
    $bad=@($run | Where-Object {$_.Process.ExitCode -ne 0})
    foreach($r in $bad){Write-Host ('--- '+$r.Name+' failed ('+$r.Process.ExitCode+')');Get-Content -LiteralPath $r.Log,($r.Log+'.err') -Encoding UTF8 -Tail 25 | Write-Host}
    $taskTimes[$Stage]=[int]$w.Elapsed.TotalSeconds;Write-Host ('[{0,4}s] {1}' -f $taskTimes[$Stage],$Stage)
    if($bad.Count){throw ('Release build stopped at: '+$Stage)}
}
Invoke-Stage 'checks' @(@{Name='checks';File=$taskPs;Args=$taskRun+'tools\check_feature.ps1 -Feature dll-split -NoCache'})
Invoke-Stage 'DLLs + installer' @(
    @{Name='dlls';File=$taskPs;Args=$taskRun+'tools\build_split.ps1 -NoCache'},
    @{Name='installer';File=$taskPs;Args=$taskRun+'tools\build_installer.ps1 -NoCache'})
Invoke-Stage 'package' @(@{Name='prepare';File='python';Args="-B -X utf8 tools/prepare_public_release.py $Version --layout `"$Layout`""})
Invoke-Stage 'ZIP' @(@{Name='zip';File='python';Args="-B -X utf8 tools/build_share.py --payload build/public_${taskId}_package --report $taskReport"})
Invoke-Stage 'ZIP checks' @(
    @{Name='verify_share';File='python';Args="-B -X utf8 tests/verify_share.py $taskReport"},
    @{Name='verify_update';File='python';Args="-B -X utf8 tests/verify_release_update.py $Previous $Version"})
Write-Host ('{0} ready in {1}s: {2}' -f $Version,[int]$taskAll.Elapsed.TotalSeconds,(Get-Content -LiteralPath $taskReport -Raw -Encoding UTF8 | ConvertFrom-Json).zip)
