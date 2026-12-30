# map1224-71: two files of a shared scenario through PCs of their own (tests/scenario_share_round.inl). A folder for each PC: A makes (1000 officers, 60 pictures, 12 cut-ins,
# 12 writings, and the folder of changed game files -Pack), B has only the two files and other pictures of his own on the same numbers, C gets what B added to, D lost the
# picture file, E got a broken one, F got the files under other names; M mixes the pictures of A and J with his own, N gets what he made. The game's own scenario files are read, nothing of the game is written. Not an in-game check.
param([Parameter(Mandatory=$true)][string]$Exe,[Parameter(Mandatory=$true)][string]$Game,[string]$Pack='',[string]$Work='',[string]$Real='',[string]$Guests='',[switch]$OnlyReal)
$ErrorActionPreference='Stop'
if(-not $Work){$Work=Join-Path (Split-Path -Parent $PSScriptRoot) 'build\development\scenario_share_round'}
[void][IO.Directory]::CreateDirectory($Work)
$fonts=Join-Path (Split-Path -Parent $PSScriptRoot) 'distribution\fonts';$script:failed=0
function New-Pc([string]$name) {
    $at=Join-Path $Work $name
    if(Test-Path -LiteralPath $at){$link=Join-Path $at '0002';if(Test-Path -LiteralPath $link){[IO.Directory]::Delete($link)};[IO.Directory]::Delete($at,$true)}   # the link first: what it points to is the game's
    [void][IO.Directory]::CreateDirectory((Join-Path $at 'AI_TacticsMod\시나리오'));Copy-Item -LiteralPath $Exe -Destination (Join-Path $at 'h.exe')
    [void](New-Item -ItemType Junction -Path (Join-Path $at '0002') -Target (Join-Path $Game '0002'));$at
}
function Start-Pc([string]$at,[string]$step) {
    $p=Start-Process -FilePath (Join-Path $at 'h.exe') -WorkingDirectory $at -NoNewWindow -PassThru -RedirectStandardOutput (Join-Path $at 'out.txt') -ArgumentList ('"{0}" "{1}" round {2} "{3}" "{4}"' -f $fonts,(Join-Path $at 'png'),$step,$Game,(Join-Path $at 'result.txt'))
    $null=$p.Handle;$p
}
function Wait-Pc($p,[string]$at,[string]$say) {
    $p.WaitForExit();"-- $say";Get-Content -LiteralPath (Join-Path $at 'out.txt') -Encoding UTF8;if($p.ExitCode){$script:failed++;"FAILED ($($p.ExitCode))"}
}
function Compare-Pc([string]$a,[string]$b,[string]$say) {
    if((Get-FileHash -LiteralPath (Join-Path $a 'result.txt')).Hash -eq (Get-FileHash -LiteralPath (Join-Path $b 'result.txt')).Hash){"SAME  $say"}else {
        $script:failed++;"DIFFERENT  $say";Compare-Object (Get-Content -LiteralPath (Join-Path $a 'result.txt') -Encoding UTF8) (Get-Content -LiteralPath (Join-Path $b 'result.txt') -Encoding UTF8) | Select-Object -First 8 | Out-String }
}
$share='AI_TacticsMod\시나리오'
# What does not wait for another goes side by side, four at most (2026-12-26: one after another it took 100 s)
function Go($runs) {$going=@($runs | ForEach-Object {,@((Start-Pc $_[0] $_[1]),$_[0],$_[2])});foreach($r in $going){Wait-Pc $r[0] $r[1] $r[2]}}
if($Real) {   # artmix1226: P has copies of real scenarios (the folder -Real), takes pictures of them; Q opens what P made, R opens a save of it before anybody looks at the folder
    $p=New-Pc 'p';Get-ChildItem -LiteralPath $Real -File | Where-Object {$_.Extension -in '.s14scn','.s14art'} | Copy-Item -Destination (Join-Path $p $share)
    Go @(,@($p,'pick','P mixes pictures of real scenarios'))
    $q=New-Pc 'q';$r1=New-Pc 'r';foreach($pc in @($q,$r1)){Get-ChildItem -LiteralPath (Join-Path $p $share) -File | Where-Object {$_.BaseName -eq '섞은 것'} | Copy-Item -Destination (Join-Path $pc $share)}
    Go @(@($q,'open','Q has only the two mixed files'),@($r1,'load','R opens a save of it first'));Compare-Pc $p $q 'Q shows what P mixed'
    foreach($pc in @($p,$q,$r1)){[IO.Directory]::Delete((Join-Path $pc '0002'))}
    if($OnlyReal -and -not $Guests){"failed: $script:failed";if($script:failed){exit 1};return}
}
if($Guests) {   # edui1227-34: the officers of the real scenario -Guests (its .s14art beside it) come into another one. U makes it; V has only the two files made; W has them and the scenario they came from; X has that scenario without its pictures, and pictures of its own on their numbers
    $art=[IO.Path]::ChangeExtension($Guests,'.s14art');$u=New-Pc 'u';foreach($x in @($Guests,$art)){Copy-Item -LiteralPath $x -Destination (Join-Path $u $share)}
    $x1=New-Pc 'x';Copy-Item -LiteralPath $Guests -Destination (Join-Path $x1 $share);$q0=New-Pc 'paint';Go @(,@($q0,'second','somebody paints pictures'))
    $own=@(Get-ChildItem -LiteralPath (Join-Path $q0 'AI_TacticsMod\data\scenario_editor\made') -Filter '*_L.zp' | Sort-Object Length | Select-Object -Last 1)[0].FullName
    foreach($part in 'L','M','S'){$to=Join-Path $x1 "ADD_FACE\EDIT_KAO_$part";[void][IO.Directory]::CreateDirectory($to);$from=if($part -eq 'S'){$own -replace '_L\.zp$','_S.zp'}else{$own};foreach($n in 0..199){Copy-Item -LiteralPath $from -Destination (Join-Path $to "EDIT_KAO_${part}_$n.s14.zp")}}
    Go @(@($u,'guests','U: they come and it is saved'),@($x1,'bare','X: without their pictures, his own on the numbers'))
    $v=New-Pc 'v';$w1=New-Pc 'w';$made=@(Get-ChildItem -LiteralPath (Join-Path $u $share) -File | Where-Object {$_.BaseName -eq '데려온 곳'});if($made.Count -ne 2){$script:failed++;"MISSING  the two files made ($($made.Count))"}
    $made | ForEach-Object {'{0}  {1:N0} KB' -f $_.Name,($_.Length/1KB)};foreach($pc in @($v,$w1)){$made | Copy-Item -Destination (Join-Path $pc $share)};foreach($x in @($Guests,$art)){Copy-Item -LiteralPath $x -Destination (Join-Path $w1 $share)}
    Go @(@($v,'guests_open','V: only the two files made'),@($w1,'again','W: the next start, with the scenario they came from'));Compare-Pc $v $w1 'V shows what W shows'
    if(Select-String -LiteralPath (Join-Path $v 'result.txt') -Pattern '^picture .* lost$' -Quiet){$script:failed++;'LOST  a picture of an officer who came'}
    foreach($pc in @($u,$v,$w1,$x1,$q0)){[IO.Directory]::Delete((Join-Path $pc '0002'))}
    if($OnlyReal){"failed: $script:failed";if($script:failed){exit 1};return}
}
$a=New-Pc 'a';$j=New-Pc 'j';if($Pack){[void][IO.Directory]::CreateDirectory((Join-Path $a "$share\가져오기"));Copy-Item -LiteralPath $Pack -Destination (Join-Path $a "$share\가져오기\pack") -Recurse}
Go @(@($a,'make','A makes'),@($j,'second','J makes another scenario on the same numbers'))
$files=@(Get-ChildItem -LiteralPath (Join-Path $a $share) -File)
$files | ForEach-Object {'{0}  {1:N0} KB' -f $_.Name,($_.Length/1KB)}
# B: pictures of his own on 7000..7004 and 7999 (the first ones the maker used, other pictures)
$b=New-Pc 'b';$d=New-Pc 'd';$e=New-Pc 'e';$f=New-Pc 'f';$g=New-Pc 'g'
foreach($pc in @($b,$d,$e,$f,$g)){$files | Copy-Item -Destination (Join-Path $pc $share)}
$own=@(Get-ChildItem -LiteralPath (Join-Path $a 'AI_TacticsMod\data\scenario_editor\made') -Filter '*_L.zp' | Select-Object -Last 6)
$k=0;foreach($n in 0,1,2,3,4,999){foreach($part in 'L','M','S'){$to=Join-Path $b "ADD_FACE\EDIT_KAO_$part";[void][IO.Directory]::CreateDirectory($to);$from=$own[$k].FullName;if($part -eq 'S'){$from=$from -replace '_L\.zp$','_S.zp'};Copy-Item -LiteralPath $from -Destination (Join-Path $to "EDIT_KAO_${part}_$n.s14.zp")};$k++}
Get-ChildItem -LiteralPath (Join-Path $d $share) -Filter '*.s14art' | Remove-Item
Get-ChildItem -LiteralPath (Join-Path $e $share) -Filter '*.s14art' | ForEach-Object {$x=[IO.File]::ReadAllBytes($_.FullName);$x[$x.Length-3000]=$x[$x.Length-3000] -bxor 0x55;[IO.File]::WriteAllBytes($_.FullName,$x)}
Get-ChildItem -LiteralPath (Join-Path $f $share) -File | ForEach-Object {Rename-Item -LiteralPath $_.FullName -NewName ('받은 파일 '+$_.Name)}
Go @(@($b,'open','B: only the two files, his own pictures on the same numbers'),@($d,'open','D: the picture files are not there'),@($e,'open','E: a picture file with a wrong byte'),@($f,'open','F: other file names'))
Compare-Pc $a $b 'B shows what A made'
# G opens, adds, passes on; C has only what G gave him. The second start of B gives the same again. H opens a save before anybody looks at the scenario folder (s14scn1225-10).
# artmix1226: M has the files of A and J, opened neither, and a picture of the game's own tool, and mixes them; N gets only what M made
$h=New-Pc 'h';$files | Copy-Item -Destination (Join-Path $h $share)
$m=New-Pc 'm';foreach($from in @($a,$j)){Get-ChildItem -LiteralPath (Join-Path $from $share) -File | Copy-Item -Destination (Join-Path $m $share)}
$square=($own | Sort-Object Length | Select-Object -Last 1).FullName   # the biggest one is a square picture, as the tool writes; a writing is a quarter as high
foreach($part in 'L','M','S'){$to=Join-Path $m "ADD_FACE\EDIT_KAO_$part";[void][IO.Directory]::CreateDirectory($to);$from=if($part -eq 'S'){$square -replace '_L\.zp$','_S.zp'}else{$square};Copy-Item -LiteralPath $from -Destination (Join-Path $to "EDIT_KAO_${part}_0.s14.zp")}
$before=@(Get-ChildItem -LiteralPath (Join-Path $m $share) -File | Sort-Object Name | Get-FileHash | ForEach-Object {$_.Hash}) -join ' '
Go @(@($g,'add','G adds an officer, a picture and a cut-in'),@($b,'open','B starts again'),@($h,'load','H opens a save first'),@($m,'mix','M mixes pictures of two scenarios and his own'))
Compare-Pc $a $b 'B shows the same after a second start'
$after=@(Get-ChildItem -LiteralPath (Join-Path $m $share) -File | Where-Object {$_.BaseName -ne '섞은 것'} | Sort-Object Name | Get-FileHash | ForEach-Object {$_.Hash}) -join ' '
if($before -eq $after){'SAME  the files of the two scenarios are as they were'}else{$script:failed++;'DIFFERENT  the files of the two scenarios'}
$c=New-Pc 'c';Get-ChildItem -LiteralPath (Join-Path $g $share) -File | Copy-Item -Destination (Join-Path $c $share)
$n=New-Pc 'n';Get-ChildItem -LiteralPath (Join-Path $m $share) -File | Where-Object {$_.BaseName -eq '섞은 것'} | Copy-Item -Destination (Join-Path $n $share)
Go @(@($c,'open','C: what G passed on'),@($n,'open','N has only the two mixed files'),@($b,'stale','B gets the copies of an older version'))
Compare-Pc $g $c 'C shows what G made';Compare-Pc $m $n 'N shows what M mixed'
# B: a save opened first, with the loose copies an older version left ("0060" in the head)
Go @(,@($b,'load','B opens a save first, old copies there'))
Go @(,@($b,'stale','B gets the copies of an older version again'))
$arts=@(Get-ChildItem -LiteralPath (Join-Path $b $share) -Filter '*.s14art');foreach($x in $arts){Rename-Item -LiteralPath $x.FullName -NewName ($x.Name+'.away')}
Go @(,@($b,'load','B opens a save first, only the old copies left (no .s14art)'))
foreach($x in $arts){Rename-Item -LiteralPath ($x.FullName+'.away') -NewName $x.Name}
foreach($pc in @($a,$b,$c,$d,$e,$f,$g,$h,$j,$m,$n)){[IO.Directory]::Delete((Join-Path $pc '0002'))}
"failed: $script:failed";if($script:failed){exit 1}
