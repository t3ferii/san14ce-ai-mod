# Restore must return the traits9/speed-button ScreenLayout entries to the original index even
# when the install record has no (or a stale) layout entry. Works on copies in build/ only.
param([string]$Report,[string]$Payload)
$ErrorActionPreference='Stop'
$taskProject=Split-Path -Parent $PSScriptRoot
. (Join-Path $PSScriptRoot '..\tools\San14Paths.ps1');$taskRoot=Get-San14Game $taskProject   # layout-sep 2026-12-11: the game folder
if(-not $Report){$Report=Join-Path $taskProject 'build\layout_restore_fixture.json'}
function Get-Digest([string]$Path){if(-not [IO.File]::Exists($Path)){return $null};$a=[Security.Cryptography.SHA256]::Create();try{return ([BitConverter]::ToString($a.ComputeHash([IO.File]::ReadAllBytes($Path)))).Replace('-','').ToLowerInvariant()}finally{$a.Dispose()}}
function Get-BytesDigest([byte[]]$Bytes){$a=[Security.Cryptography.SHA256]::Create();try{return ([BitConverter]::ToString($a.ComputeHash($Bytes))).Replace('-','').ToLowerInvariant()}finally{$a.Dispose()}}
$checks=0
function Check([bool]$Value,[string]$Label){if(-not $Value){throw ('FAIL: '+$Label)};$script:checks++}
$taskGame=Join-Path $taskProject ('build\layout_restore_'+[Guid]::NewGuid().ToString('N').Substring(0,8))
. (Join-Path $taskProject 'distribution\SplitManage.ps1')
# User 2026-11-02: verify a new title-menu layout before it touches the installed package.
# 2026-12-26: the index read below is the installed game's, so its records are those of the installed package (the one in the project can be older).
if(-not $Payload){$Payload=Join-Path $taskRoot 'AI_TacticsMod\build\input_package';if(-not [IO.File]::Exists((Join-Path $Payload 'traits9_layout.json'))){$Payload=Join-Path $taskProject 'build\input_package'}}
$patch=Get-Content (Join-Path $Payload 'traits9_layout.json') -Raw -Encoding UTF8 | ConvertFrom-Json
$patch | Add-Member -NotePropertyName Bytes -NotePropertyValue ([IO.File]::ReadAllBytes((Join-Path $Payload 'traits9_layout.bin')))
$patch | Add-Member -NotePropertyName Hash -NotePropertyValue $patch.bank_sha256
function Write-Plan($Plan){foreach($p in $Plan.Writes.Keys){[IO.File]::WriteAllBytes($p,$Plan.Writes[$p])};foreach($p in $Plan.Deletes){[IO.File]::Delete($p)}}
try {
    [void][IO.Directory]::CreateDirectory((Join-Path $taskGame '0002'))
    # Original index: the installed index with every patch record put back to its recorded original entry.
    $live=Read-LayoutIndex ([IO.File]::ReadAllBytes((Join-Path $taskRoot '0002\ScreenLayout.rdb')))
    foreach($r in $patch.records){$k=[uint32]$r.ktid;Check ($live.ByKtid.ContainsKey($k) -and $live.ByKtid[$k] -ge 0) 'patch key exists once';$live.Entries[$live.ByKtid[$k]]=[Convert]::FromBase64String($r.original_entry)}
    $original=Build-LayoutIndex $live;$originalHash=Get-BytesDigest $original
    $index=Join-Path $taskGame '0002\ScreenLayout.rdb'
    $scenarios=@(@{Name='no layout record';State=[pscustomobject]@{installed=$true}},
                 @{Name='stale layout bank';State=[pscustomobject]@{installed=$true;layout=[pscustomobject]@{bank=27;bank_sha256='0'*64}}},
                 @{Name='left over after restore';State=[pscustomobject]@{installed=$false}})
    foreach($s in $scenarios) {
        [IO.File]::WriteAllBytes($index,$original)
        # v18.1: a current install never applies the four nine-slot records, so the leftover is built the way v18 and earlier
        # installed it (every record at bank 30); Restore must still put all of them back (docs/V18_1_FIX.md 2).
        $oldIdx=Read-LayoutIndex $original;$set=Set-TraitLayout $oldIdx $patch.records 30
        [IO.File]::WriteAllBytes($index,(Build-LayoutIndex $oldIdx))
        $bank=Join-Path $taskGame '0002\ScreenLayout.rdb.bin30';[IO.File]::WriteAllBytes($bank,$patch.Bytes)
        Check ((Get-Digest $index) -ne $originalHash -and [IO.File]::Exists($bank) -and $set.Applied.Count -eq $patch.records.Count) ($s.Name+': applied all records')
        $restore=Get-TraitLayoutPlan $s.State $patch $false;Write-Plan $restore
        Check ((Get-Digest $index) -eq $originalHash) ($s.Name+': index returns to the original bytes')
        Check (-not [IO.File]::Exists($bank)) ($s.Name+': our bank file is removed')
        $again=Get-TraitLayoutPlan $s.State $patch $false
        Check ($again.Writes.Count -eq 0 -and $again.Deletes.Count -eq 0) ($s.Name+': second restore changes nothing')
    }
    # A foreign bank with our KTIDs but other locators (another layout mod) is never touched.
    [IO.File]::WriteAllBytes($index,$original)
    $foreign=Read-LayoutIndex $original;$r=$patch.records[0];$k=[uint32]$r.ktid
    $foreign.Entries[$foreign.ByKtid[$k]]=New-LayoutEntry ([Convert]::FromBase64String($r.original_entry)) 16 32 29 1
    $foreignBytes=Build-LayoutIndex $foreign;[IO.File]::WriteAllBytes($index,$foreignBytes)
    [IO.File]::WriteAllBytes((Join-Path $taskGame '0002\ScreenLayout.rdb.bin29'),[byte[]](1,2,3))
    $plan=Get-TraitLayoutPlan ([pscustomobject]@{installed=$false}) $patch $false;Write-Plan $plan
    Check ((Get-Digest $index) -eq (Get-BytesDigest $foreignBytes) -and [IO.File]::Exists((Join-Path $taskGame '0002\ScreenLayout.rdb.bin29'))) 'foreign layout entries and bank stay untouched'
    # Duel motion bind (2026-12-17 user 「모드 해제할때 정상으로 되돌아가기만하면 되지뭐」; SplitManage Get-MotionBindPlan): install points
    # index entries of 0002 to our bank files and adds the new clips' entries, removal returns every index to its bytes and deletes
    # the banks. Runs when the bind files exist (the staged package, else build\duel_motion from tools/motion/duelbind.py).
    $motionDir=if([IO.File]::Exists((Join-Path $taskProject 'build\duel_motion\duel_motion.json'))){Join-Path $taskProject 'build\duel_motion'}else{$Payload}
    $motion=0
    if([IO.File]::Exists((Join-Path $motionDir 'duel_motion.json'))) {
        $taskPayload=$motionDir
        $bind=Get-Content (Join-Path $motionDir 'duel_motion.json') -Raw -Encoding UTF8 | ConvertFrom-Json
        $groups=if($bind.format -eq 2){@($bind.indexes)}else{@([pscustomobject]@{index=$bind.index;file='duel_motion.bin';bank=$bind.bank;bank_sha256=$bind.bank_sha256;records=$bind.records})}
        # groups of one index file (ships in bank 30, troops in bank 31; 2026-12-27) share its paths and its original: one key per group for the bank
        $orig=@{};$older=@{};$paths=@{};$banks=@{};$byIndex=@{}
        foreach($g in $groups){$g | Add-Member -NotePropertyName Key -NotePropertyValue ($g.index+':'+$g.bank) -Force;if(-not $byIndex.ContainsKey($g.index)){$byIndex[$g.index]=@()};$byIndex[$g.index]+=@($g.records);$banks[$g.Key]=Join-Path $taskGame ('0002\'+$g.index+'.rdb.bin'+[long]$g.bank)}
        foreach($name in @($byIndex.Keys)) {
            $live=Join-Path $taskRoot ('0002\'+$name+'.rdb')
            $bytes=[IO.File]::ReadAllBytes($live);$idx=Read-LayoutIndex $bytes
            Check ((Get-BytesDigest (Build-LayoutIndex $idx)) -eq (Get-BytesDigest $bytes)) ('motion '+$name+': reading and writing the index keeps its bytes')
            # the live game may have a bind installed: the original = entries with original bytes back, added ones out; an older bind of
            # ours = the first accept_entries where a record has one
            $old=Read-LayoutIndex $bytes;$hasOld=$false;$outNew=@();$outOld=@()
            foreach($r in $byIndex[$name]) {
                $k=[uint32]$r.ktid
                if($idx.ByKtid.ContainsKey($k)){$i=$idx.ByKtid[$k];if($r.original_entry){$idx.Entries[$i]=[Convert]::FromBase64String($r.original_entry)}else{$outNew+=$i}}
                if($old.ByKtid.ContainsKey($k)){$i=$old.ByKtid[$k];if($r.accept_entries){$old.Entries[$i]=[Convert]::FromBase64String(@($r.accept_entries)[0]);$hasOld=$true}elseif($r.original_entry){$old.Entries[$i]=[Convert]::FromBase64String($r.original_entry)}else{$outOld+=$i}}
            }
            foreach($i in @($outNew | Sort-Object -Descending)){$idx.Entries.RemoveAt($i)};foreach($i in @($outOld | Sort-Object -Descending)){$old.Entries.RemoveAt($i)}
            $orig[$name]=Build-LayoutIndex $idx;if($hasOld){$older[$name]=Build-LayoutIndex $old}
            $paths[$name]=Join-Path $taskGame ('0002\'+$name+'.rdb')
            [IO.File]::WriteAllBytes($paths[$name],$orig[$name])
        }
        function Test-MotionOriginal {foreach($g in $groups){if((Get-Digest $paths[$g.index]) -ne (Get-BytesDigest $orig[$g.index]) -or [IO.File]::Exists($banks[$g.Key])){return $false}};return $true}
        function Test-MotionBound {
            foreach($g in $groups) {
                if((Get-Digest $banks[$g.Key]) -ne $g.bank_sha256){return $false}
                $now=Read-LayoutIndex ([IO.File]::ReadAllBytes($paths[$g.index]));$was=Read-LayoutIndex $orig[$g.index]
                $added=@($byIndex[$g.index] | Where-Object {-not $_.original_entry}).Count
                if($now.Entries.Count -ne $was.Entries.Count+$added){return $false}
                $diff=0;for($i=0;$i -lt $was.Entries.Count;$i++){if(-not [Linq.Enumerable]::SequenceEqual([byte[]]$now.Entries[$i],[byte[]]$was.Entries[$i])){$diff++}}
                if($diff -ne @($byIndex[$g.index]).Count-$added){return $false}
                foreach($r in $g.records){$k=[uint32]$r.ktid;$at=if($now.ByKtid.ContainsKey($k)){$now.ByKtid[$k]}else{-1};if($at -lt 0 -or (Get-LayoutLocator $now.Entries[$at]) -ne ('{0}:{1}:{2}' -f [long]$r.offset,[long]$r.size,[long]$g.bank)){return $false}}
            }
            return $true
        }
        $plan=Get-MotionBindPlan $false
        Check ($plan.Writes.Count -eq 0 -and $plan.Deletes.Count -eq 0) 'motion: removal on the original indexes changes nothing'
        $plan=Get-MotionBindPlan $true;Write-Plan $plan
        Check (Test-MotionBound) 'motion: install points the entries to our banks, adds the new entries and changes no other entry'
        $plan=Get-MotionBindPlan $true
        Check ($plan.Writes.Count -eq 0 -and $plan.Deletes.Count -eq 0) 'motion: a second install changes nothing'
        [IO.File]::Delete($banks[$groups[0].Key]);$plan=Get-MotionBindPlan $true;Write-Plan $plan
        Check (Test-MotionBound) 'motion: a missing bank file is written again'
        $plan=Get-MotionBindPlan $false;Write-Plan $plan
        Check (Test-MotionOriginal) 'motion: removal returns every index to its original bytes and deletes our banks'
        if($older.Count) {   # an older bind of ours (local618: one entry, its own bank) is replaced on install and removed on removal
            foreach($g in $groups){if($older.ContainsKey($g.index)){[IO.File]::WriteAllBytes($paths[$g.index],$older[$g.index]);[IO.File]::WriteAllBytes($banks[$g.Key],[byte[]](9,9,9))}}
            $plan=Get-MotionBindPlan $true
            Check ($plan.Writes.Count -eq 0 -and $plan.Messages.Count -eq 1) 'motion: an older entry with a bank that is not ours stops the bind'
            $plan=Get-MotionBindPlan $false;Write-Plan $plan
            $back=$true;foreach($g in $groups){if((Get-Digest $paths[$g.index]) -ne (Get-BytesDigest $orig[$g.index])){$back=$false}}
            Check $back 'motion: removal puts an older bind of ours back to the original index bytes'
            foreach($g in $groups){if([IO.File]::Exists($banks[$g.Key])){[IO.File]::Delete($banks[$g.Key])};if($older.ContainsKey($g.index)){[IO.File]::WriteAllBytes($paths[$g.index],$older[$g.index])}}
            $plan=Get-MotionBindPlan $true;Write-Plan $plan
            Check (Test-MotionBound) 'motion: install over an older bind of ours gives the new bind'
            $plan=Get-MotionBindPlan $false;Write-Plan $plan
            Check (Test-MotionOriginal) 'motion: and its removal returns the original bytes'
        }
        $g=$groups[0];$r=@($g.records | Where-Object {$_.original_entry})[0];$k=[uint32]$r.ktid
        $foreign=Read-LayoutIndex $orig[$g.index]
        $foreign.Entries[$foreign.ByKtid[$k]]=New-LayoutEntry ([Convert]::FromBase64String($r.original_entry)) 16 32 29 1
        $foreignBytes=Build-LayoutIndex $foreign;[IO.File]::WriteAllBytes($paths[$g.index],$foreignBytes)
        $plan=Get-MotionBindPlan $true
        Check ($plan.Writes.Count -eq 0 -and $plan.Messages.Count -eq 1) 'motion: an entry that is neither the original nor ours stops the whole bind on install'
        $plan=Get-MotionBindPlan $false
        Check ($plan.Writes.Count -eq 0 -and $plan.Deletes.Count -eq 0) 'motion: and is left alone on removal'
        [IO.File]::WriteAllBytes($paths[$g.index],$orig[$g.index]);[IO.File]::WriteAllBytes($banks[$g.Key],[byte[]](1,2,3))
        $plan=Get-MotionBindPlan $true
        Check ($plan.Writes.Count -eq 0 -and $plan.Messages.Count -eq 1) 'motion: a bank file of another mod stops the bind'
        [IO.File]::Delete($banks[$g.Key])
        # 2026-12-26: the new ships' groups are optional - a bank of another mod there skips the ships, not the duel motions
        $ships=@($groups | Where-Object {$_.part -ceq 'ships'});$troops=@($groups | Where-Object {$_.part -ceq 'troops'});$base=@($groups | Where-Object {-not $_.optional})
        if($ships.Count) {
            [IO.File]::WriteAllBytes($banks[$ships[0].Key],[byte[]](1,2,3))
            $plan=Get-MotionBindPlan $true
            Check ($plan.Writes.Count -eq 2*$base.Count+$(if($troops.Count){4}else{0}) -and $plan.Messages.Count -eq 2 -and -not $plan.Writes.ContainsKey($banks[$ships[0].Key]) -and -not $plan.Writes.ContainsKey($banks[$ships[1].Key])) 'motion: a foreign bank in a ship group skips only the ship groups'
            [IO.File]::Delete($banks[$ships[0].Key])
        }
        if($troops.Count) {   # 2026-12-27: the same for the troops, and a package without their files (not downloaded)
            foreach($name in @($orig.Keys)){[IO.File]::WriteAllBytes($paths[$name],$orig[$name])}
            [IO.File]::WriteAllBytes($banks[$troops[0].Key],[byte[]](1,2,3))
            $plan=Get-MotionBindPlan $true
            Check ($plan.Writes.Count -eq 2*$base.Count+4 -and $plan.Messages.Count -eq 2 -and -not $plan.Writes.ContainsKey($banks[$troops[1].Key])) 'motion: a foreign bank in a troop group skips only the troops'
            [IO.File]::Delete($banks[$troops[0].Key])
            $plan=Get-MotionBindPlan $true;Write-Plan $plan;Check (Test-MotionBound) 'motion: with the troops'
            $taskPayload=Join-Path $taskGame 'payload';[void][IO.Directory]::CreateDirectory($taskPayload)
            foreach($n in @('duel_motion.json')+@($groups | Where-Object {$_.part -cne 'troops'} | ForEach-Object {$_.file})){[IO.File]::Copy((Join-Path $motionDir $n),(Join-Path $taskPayload $n))}
            $plan=Get-MotionBindPlan $true;Write-Plan $plan
            $gone=$true;foreach($g in $troops){$now=Read-LayoutIndex ([IO.File]::ReadAllBytes($paths[$g.index]));foreach($r in $g.records){if($now.ByKtid.ContainsKey([uint32]$r.ktid)){$gone=$false}};if([IO.File]::Exists($banks[$g.Key])){$gone=$false}}
            $kept=$true;foreach($g in $ships){$now=Read-LayoutIndex ([IO.File]::ReadAllBytes($paths[$g.index]));foreach($r in $g.records){if(-not $now.ByKtid.ContainsKey([uint32]$r.ktid)){$kept=$false}};if((Get-Digest $banks[$g.Key]) -ne $g.bank_sha256){$kept=$false}}
            Check ($gone -and $kept) 'motion: a package without the troop files takes the troops out and keeps the ships'
            $plan=Get-MotionBindPlan $true;Check ($plan.Writes.Count -eq 0 -and $plan.Deletes.Count -eq 0 -and $plan.Messages.Count -eq 0) 'motion: and a second install without them changes nothing'
            $taskPayload=$motionDir;$plan=Get-MotionBindPlan $true;Write-Plan $plan;Check (Test-MotionBound) 'motion: the files arrive later'
            $plan=Get-MotionBindPlan $false;Write-Plan $plan;Check (Test-MotionOriginal) 'motion: and the removal returns every index'
        }
        $merged=@{Writes=@{};Deletes=@();Messages=@()};Add-MotionBindPlan $merged $true
        Check ($merged.Writes.Count -eq $groups.Count+$byIndex.Count -and $merged.Messages.Count -eq 1) 'motion: the plan rides the layout plan'
        $motion=1
    }
    $result=[ordered]@{status='layout_restore_fixture_passed';checks=$checks;scenarios=$scenarios.Count;records=$patch.records.Count;motion_bind=$motion;actual_game_files_changed=$false}
    $result | ConvertTo-Json | Set-Content $Report -Encoding UTF8
    $result | ConvertTo-Json -Compress
} finally {
    if($taskGame -like (Join-Path $taskProject 'build\layout_restore_*')){Remove-Item -LiteralPath $taskGame -Recurse -Force -ErrorAction SilentlyContinue}
}
