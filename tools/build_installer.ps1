# Builds the GUI installer (WinForms, .NET Framework 4.x) into build\development\installer.
# Writes nothing outside build\development; release tools copy the result into a package.
param([switch]$NoCache)
$ErrorActionPreference='Stop'
# 2026-12-08 (설치 속도): every input of the compile and the three checks is hashed; when the key equals the last
# passing build and the exe is unchanged, the build is skipped (local_install -CheckOnly -Gui then install -Gui built it twice).
# -NoCache forces a full build (use it before a public release).
$taskProject=Split-Path -Parent $PSScriptRoot
$taskOut=Join-Path $taskProject 'build\development\installer'
[void][IO.Directory]::CreateDirectory($taskOut)
$taskCsc='C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\Roslyn\csc.exe'
if(-not [IO.File]::Exists($taskCsc)){$taskCsc=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319\csc.exe'}
$taskFramework=Join-Path $env:WINDIR 'Microsoft.NET\Framework64\v4.0.30319'
$taskExe=Join-Path $taskOut 'AI모드_설치관리자.exe'
$taskCache=Join-Path $taskOut 'build_installer.cache.json'
function Get-InstallerKey {
    $files=New-Object System.Collections.Generic.List[string]
    foreach($d in 'installer','src','distribution','tests'){$dir=Join-Path $taskProject $d;if(Test-Path -LiteralPath $dir){Get-ChildItem -LiteralPath $dir -File -Recurse | Where-Object {$d -ne 'tests' -or $_.Extension -in '.py','.ps1'} | ForEach-Object {$files.Add($_.FullName)}}}
    foreach($f in 'FeatureSelect.ps1','SplitManage.ps1','build\input_package\manifest.json','development\installer_map.json','build\library\library.json','docs\CREDITS.md','tools\build_share.py','tools\build_installer.ps1'){$q=Join-Path $taskProject $f;if(Test-Path -LiteralPath $q){$files.Add($q)}}
    $sb=New-Object System.Text.StringBuilder
    [void]$sb.AppendLine($taskCsc)
    foreach($f in ($files | Sort-Object -Unique)){[void]$sb.AppendLine($f.Substring($taskProject.Length)+' '+(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash)}
    $sha=[Security.Cryptography.SHA256]::Create();try{-join ($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($sb.ToString())) | ForEach-Object {$_.ToString('x2')})}finally{$sha.Dispose()}
}
$taskRefs=@('mscorlib.dll','System.dll','System.Core.dll','System.Drawing.dll','System.Windows.Forms.dll','System.IO.Compression.dll','System.IO.Compression.FileSystem.dll','System.Web.Extensions.dll','System.Xaml.dll','WPF\WindowsBase.dll','WPF\PresentationCore.dll','WPF\PresentationFramework.dll','WPF\WindowsFormsIntegration.dll') | ForEach-Object { '/reference:' + (Join-Path $taskFramework $_) }
# 2026-12-19: pictures of the skin (art.*) and the feature photos/videos (media.<feature id>.*, tools/installer_media.py) live inside the EXE.
$taskInstaller=Join-Path $taskProject 'installer'
$taskSources=@(Get-ChildItem -LiteralPath $taskInstaller -Filter '*.cs' -File | Sort-Object Name | ForEach-Object {$_.FullName})
$taskResources=@(foreach($kind in 'art','media'){$dir=Join-Path $taskInstaller $kind;if(Test-Path -LiteralPath $dir){Get-ChildItem -LiteralPath $dir -File | Where-Object {$_.Extension -in '.jpg','.png','.ico','.mp4'} | Sort-Object Name | ForEach-Object {'/resource:'+$_.FullName+','+$kind+'.'+$_.Name}}})
$taskIcon=Join-Path $taskInstaller 'art\app.ico'
if(Test-Path -LiteralPath $taskIcon){$taskResources+=('/win32icon:'+$taskIcon)}
if(-not (Test-Path -LiteralPath (Join-Path $taskProject 'build\library\library.json'))){& uv run --no-project --with numpy --with pillow python -X utf8 (Join-Path $taskProject 'tools\library_build.py');if($LASTEXITCODE -ne 0){throw 'The list of the library (tools/library_build.py) failed.'}}
$taskKey=Get-InstallerKey
if(-not $NoCache -and (Test-Path -LiteralPath $taskExe) -and (Test-Path -LiteralPath $taskCache)) {
    try {$taskPrev=Get-Content -LiteralPath $taskCache -Raw -Encoding UTF8 | ConvertFrom-Json} catch {$taskPrev=$null}
    if($taskPrev -and $taskPrev.key -eq $taskKey -and $taskPrev.exe -eq (Get-FileHash -LiteralPath $taskExe -Algorithm SHA256).Hash) {Write-Output '[cached] installer build (inputs unchanged since its last pass)';return}
}
if(Test-Path -LiteralPath $taskCache){Remove-Item -LiteralPath $taskCache -Force}
& $taskCsc /nologo /noconfig /nostdlib+ /target:winexe /platform:anycpu /optimize+ /warnaserror+ /utf8output /codepage:65001 `
    ("/win32manifest:" + (Join-Path $taskProject 'installer\app.manifest')) $taskRefs $taskResources ("/out:" + $taskExe) $taskSources
if($LASTEXITCODE -ne 0){throw 'Installer compilation failed.'}
& python -B -X utf8 (Join-Path $taskProject 'tests\verify_installer_gui.py') $taskExe
if($LASTEXITCODE -ne 0){throw 'Installer catalog check failed.'}
& python -B -X utf8 (Join-Path $taskProject 'tests\verify_feature_switches.py')
if($LASTEXITCODE -ne 0){throw 'Feature switch static check failed.'}
# The window checks do not share anything, so they run side by side (one process each, one core each).
$taskRuns=@(foreach($r in @(@('roundtrip','installer_gui_roundtrip.ps1',"-Fixture `"$(Join-Path $taskOut 'fixture')`""),@('report0','installer_report_check.ps1',"-Out `"$(Join-Path $taskOut 'report0')`" -DpiAware 0"),
    @('report1','installer_report_check.ps1',"-Out `"$(Join-Path $taskOut 'report1')`" -DpiAware 1"),@('library','installer_library_check.ps1',"-Out `"$(Join-Path $taskOut 'library')`""))){
    $log=Join-Path $taskOut ('check_'+$r[0]+'.log')
    $p=Start-Process powershell.exe -PassThru -WindowStyle Hidden -RedirectStandardOutput $log -RedirectStandardError ($log+'.err') -ArgumentList ("-NoProfile -STA -ExecutionPolicy Bypass -File `"$(Join-Path $taskProject ('tests\'+$r[1]))`" -Exe `"$taskExe`" "+$r[2])
    $null=$p.Handle;[PSCustomObject]@{Name=$r[0];Log=$log;Process=$p}})
$taskBad=@(foreach($r in $taskRuns){$r.Process.WaitForExit();Get-Content -LiteralPath $r.Log,($r.Log+'.err') | Out-Host;if($r.Process.ExitCode -ne 0){$r.Name}})
if($taskBad.Count){throw ('Installer window check failed: '+($taskBad -join ', '))}
[IO.File]::WriteAllText($taskCache,([PSCustomObject]@{key=$taskKey;exe=(Get-FileHash -LiteralPath $taskExe -Algorithm SHA256).Hash} | ConvertTo-Json -Compress))
