# edui1228-5: a feature DLL that is no longer shipped ($taskRetiredPackages, distribution/SplitManage.ps1). The real Apply and Restore run on a made-up game folder under build/:
#  - the installer's Apply removes the DLL and its load_list.ini line, once, and the player's own 0 of another package stays;
#  - an Apply that fails puts both back; a copy the player changed stays on disk, without a line and out of the record;
#  - a package that still carries the DLL (an older release) installs it again; Restore takes everything out;
#  - tools/install_local.py knows the same names (tests/verify_local_install_rollback.py has its rollback).
# Only the game's EXE, its layout index and the feature menu are stood in for.
param([string]$Script)
$ErrorActionPreference='Stop'
$taskRepo=Split-Path -Parent $PSScriptRoot
if(-not $Script){$Script=Join-Path $taskRepo 'distribution\SplitManage.ps1'}
$root=Join-Path $taskRepo ('build\retired_fixture_'+[Guid]::NewGuid().ToString('N').Substring(0,8))
$taskGame=Join-Path $root 'game';$taskProject=Join-Path $taskGame 'AI_TacticsMod';$taskPayload=Join-Path $taskProject 'build\input_package'
$taskTarget=Join-Path $taskGame 'dinput8.dll';$taskChain=Join-Path $taskGame 'dinput8_original.dll';$taskExe=Join-Path $taskGame 'SAN14CE_KO.exe'
$taskStateFile=Join-Path $taskProject 'backup\input_state.json';$NonInteractive=$true;$Mode='Apply';$checks=0
function Check($Value,[string]$Label){if(-not $Value){throw ('FAIL: '+$Label)};$script:checks++}
function Get-Digest([string]$Path){if(-not [IO.File]::Exists($Path)){return $null};$a=[Security.Cryptography.SHA256]::Create();try{return ([BitConverter]::ToString($a.ComputeHash([IO.File]::ReadAllBytes($Path)))).Replace('-','').ToLowerInvariant()}finally{$a.Dispose()}}
. $Script
# Write-Atomic and Write-State as Manage.ps1 has them
$ast=[Management.Automation.Language.Parser]::ParseFile((Join-Path $taskRepo 'distribution\Manage.ps1'),[ref]$null,[ref]$null)
foreach($name in 'Write-Atomic','Write-State'){. ([scriptblock]::Create(($ast.Find({param($n) $n -is [Management.Automation.Language.FunctionDefinitionAst] -and $n.Name -eq $name},$true)).Extent.Text))}
$realState=(Get-Item function:Write-State).ScriptBlock
function Assert-GameClosed {}
function Assert-GameBuild($Path) {}
function Invoke-FeatureSelection($Path,$Ask) {}
function Read-FeatureIni($Path) {}
function Get-FeatureValues($Ini) {return @{'scenario_editor.enabled'=1}}
function Get-TraitLayoutPlan {return @{Writes=@{};Deletes=@();Messages=@();Changed=$false;State=$null}}
function Add-MotionBindPlan {}
function Remove-SeasonData {}
function Put([string]$Path,[string]$Text){[void][IO.Directory]::CreateDirectory((Split-Path -Parent $Path));[IO.File]::WriteAllBytes($Path,[Text.Encoding]::UTF8.GetBytes($Text))}
function Text([string]$Path){return [Text.Encoding]::UTF8.GetString([IO.File]::ReadAllBytes($Path))}
$base=@('SAN14_CombatAI.dll','SAN14_Convenience.dll','SAN14_Layout.dll','SAN14_Host.dll','SAN14_ScenarioEditor.dll','SAN14F_modpack.dll','SAN14F_info.dll')
function Pack([string]$Version,[string[]]$Extra) {   # a package in the payload folder
    if([IO.Directory]::Exists($taskPayload)){[IO.Directory]::Delete($taskPayload,$true)}
    $files=[ordered]@{}
    foreach($n in @('dinput8.dll')+$base+$Extra){$p=Join-Path $taskPayload $n;Put $p $(if($n -eq 'dinput8.dll'){$taskLoaderMarker+$Version}else{$n+' '+$Version});$files[$n]=Get-Digest $p}
    $m=[ordered]@{release_version=$Version;dll_sha256=$files['dinput8.dll'];split_modules=[ordered]@{abi=1;loader_only=$true;files=$files}}
    Put (Join-Path $taskPayload 'manifest.json') ($m | ConvertTo-Json -Depth 6)
}
function State {return [IO.File]::ReadAllText($taskStateFile) | ConvertFrom-Json}
function List {if([IO.File]::Exists($taskLoadList)){return [Text.Encoding]::Unicode.GetString([IO.File]::ReadAllBytes($taskLoadList))};return ''}
function Shot {$h=@{};foreach($f in [IO.Directory]::GetFiles($taskGame,'*','AllDirectories')){if($f -notmatch '\\input_package\\|\\split_(install|restore)_'){$h[$f]=Get-Digest $f}};return $h}
function Same($A,$B){return $A.Count -eq $B.Count -and @($A.Keys | Where-Object {$A[$_] -ne $B[$_]}).Count -eq 0}
function Fresh([string[]]$Extra) {   # an installed older version with those DLLs, one other package switched off by the player
    if([IO.Directory]::Exists($taskGame)){[IO.Directory]::Delete($taskGame,$true)}
    Put $taskExe 'exe';[void][IO.Directory]::CreateDirectory((Join-Path $taskProject 'backup'))
    Pack 'old' $Extra;Invoke-SplitPackage 6>$null
    [IO.File]::WriteAllBytes($taskLoadList,[byte[]](0xFF,0xFE)+[Text.Encoding]::Unicode.GetBytes((List).TrimStart([char]0xFEFF).Replace('SAN14F_info.dll=1','SAN14F_info.dll=0')))
}
try {
    $gone=@($taskRetiredPackages);Check ($gone.Count -ge 1) 'there are retired packages'
    Check (@($gone | Where-Object {$taskPackageModules -contains $_}).Count -eq 0) 'no DLL is both shipped and retired'
    Check ((Get-Digest (Join-Path $taskRepo 'SplitManage.ps1')) -eq (Get-Digest (Join-Path $taskRepo 'distribution\SplitManage.ps1')) -or
           ([IO.File]::ReadAllText((Join-Path $taskRepo 'SplitManage.ps1')) -replace "`r",'') -ceq ([IO.File]::ReadAllText((Join-Path $taskRepo 'distribution\SplitManage.ps1')) -replace "`r",'')) 'both SplitManage.ps1 say the same'
    $py=& python -X utf8 -c "import sys;sys.path.insert(0,sys.argv[1]);import install_local as m;print(' '.join(sorted(n for n in m.RETIRED_NAMES if n.startswith('SAN14F_'))))" (Join-Path $taskRepo 'tools')
    Check (($py.Trim()) -ceq (($gone | Sort-Object) -join ' ')) 'install_local.py retires the same packages'
    $sets=New-Object System.Collections.ArrayList;foreach($n in $gone){[void]$sets.Add([string[]]@($n))};if($gone.Count -gt 1){[void]$sets.Add([string[]]$gone)}   # each alone, then all together
    foreach($set in $sets) {
        $label=$set -join '+'
        # as the older version left it. Older scripts wrote the line; this one does not know it, so it is put in by hand
        $older={Fresh $set;$l=(List).TrimStart([char]0xFEFF);foreach($n in $set){if($l -notmatch [regex]::Escape($n)){$l+=$n+"=1`r`n"}};[IO.File]::WriteAllBytes($taskLoadList,[byte[]](0xFF,0xFE)+[Text.Encoding]::Unicode.GetBytes($l))}
        & $older
        foreach($n in $set){Check ([IO.File]::Exists((Join-Path $taskGame $n)) -and (State).modules.PSObject.Properties.Name -contains $n -and (List).Contains($n)) ($label+': installed before')}
        $was=Shot
        # a failed Apply: everything as before
        Pack 'new' @();function Write-State($State) {throw 'injected'}
        $threw=$false;try{Invoke-SplitPackage 6>$null}catch{$threw=$_.Exception.Message -eq 'injected'}
        Set-Item function:Write-State $realState
        Check $threw ($label+': the injected failure came out');Check (Same $was (Shot)) ($label+': a failed Apply puts the DLL and its line back')
        # Apply
        Invoke-SplitPackage 6>$null
        foreach($n in $set){Check (-not [IO.File]::Exists((Join-Path $taskGame $n)) -and (State).modules.PSObject.Properties.Name -notcontains $n -and -not (List).Contains($n)) ($label+': file, record and line are gone')
            Check (Test-Path (Join-Path (State).install_backup $n)) ($label+': the removed DLL is in the backup')}
        Check ((State).release_version -eq 'new' -and (List).Contains('SAN14F_info.dll=0') -and (List).Contains('SAN14F_modpack.dll=1')) ($label+': the other lines keep the player''s choice')
        foreach($n in $base){Check ((Text (Join-Path $taskGame $n)) -ceq ($n+' new')) ($label+': '+$n+' is the new one')}
        $is=Shot;Invoke-SplitPackage 6>$null;Check (Same $is (Shot)) ($label+': a second Apply changes nothing')
        # changed by the player
        & $older;$mine=Join-Path $taskGame $set[0];Put $mine 'mine now';Pack 'new' @();Invoke-SplitPackage 6>$null
        Check ((Text $mine) -ceq 'mine now' -and (State).modules.PSObject.Properties.Name -notcontains $set[0] -and -not (List).Contains($set[0])) ($label+': a changed copy stays, and nothing loads it')
        Invoke-SplitPackage 6>$null;Check ((Text $mine) -ceq 'mine now') ($label+': also at the next Apply')
        $Mode='Restore';Invoke-SplitPackage 6>$null;Check ((Text $mine) -ceq 'mine now') ($label+': and when the mod is taken out');$Mode='Apply'
        # deleted by the player
        & $older;[IO.File]::Delete((Join-Path $taskGame $set[0]));Pack 'new' @();Invoke-SplitPackage 6>$null
        Check ((State).release_version -eq 'new' -and -not (List).Contains($set[0])) ($label+': a missing copy does not stop the update')
        # the mod taken out right over the older version
        & $older;$Mode='Restore';Invoke-SplitPackage 6>$null;$Mode='Apply'
        Check (@([IO.Directory]::GetFiles($taskGame,'*.dll')).Count -eq 0 -and -not [IO.File]::Exists($taskLoadList) -and -not (State).installed) ($label+': Restore takes the older version out whole')
        # new, then back to the older package
        & $older;Pack 'new' @();Invoke-SplitPackage 6>$null;Pack 'old' $set;Invoke-SplitPackage 6>$null
        foreach($n in $set){Check ((Text (Join-Path $taskGame $n)) -ceq ($n+' old') -and (State).modules.PSObject.Properties.Name -contains $n) ($label+': an older package puts it back')}
    }
    # any other DLL left out still stops the update, and nothing is touched
    Fresh @();$was=Shot;$base=@($base | Where-Object {$_ -ne 'SAN14F_info.dll'});Pack 'new' @()
    $threw=$false;try{Invoke-SplitPackage 6>$null}catch{$threw=$_.Exception.Message -match '누락'}
    Check ($threw -and (Same $was (Shot))) 'a package that lost a DLL we still ship is refused'
    "retired packages: $checks checks passed ($($gone -join ', '))"
} finally {if([IO.Directory]::Exists($root)){[IO.Directory]::Delete($root,$true)}}
