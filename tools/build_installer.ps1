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
    foreach($f in 'FeatureSelect.ps1','SplitManage.ps1','build\input_package\manifest.json','development\installer_map.json','docs\CREDITS.md','tools\build_share.py','tools\build_installer.ps1'){$q=Join-Path $taskProject $f;if(Test-Path -LiteralPath $q){$files.Add($q)}}
    $sb=New-Object System.Text.StringBuilder
    [void]$sb.AppendLine($taskCsc)
    foreach($f in ($files | Sort-Object -Unique)){[void]$sb.AppendLine($f.Substring($taskProject.Length)+' '+(Get-FileHash -LiteralPath $f -Algorithm SHA256).Hash)}
    $sha=[Security.Cryptography.SHA256]::Create();try{-join ($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($sb.ToString())) | ForEach-Object {$_.ToString('x2')})}finally{$sha.Dispose()}
}
$taskRefs=@('mscorlib.dll','System.dll','System.Core.dll','System.Drawing.dll','System.Windows.Forms.dll','System.IO.Compression.dll','System.IO.Compression.FileSystem.dll','System.Web.Extensions.dll') | ForEach-Object { '/reference:' + (Join-Path $taskFramework $_) }
$taskKey=Get-InstallerKey
if(-not $NoCache -and (Test-Path -LiteralPath $taskExe) -and (Test-Path -LiteralPath $taskCache)) {
    try {$taskPrev=Get-Content -LiteralPath $taskCache -Raw -Encoding UTF8 | ConvertFrom-Json} catch {$taskPrev=$null}
    if($taskPrev -and $taskPrev.key -eq $taskKey -and $taskPrev.exe -eq (Get-FileHash -LiteralPath $taskExe -Algorithm SHA256).Hash) {Write-Output '[cached] installer build (inputs unchanged since its last pass)';return}
}
if(Test-Path -LiteralPath $taskCache){Remove-Item -LiteralPath $taskCache -Force}
& $taskCsc /nologo /noconfig /nostdlib+ /target:winexe /platform:anycpu /optimize+ /warnaserror+ /utf8output /codepage:65001 `
    ("/win32manifest:" + (Join-Path $taskProject 'installer\app.manifest')) $taskRefs ("/out:" + $taskExe) (Join-Path $taskProject 'installer\InstallerGui.cs')
if($LASTEXITCODE -ne 0){throw 'Installer compilation failed.'}
& python -B -X utf8 (Join-Path $taskProject 'tests\verify_installer_gui.py') $taskExe
if($LASTEXITCODE -ne 0){throw 'Installer catalog check failed.'}
& python -B -X utf8 (Join-Path $taskProject 'tests\verify_feature_switches.py')
if($LASTEXITCODE -ne 0){throw 'Feature switch static check failed.'}
$taskFixture=Join-Path $taskOut 'fixture'
& powershell.exe -NoProfile -STA -ExecutionPolicy Bypass -File (Join-Path $taskProject 'tests\installer_gui_roundtrip.ps1') -Exe $taskExe -Fixture $taskFixture
if($LASTEXITCODE -ne 0){throw 'Installer roundtrip check failed.'}
[IO.File]::WriteAllText($taskCache,([PSCustomObject]@{key=$taskKey;exe=(Get-FileHash -LiteralPath $taskExe -Algorithm SHA256).Hash} | ConvertTo-Json -Compress))
