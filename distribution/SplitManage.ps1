# Helpers/paths are supplied by Manage.ps1. Only these mod-owned names are allowed.
# Traits9 layout: our four ScreenLayout index entries are merged into the
# current index and point to a bank number chosen at install time. Every other
# index entry stays byte-for-byte, so a face editor or another layout mod may
# change ScreenLayout.rdb before or after this mod without colliding.
$taskLegacyLayout=@('0002/ScreenLayout.rdb','0002/ScreenLayout.rdb.bin31')
function Read-LayoutIndex([byte[]]$Data) {
    if($Data.Length -lt 20 -or [Text.Encoding]::ASCII.GetString($Data,0,8) -cne '_DRK0000'){throw 'ScreenLayout.rdb 형식이 올바르지 않습니다.'}
    $taskHead=[int][BitConverter]::ToUInt32($Data,8)
    $taskEntries=New-Object 'System.Collections.Generic.List[byte[]]'
    $taskByKtid=@{}
    $taskAt=$taskHead
    while($taskAt -lt $Data.Length) {
        if($taskAt+12 -gt $Data.Length -or [Text.Encoding]::ASCII.GetString($Data,$taskAt,8) -cne 'IDRK0000'){throw 'ScreenLayout.rdb 항목 경계가 올바르지 않습니다.'}
        $taskSize=[int][BitConverter]::ToUInt32($Data,$taskAt+8)
        if($taskSize -lt 40 -or $taskAt+$taskSize -gt $Data.Length){throw 'ScreenLayout.rdb 항목 크기가 올바르지 않습니다.'}
        $taskEntry=[byte[]]::new($taskSize);[Array]::Copy($Data,$taskAt,$taskEntry,0,$taskSize)
        $taskKtid=[BitConverter]::ToUInt32($taskEntry,36)
        # Preserve duplicate detection: a duplicate key can never be patched.
        if($taskByKtid.ContainsKey($taskKtid)){$taskByKtid[$taskKtid]=-1}
        else{$taskByKtid[$taskKtid]=$taskEntries.Count}
        $taskEntries.Add($taskEntry)
        $taskAt+=($taskSize+3) -band -4
    }
    if([BitConverter]::ToUInt32($Data,16) -ne $taskEntries.Count){throw 'ScreenLayout.rdb 항목 수가 올바르지 않습니다.'}
    $taskHeader=[byte[]]::new($taskHead);[Array]::Copy($Data,0,$taskHeader,0,$taskHead)
    return @{Header=$taskHeader;Entries=$taskEntries;ByKtid=$taskByKtid}
}
function Build-LayoutIndex($Index) {
    $taskStream=New-Object IO.MemoryStream
    $taskHeader=[byte[]]$Index.Header.Clone()
    [Array]::Copy([BitConverter]::GetBytes([uint32]$Index.Entries.Count),0,$taskHeader,16,4)
    $taskStream.Write($taskHeader,0,$taskHeader.Length)
    foreach($taskEntry in $Index.Entries) {
        $taskStream.Write($taskEntry,0,$taskEntry.Length)
        $taskPad=(4-($taskEntry.Length%4))%4
        if($taskPad){$taskStream.Write(([byte[]]::new($taskPad)),0,$taskPad)}
    }
    return ,$taskStream.ToArray()
}
function Get-LayoutKtid([byte[]]$Entry){return [BitConverter]::ToUInt32($Entry,36)}
function Get-LayoutLocator([byte[]]$Entry) {
    $taskLength=[BitConverter]::ToUInt64($Entry,16)
    if($taskLength -eq 0 -or $taskLength -gt [uint64]($Entry.Length-40)){return $null}
    $taskText=[Text.Encoding]::ASCII.GetString($Entry,$Entry.Length-[int]$taskLength,[int]$taskLength).TrimEnd([char]0)
    $taskMatch=[regex]::Match($taskText,'^([0-9a-f]+)@([0-9a-f]+)(?:#([0-9a-f]+))?$')
    if(-not $taskMatch.Success){return $null}
    $taskBank=if($taskMatch.Groups[3].Success){[Convert]::ToInt64($taskMatch.Groups[3].Value,16)}else{0}
    return ('{0}:{1}:{2}' -f [Convert]::ToInt64($taskMatch.Groups[1].Value,16),[Convert]::ToInt64($taskMatch.Groups[2].Value,16),$taskBank)
}
function Get-LayoutBanks($Index) {
    $taskBanks=New-Object 'System.Collections.Generic.HashSet[long]'
    foreach($taskEntry in $Index.Entries) {
        $taskLocator=Get-LayoutLocator $taskEntry
        if($taskLocator){[void]$taskBanks.Add([long]($taskLocator.Split(':')[2]))}
    }
    return ,$taskBanks
}
function New-LayoutEntry([byte[]]$Original,[long]$Offset,[long]$Size,[long]$Bank,[uint64]$Data) {
    $taskOld=[int][BitConverter]::ToUInt64($Original,16)
    $taskLocator=[Text.Encoding]::ASCII.GetBytes(('{0:x}@{1:x}#{2:x}' -f $Offset,$Size,$Bank)+[char]0)
    $taskKeep=$Original.Length-$taskOld;$taskLength=$taskKeep+$taskLocator.Length
    $taskEntry=[byte[]]::new($taskLength)
    [Array]::Copy($Original,0,$taskEntry,0,$taskKeep);[Array]::Copy($taskLocator,0,$taskEntry,$taskKeep,$taskLocator.Length)
    [Array]::Copy([BitConverter]::GetBytes([uint32]$taskLength),0,$taskEntry,8,4)
    [Array]::Copy([BitConverter]::GetBytes([uint64]$taskLocator.Length),0,$taskEntry,16,8)
    [Array]::Copy([BitConverter]::GetBytes([uint64]$Data),0,$taskEntry,24,8)
    return ,$taskEntry
}
function Get-LayoutTarget($Record,[long]$Bank){return ('{0}:{1}:{2}' -f [long]$Record.offset,[long]$Record.size,$Bank)}
function Test-ModLayoutBank([long]$Bank){return $Bank -ge 24 -and $Bank -le 31}
function Get-LayoutRestoreEntry($Record,$Layout,$Patch) {
    # user 2026-11-03: restore the installing user's actual previous entry.
    $taskKey=[string]([uint32]$Record.ktid);$taskPrevious=$null
    if($null -ne $Layout -and $Layout.PSObject.Properties.Name -contains 'previous_entries' -and $null -ne $Layout.previous_entries -and $Layout.previous_entries.PSObject.Properties.Name -contains $taskKey) {
        try {
            $taskCandidate=[Convert]::FromBase64String([string]$Layout.previous_entries.$taskKey)
            $taskLocator=Get-LayoutLocator $taskCandidate
            if(-not $taskLocator -or -not (Test-ModLayoutBank ([long]($taskLocator.Split(':')[2])))) { $taskPrevious=$taskCandidate }
            elseif($null -ne $Patch) {
                $taskBank=[long]($taskLocator.Split(':')[2]);$taskPath=Get-LayoutBankPath $taskBank
                if([IO.File]::Exists($taskPath)){$taskPrevious=$taskCandidate}
            }
        } catch {}
    }
    if($null -ne $taskPrevious){return ,$taskPrevious}
    $taskOriginal=[Convert]::FromBase64String($Record.original_entry)
    $taskOriginalLocator=Get-LayoutLocator $taskOriginal
    if($taskOriginalLocator -and (Test-ModLayoutBank ([long]($taskOriginalLocator.Split(':')[2])))){return $null}
    return ,$taskOriginal
}
function Reset-TraitLayout($Index,$Records,[long]$Bank,$Layout=$null,$Patch=$null) {
    # Only our entries that still point into our previous bank are returned to the
    # original entry. Any offset in that bank counts: a newer patch may resize records.
    $taskCount=0
    foreach($taskRecord in $Records) {
        $taskKtid=[uint32]$taskRecord.ktid
        # Reset every matching entry, as before, including duplicate KTIDs.
        if(-not $Index.ByKtid.ContainsKey($taskKtid)){continue}
        $taskPositions=if($Index.ByKtid[$taskKtid] -ge 0){@($Index.ByKtid[$taskKtid])}else{
            for($i=0;$i -lt $Index.Entries.Count;$i++){
                if([BitConverter]::ToUInt32($Index.Entries[$i],36) -eq $taskKtid){$i}
            }
        }
        foreach($i in $taskPositions) {
            $taskEntry=$Index.Entries[$i];$taskLocator=Get-LayoutLocator $taskEntry
            if($taskLocator -and [long]($taskLocator.Split(':')[2]) -eq $Bank) {
                $taskRestore=Get-LayoutRestoreEntry $taskRecord $Layout $Patch
                if($null -ne $taskRestore){$Index.Entries[$i]=$taskRestore;$taskCount++}
            }
        }
    }
    return $taskCount
}
function Set-TraitLayout($Index,$Records,[long]$Bank) {
    $taskApplied=@();$taskSkipped=@()
    foreach($taskRecord in $Records) {
        $taskKtid=[uint32]$taskRecord.ktid
        if(-not $Index.ByKtid.ContainsKey($taskKtid) -or $Index.ByKtid[$taskKtid] -lt 0){$taskSkipped+=$taskRecord.ktid;continue}
        $taskAt=$Index.ByKtid[$taskKtid]
        $taskCurrent=$Index.Entries[$taskAt]
        $taskMine=(Get-LayoutLocator $taskCurrent) -eq (Get-LayoutTarget $taskRecord $Bank)
        if(-not $taskMine -and [Convert]::ToBase64String($taskCurrent) -cne $taskRecord.original_entry){$taskSkipped+=$taskRecord.ktid;continue}
        $taskOriginal=[Convert]::FromBase64String($taskRecord.original_entry)
        if(-not $taskMine -and -not ($taskRecord.PSObject.Properties.Name -contains 'previous_entry_saved' -and $taskRecord.previous_entry_saved)) {
            if($null -eq $script:taskPreviousEntries){$script:taskPreviousEntries=@{}}
            $taskKey=[string]$taskKtid
            if(-not $script:taskPreviousEntries.ContainsKey($taskKey)){$script:taskPreviousEntries[$taskKey]=[Convert]::ToBase64String($taskCurrent)}
        }
        $Index.Entries[$taskAt]=New-LayoutEntry $taskOriginal ([long]$taskRecord.offset) ([long]$taskRecord.size) $Bank ([uint64]$taskRecord.dsz)
        $taskApplied+=$taskRecord.ktid
    }
    return @{Applied=$taskApplied;Skipped=$taskSkipped}
}
function Get-LayoutBankPath([long]$Bank){if($Bank -eq 0){return Join-Path $taskGame '0002\ScreenLayout.rdb.bin'};return Join-Path $taskGame ('0002\ScreenLayout.rdb.bin'+$Bank)}
# 2026-11-05 local3 (user: a feature that is off in this EXE build leaves no screen change behind, docs/UI_RESOURCE_LIFECYCLE.md
# section 8). EXE TimeDateStamp -> features that own ScreenLayout records and that SAN14_Convenience.dll switches off in that build
# (its guards decide at run time; tools/check_addresses.py (c) fails when a feature other than the CCZ ones is off on the reference
# build 1a4a447d). local10 (2026-11-06): the traits9 payloads are table ids now, so the nine-slot code
# runs on 0x6AD06F53 (Steam build 25953386, 1a4a447d) too and its four ScreenLayout records are applied; no build withholds a feature
# any more (the table stays for a future build, keyed by the EXE TimeDateStamp as 8 hex digits).
$taskBuildLayoutOff=@{}
function Get-GameBuildLayoutOff {
    # Unknown, unreadable or missing executable: nothing is withheld (the DLL guards still protect the game at run time).
    $taskExe=Join-Path $taskGame 'SAN14CE_KO.exe'
    try {
        if(-not [IO.File]::Exists($taskExe)){return @()}
        $taskStream=[IO.File]::Open($taskExe,[IO.FileMode]::Open,[IO.FileAccess]::Read,[IO.FileShare]::ReadWrite)
        try {
            $taskHead=[byte[]]::new(4096);$taskRead=$taskStream.Read($taskHead,0,4096)
            if($taskRead -lt 0x100 -or $taskHead[0] -ne 0x4D -or $taskHead[1] -ne 0x5A){return @()}
            $taskPe=[BitConverter]::ToInt32($taskHead,0x3C)
            if($taskPe -lt 0x40 -or $taskPe+12 -gt $taskRead -or [BitConverter]::ToUInt32($taskHead,$taskPe) -ne 0x00004550){return @()}
            $taskStamp=('{0:X8}' -f [BitConverter]::ToUInt32($taskHead,$taskPe+8))
        } finally {$taskStream.Dispose()}
        if($taskBuildLayoutOff.ContainsKey($taskStamp)){return @($taskBuildLayoutOff[$taskStamp])}
    } catch {}
    return @()
}
# compat1210 (user 2026-12-10, gallery mods): an integer key of another mod's ini (the Layout peer rules read the same files the same
# way, GetPrivateProfileInt with a fallback); a missing file or key gives the fallback.
function Get-ForeignIniInt([string]$Path,[string]$Section,[string]$Key,[int]$Fallback) {
    if(-not [IO.File]::Exists($Path)){return $Fallback}
    $taskIn=$false
    foreach($taskLine in [IO.File]::ReadAllLines($Path)) {
        $taskText=$taskLine.Trim()
        if($taskText -match '^\[(.+)\]$'){$taskIn=($Matches[1].Trim() -ieq $Section);continue}
        if($taskIn -and $taskText -match '^([^=;#]+)=(.*)$' -and $Matches[1].Trim() -ieq $Key) {
            $taskValue=0;if([int]::TryParse((($Matches[2].Trim()) -split '[\s;]')[0],[ref]$taskValue)){return $taskValue}
            return $Fallback
        }
    }
    return $Fallback
}
function Get-TraitLayoutPlan($State,$Patch,[bool]$Install,$FeatureValues=$null) {
    # Returns the index/bank writes. Nothing is written here.
    $taskIndexPath=Join-Path $taskGame '0002\ScreenLayout.rdb'
    $taskPlan=@{Writes=@{};Deletes=@();State=$null;Changed=$false;Messages=@()}
    $script:taskPreviousEntries=@{}
    if(-not [IO.File]::Exists($taskIndexPath)){
        if($Install){$taskPlan.Messages+='0002\ScreenLayout.rdb가 없어 개성 9칸 화면 확장을 건너뜁니다.'}
        return $taskPlan
    }
    $taskOldBytes=[IO.File]::ReadAllBytes($taskIndexPath)
    $taskIndex=Read-LayoutIndex $taskOldBytes
    $taskRecords=if($null -ne $Patch){$Patch.records}else{$null}
    $taskReleased=@()
    $taskLegacy=$null -ne $State -and $State.PSObject.Properties.Name -contains 'modules' -and $null -ne $State.modules -and
        $State.modules.PSObject.Properties.Name -contains '0002/ScreenLayout.rdb.bin31'
    if($taskLegacy -and $null -ne $taskRecords) {
        # v11.22-v11.30 used a fixed bank 31, the same name as a face editor.
        [void](Reset-TraitLayout $taskIndex $taskRecords 31 $State.layout $Patch)
        $taskReleased+=@{Bank=31;Hash=$State.modules.'0002/ScreenLayout.rdb.bin31'}
        $taskPlan.Changed=$true
    }
    $taskPrevious=$null
    if($null -ne $State -and $State.PSObject.Properties.Name -contains 'layout' -and $null -ne $State.layout -and $null -ne $taskRecords) {
        $taskPrevious=$State.layout
        if($taskPrevious.PSObject.Properties.Name -contains 'previous_entries' -and $null -ne $taskPrevious.previous_entries){foreach($p in $taskPrevious.previous_entries.PSObject.Properties){$script:taskPreviousEntries[$p.Name]=$p.Value}}
        [void](Reset-TraitLayout $taskIndex $taskRecords ([long]$taskPrevious.bank) $taskPrevious $Patch)
        $taskReleased+=@{Bank=[long]$taskPrevious.bank;Hash=$taskPrevious.bank_sha256}
    }
    # user 2026-11-03: these resource records belong to CCZ sprites, not merely
    # to the installed convenience DLL. Restore old fixed-bank leftovers too.
    $taskCczKeys=@([uint32]0x3DA1641D,[uint32]0x757F1A41,[uint32]0x5C046EA3)
    # user 2026-11-03: speed owns atlas/table/popup/HUD, not just native hooks.
    $taskSpeedKeys=@([uint32]0x301526D7,[uint32]0xFEA5F28CL,[uint32]0x40F993CE,[uint32]0x454A1BCC)
    # user 2026-11-10: [diagnostics] ai_trace + ai_trace_original (with the diagnostics group) publish no convenience hook at
    # all (native_split_install.inl trace_only), so the convenience-owned screen records follow as off.
    $taskTraceOnly=$null -ne $FeatureValues
    foreach($taskKey in 'groups.diagnostics','diagnostics.ai_trace','diagnostics.ai_trace_original') {if(-not $taskTraceOnly){break};$taskTraceOnly=$FeatureValues.Contains($taskKey) -and $FeatureValues[$taskKey] -ne 0}
    $taskSpeedOn=$null -eq $FeatureValues -or (-not $taskTraceOnly -and $FeatureValues['groups.convenience'] -ne 0 -and (-not $FeatureValues.Contains('game_flow.speed_buttons') -or $FeatureValues['game_flow.speed_buttons'] -ne 0))
    # compat1210: the integrated patch's progress-speed module (통합편의 ProgressSpeedModule, the Layout speed_buttons peer rule) ships its
    # own record of the speed popup (301526D7). Detected on and [compat] speed_buttons not 1 (default 0 = theirs): our four speed records
    # stay out so theirs keeps working; 1 = ours (Layout switches their key off at the next start).
    $taskForeignSpeed=(Get-ForeignIniInt (Join-Path $taskGame 'SAN14Mods\modules\IntegratedConvenience_GreenlandCompat.ini') 'Mod' 'Enabled' 0) -ne 0 -and
        (Get-ForeignIniInt (Join-Path $taskGame 'San14ModSettings.ini') 'Convenience' 'ProgressSpeedModule' 0) -ne 0
    # compat1210h: a missing [compat] speed_buttons = the installer default 1 (ours), as Layout reads it (an ini not yet normalized by Apply).
    $taskSpeedTheirs=$null -ne $FeatureValues -and $FeatureValues.Contains('compat.speed_buttons') -and $FeatureValues['compat.speed_buttons'] -eq 0
    if($taskSpeedOn -and $taskForeignSpeed -and $taskSpeedTheirs){$taskSpeedOn=$false}
    # compat1212-13 (user 2026-12-12 「더 쉬운길로 가자 … 글자는 안넣어도 돼」): 통합패치 31번 주메뉴 그래픽 swaps nine records, our speed
    # atlas 301526D7 among them, and its installer puts none in while one belongs to another mod. The atlas and its sprite table
    # FEA5F28C (our ×4·×8 pictures) are never applied now: the new buttons wear the native >>> art (native_speed_buttons.inl kFastRow).
    # Only the popup (nodes 8..11) and HUD records stay ours; 31번 reads neither. An older install's two entries are put back.
    $taskSpeedArtKeys=@([uint32]0x301526D7,[uint32]0xFEA5F28CL)
    # user 2026-11-09 (PW36b): the two auto-command toggles own the main-screen layout 00_02_00_mein_pk (both KTIDs).
    # local17: the keys default off, so a missing key keeps the records out (rule: off = original screen). No feature values at all
    # (fixtures, Restore) keeps the local16 meaning: every record of the bank.
    # 2026-12-08 step 3: the delegation settings window layout (09_01_01_event_list_offset_00_en, 4478851E) follows the same two toggles.
    # local461: the 제외 무장/도시 pick window (11_01_08_00_item_en, 4ACE73EE) too.
    $taskAutoKeys=@([uint32]0x24E16FBE,[uint32]0x036BB544,[uint32]0x4478851E,[uint32]0x4ACE73EE)
    $taskAutoOn=$null -eq $FeatureValues -or (-not $taskTraceOnly -and $FeatureValues['groups.convenience'] -ne 0 -and (($FeatureValues.Contains('game_flow.auto_search') -and $FeatureValues['game_flow.auto_search'] -ne 0) -or ($FeatureValues.Contains('game_flow.auto_reward') -and $FeatureValues['game_flow.auto_reward'] -ne 0)))
    # user 2026-11-03: groups.ccz master also owns the CCZ layout records.
    $taskCczOn=$null -eq $FeatureValues -or (-not $taskTraceOnly -and $FeatureValues['groups.convenience'] -ne 0 -and (-not $FeatureValues.Contains('groups.ccz') -or $FeatureValues['groups.ccz'] -ne 0) -and $FeatureValues['ccz.ccz_sprites'] -ne 0)
    # 2026-12-08 officer_filter: the officer list anchor node (00_03_00_list_re, A3B4A82E) and the search panel layout
    # (12_01_01_help_offset_04_en, A8EDFDA8) belong to [officer_ui] officer_filter. Code default off: a missing key keeps them out.
    $taskOfficerKeys=@([uint32]0xA3B4A82EL,[uint32]0xA8EDFDA8L,[uint32]0x52337EC8L)
    $taskOfficerOn=$null -eq $FeatureValues -or (-not $taskTraceOnly -and $FeatureValues['groups.convenience'] -ne 0 -and $FeatureValues.Contains('officer_ui.officer_filter') -and $FeatureValues['officer_ui.officer_filter'] -ne 0)
    # v18.1 (user 2026-12-10 pub1210-2 「개성이 5개 이하면 원작창처럼 보여주고 개성 6개 이상 9개 이하면 확장판처럼」, 「개성 6개
    # 이상일때 이미 있는거 쓰면 좋잖아」): the four nine-slot detail-tab records (basic 9EA0EB77/F1D669AF, ability 49F89AB3/7C471B31)
    # shrank the original five trait labels for every officer, also with the nine-slot code off. They are never applied now: the
    # detail tabs keep the original layout and traits9_screens (local237) draws nine markers at run time only for an officer with
    # six or more traits. The records stay in the patch so an older install's entries are still put back (docs/V18_1_FIX.md 2).
    $taskTraits9Keys=@([uint32]0x49F89AB3,[uint32]0x7C471B31,[uint32]0x9EA0EB77L,[uint32]0xF1D669AFL)
    $taskTraits9On=$false
    if($null -ne $taskRecords) {
        # v18.1 (docs/V18_1_FIX.md 1): an install whose record is gone (AI_TacticsMod folder deleted) left entries of an older release
        # in a mod bank. A bank file whose hash is one of the eight bank files this mod ever published (every dist ZIP's
        # traits9_layout.json bank_sha256, v11.32..v18) is ours: each patch KTID that points into it goes back to its original entry.
        $taskPublishedBanks=@('9971ef99a075ceddb7fb0c5f73f3483128773aa2fd2676c6a020ae2fdbef4120','4340239ef44acb3b3ea949e58c89f9a9c1563248f0bae9d303bbe3970152adcb',
            'd621db0ff519b5644d6c9fbee87d7272c7dd6d9ab2cab8a6f0eacf1163a47d98','8e222bf07a8e751e53748443c0bf4dcb1594ccf657414201903796ea25c8b33e',
            'c33532ef92d01f976df5c8e3f44abead81191abbeb1e32665462b376c3fd642a','ee0b60bf9fbc108661298ccf8be3d27e4c348b49fa4d4c43c250fa027fc0725e',
            'cfeaf0442ba39006fbdeb92c6541e69688c268dd1a22b1276e9c660bbfe7860c','82c0bba9e2a0c8309a15bb1bb69e250221f3cdeddb5976a8308bea32b2fb067e')
        if($null -ne $Patch.bank_sha256){$taskPublishedBanks+=@($Patch.bank_sha256)}
        foreach($taskCandidate in 24..31) {
            $taskFile=Get-LayoutBankPath $taskCandidate
            if(-not [IO.File]::Exists($taskFile)){continue}
            $taskHash=Get-Digest $taskFile
            if($taskPublishedBanks -notcontains $taskHash){continue}
            $taskHit=$false
            foreach($taskRecord in $taskRecords) {
                $taskKtid=[uint32]$taskRecord.ktid
                if(-not $taskIndex.ByKtid.ContainsKey($taskKtid) -or $taskIndex.ByKtid[$taskKtid] -lt 0){continue}
                $taskAt=$taskIndex.ByKtid[$taskKtid];$taskCurrentLocator=Get-LayoutLocator $taskIndex.Entries[$taskAt]
                if(-not $taskCurrentLocator -or [long]($taskCurrentLocator.Split(':')[2]) -ne $taskCandidate){continue}
                $taskRestore=Get-LayoutRestoreEntry $taskRecord $taskPrevious $Patch
                if($null -eq $taskRestore){continue}
                $taskIndex.Entries[$taskAt]=$taskRestore;$taskHit=$true
            }
            if($taskHit -and -not (@($taskReleased | ForEach-Object { [long]$_.Bank }) -contains [long]$taskCandidate)){$taskReleased+=@{Bank=[long]$taskCandidate;Hash=$taskHash}}
        }
        # Restore without (or with a stale) layout record: our entries are recognised by
        # their exact patch locator (offset:size) in any mod bank 24..31. Other mods'
        # entries never carry these locators, so they stay byte-for-byte.
        foreach($taskCandidate in 24..31) {
            $taskHit=$false
            foreach($taskRecord in $taskRecords) {
                $taskKtid=[uint32]$taskRecord.ktid
                if($Install -and $taskCczKeys -notcontains $taskKtid){continue}
                if(-not $taskIndex.ByKtid.ContainsKey($taskKtid) -or $taskIndex.ByKtid[$taskKtid] -lt 0){continue}
                $taskAt=$taskIndex.ByKtid[$taskKtid]
                $taskCurrentLocator=Get-LayoutLocator $taskIndex.Entries[$taskAt]
                $taskLegacyRecord=@()
                if($taskCurrentLocator -and $null -ne $Patch.legacy_records){$taskLegacyRecord=@($Patch.legacy_records | Where-Object {[uint32]$_.ktid -eq $taskKtid -and [long]$_.offset -eq [long]($taskCurrentLocator.Split(':')[0]) -and [long]$_.size -eq [long]($taskCurrentLocator.Split(':')[1])})}
                $taskExactCurrent=$taskCurrentLocator -eq (Get-LayoutTarget $taskRecord ([long]$taskCandidate))
                $taskExactLegacy=$taskLegacyRecord.Count -gt 0
                if((Test-ModLayoutBank $taskCandidate) -and $taskCurrentLocator -and [long]($taskCurrentLocator.Split(':')[2]) -eq $taskCandidate -and ($taskExactCurrent -or $taskExactLegacy)) {
                    # An exact locator alone is insufficient evidence of ownership
                    # for stale CCZ records. Compare the referenced payload bytes.
                    if($taskCczKeys -contains $taskKtid) {
                        $taskFile=Get-LayoutBankPath $taskCandidate
                        if([IO.File]::Exists($taskFile)) {
                            $taskHash=Get-Digest $taskFile
                            $taskKnown=@();if($null -ne $Patch.legacy_bank_sha256){$taskKnown+=@($Patch.legacy_bank_sha256)};if($null -ne $Patch.bank_sha256){$taskKnown+=@($Patch.bank_sha256)}
                            if($null -ne $taskPrevious -and $taskPrevious.PSObject.Properties.Name -contains 'bank_sha256'){$taskKnown+=@($taskPrevious.bank_sha256)}
                            if($taskKnown -notcontains $taskHash){$taskPlan.Messages+=('ScreenLayout.rdb.bin{0}은 다른 모드가 사용 중이라 보존했습니다.' -f $taskCandidate);continue}
                        }
                    }
                    $taskRestore=Get-LayoutRestoreEntry $taskRecord $taskPrevious $Patch
                    if($null -eq $taskRestore){$taskPlan.Messages+=('KTID {0}의 원본 ScreenLayout 항목이 안전하지 않아 복원을 건너뛰었습니다.' -f $taskKtid);continue}
                    $taskIndex.Entries[$taskAt]=$taskRestore;$taskHit=$true
                }
            }
            if($taskHit -and -not (@($taskReleased | ForEach-Object { [long]$_.Bank }) -contains [long]$taskCandidate)) {
                $taskReleased+=@{Bank=[long]$taskCandidate;Hash=(Get-Digest (Get-LayoutBankPath $taskCandidate))}
            }
        }
    }
    $taskBanks=Get-LayoutBanks $taskIndex
    $taskKeep=$null
    foreach($taskOld in $taskReleased) {
        $taskPath=Get-LayoutBankPath $taskOld.Bank
        if((Get-Digest $taskPath) -eq $taskOld.Hash -and -not $taskBanks.Contains($taskOld.Bank)) {
            if($Install -and $taskOld.Bank -ne 31 -and $null -eq $taskKeep){$taskKeep=$taskOld.Bank}
            else{$taskPlan.Deletes+=$taskPath}
        } elseif((Get-Digest $taskPath) -ne $taskOld.Hash -and [IO.File]::Exists($taskPath)) {
            $taskPlan.Messages+=('ScreenLayout.rdb.bin{0}은 다른 모드가 사용 중이라 지우지 않았습니다.' -f $taskOld.Bank)
        }
    }
    if($Install -and $null -ne $taskRecords) {
        $taskBank=$taskKeep
        if($null -eq $taskBank) {
            foreach($taskCandidate in 30..24) {
                if(-not $taskBanks.Contains([long]$taskCandidate) -and -not [IO.File]::Exists((Get-LayoutBankPath $taskCandidate)) -and
                   -not ($taskPlan.Deletes -contains (Get-LayoutBankPath $taskCandidate))){$taskBank=[long]$taskCandidate;break}
            }
        }
        if($null -eq $taskBank) {
            $taskPlan.Messages+='비어 있는 ScreenLayout 번호(24~30)가 없어 개성 9칸 화면 확장을 건너뜁니다.'
        } else {
            $taskSelected=@($taskRecords | Where-Object {($taskCczOn -or $taskCczKeys -notcontains [uint32]$_.ktid) -and ($taskSpeedOn -or $taskSpeedKeys -notcontains [uint32]$_.ktid) -and $taskSpeedArtKeys -notcontains [uint32]$_.ktid -and ($taskAutoOn -or $taskAutoKeys -notcontains [uint32]$_.ktid) -and ($taskTraits9On -or $taskTraits9Keys -notcontains [uint32]$_.ktid) -and ($taskOfficerOn -or $taskOfficerKeys -notcontains [uint32]$_.ktid)})
            $taskResult=Set-TraitLayout $taskIndex $taskSelected $taskBank
            if($taskResult.Skipped.Count){$taskPlan.Messages+=('다른 모드가 바꾼 무장 화면 {0}개는 그대로 두었습니다. 해당 화면의 개성은 5칸으로 표시됩니다.' -f $taskResult.Skipped.Count)}
            if($taskResult.Applied.Count) {
                $taskBankPath=Get-LayoutBankPath $taskBank
                if((Get-Digest $taskBankPath) -ne $Patch.Hash){$taskPlan.Writes[$taskBankPath]=$Patch.Bytes}
                $taskPlan.State=@{format=1;bank=$taskBank;bank_sha256=$Patch.Hash;applied=@($taskResult.Applied);previous_entries=$script:taskPreviousEntries}
                if($null -eq $taskPrevious -or [long]$taskPrevious.bank -ne $taskBank){$taskPlan.Changed=$true}
                $taskPlan.Messages+=('개성 9칸 화면을 ScreenLayout.rdb.bin{0}에 연결했습니다.' -f $taskBank)
            }
        }
    }
    $taskNewBytes=Build-LayoutIndex $taskIndex
    if([Convert]::ToBase64String($taskNewBytes) -cne [Convert]::ToBase64String($taskOldBytes)){$taskPlan.Writes[$taskIndexPath]=$taskNewBytes;$taskPlan.Changed=$true}
    if($taskPlan.Deletes.Count){$taskPlan.Changed=$true}
    return $taskPlan
}
# v15.18 (user 2026-11-14 "앞으론 용량커지니까 지우고 되돌릴때도 깃헙에서 받으면 되는거아냐"): the 4계절 data under AI_TacticsMod\data\season
# (SAN14_ModPack.dll / season bake) goes with the mod. Restore removes it; Apply removes files the new package no longer lists.
# A rollback runs Restore first, and the older package is downloaded from GitHub again. A development checkout (src or .git) is never touched.
# Duel motion bind (2026-12-17 user 「자료 고쳐서 묶고」, 「모드 해제할때 정상으로 되돌아가기만하면 되지뭐」, 「그대로 색인 방식으로 설치까지
# 진행해」; docs/MANUAL_DUEL.md 10-27 / 10-28): the package's duel_motion.json (tools/motion/duelbind.py) names, per index file of
# 0002 (KIDSSystemResource: the person motion sets and their nodes; RRPreview: the retimed clips), a bank file of ours (bin30) and
# index entries: one that replaces an original entry (original_entry = its exact bytes) or a new one (original_entry null, added
# at the end). Original bank files are never written. Removal puts every original entry's bytes back, takes the added entries out
# and deletes our bank files, with no install record. accept_entries / accept_bank_sha256 = an older bind of ours, replaced on
# install and removed on removal. An entry or bank that is none of these (a game update, another mod) stops the whole bind on
# install (the duel DLL then keeps to the motions every set has) and is left alone on removal. Nothing is written here.
# 2026-12-26 (ships1226): the bind also holds the new ships' models and textures (CharacterEditor, MaterialEditor). Those groups are
# optional: when one of them does not fit, the ship groups are skipped (the editor DLL then shows the original ship) and the rest goes in.
function Get-MotionBindPlan([bool]$Install) {
    $taskPlan=@{Writes=@{};Deletes=@();Messages=@()}
    $taskJson=Join-Path $taskPayload 'duel_motion.json'
    if(-not [IO.File]::Exists($taskJson)){return $taskPlan}
    $taskBind=Get-Content -LiteralPath $taskJson -Raw -Encoding UTF8 | ConvertFrom-Json
    if($taskBind.format -eq 1){$taskGroups=@([pscustomobject]@{index=$taskBind.index;file='duel_motion.bin';bank=$taskBind.bank;bank_sha256=$taskBind.bank_sha256;records=$taskBind.records})}
    elseif($taskBind.format -eq 2){$taskGroups=@($taskBind.indexes)}
    else{throw '일기토 동작 자료의 형식을 모릅니다.'}
    # Two passes: the first only looks, so a part that has to stay out ("part": ships, troops; docs/MANUAL_DUEL.md 10-28) leaves nothing half done;
    # the second changes. Groups of one index file (ships in bank 30, troops in bank 31) share the one read of it.
    $taskChanged=$false;$taskForeign=$false;$taskOut=@{};$taskOff=@{};$taskIndexes=@{};$taskWork=@()
    foreach($taskGroup in $taskGroups) {
        if($taskGroup.index -cnotmatch '^[A-Za-z0-9]+$'){throw '일기토 동작 자료의 색인 이름이 올바르지 않습니다.'}
        $taskOptional=[bool]$taskGroup.optional;$taskPart=if($taskGroup.part){[string]$taskGroup.part}else{'ships'}
        $taskFile=Join-Path $taskPayload $taskGroup.file
        if($taskPart -ceq 'troops' -and -not [IO.File]::Exists($taskFile)){$taskOff[$taskPart]=$true}   # not downloaded: like a removal of this part
        elseif((Get-Digest $taskFile) -ne $taskGroup.bank_sha256){throw '일기토 동작 자료의 검사가 실패했습니다.'}
        $taskIndexPath=Join-Path $taskGame ('0002\'+$taskGroup.index+'.rdb')
        $taskBankPath=Join-Path $taskGame ('0002\'+$taskGroup.index+'.rdb.bin'+[long]$taskGroup.bank)
        if(-not [IO.File]::Exists($taskIndexPath)){if($Install){if($taskOptional){$taskOut[$taskPart]=$true}else{$taskForeign=$true}};continue}
        if(-not $taskIndexes.ContainsKey($taskIndexPath)){$taskIndexes[$taskIndexPath]=@{Index=(Read-LayoutIndex ([IO.File]::ReadAllBytes($taskIndexPath)));Touched=$false;Remove=@()}}
        $taskBankHash=Get-Digest $taskBankPath
        $taskBankOurs=($taskBankHash -eq $taskGroup.bank_sha256) -or ($null -ne $taskBankHash -and @($taskGroup.accept_bank_sha256) -contains $taskBankHash)
        $taskStrange=$Install -and $null -ne $taskBankHash -and -not $taskBankOurs
        $taskIndex=$taskIndexes[$taskIndexPath].Index;$taskRows=@()
        foreach($taskRecord in $taskGroup.records) {
            $taskKtid=[uint32]$taskRecord.ktid
            $taskPatched=[Convert]::FromBase64String($taskRecord.patched_entry)
            $taskOriginal=if($taskRecord.original_entry){[Convert]::FromBase64String($taskRecord.original_entry)}else{$null}
            # The index knows the place of each key (-1 = more than one). A walk over all entries for each record took 19 s here (2026-12-26).
            $taskAt=-1;$taskTwice=$false
            if($taskIndex.ByKtid.ContainsKey($taskKtid)){$taskAt=$taskIndex.ByKtid[$taskKtid];$taskTwice=$taskAt -lt 0}
            if($taskTwice){if($Install){$taskStrange=$true};continue}
            $taskNow=if($taskAt -ge 0){$taskIndex.Entries[$taskAt]}else{$null}
            $taskIsPatched=$null -ne $taskNow -and (Test-SameBytes $taskNow $taskPatched)
            $taskIsOld=$false
            if($null -ne $taskNow -and -not $taskIsPatched){foreach($taskText in @($taskRecord.accept_entries)){if($taskText -and (Test-SameBytes $taskNow ([Convert]::FromBase64String($taskText)))){$taskIsOld=$true}}}
            $taskIsOriginal=if($null -eq $taskOriginal){$null -eq $taskNow}else{$null -ne $taskNow -and (Test-SameBytes $taskNow $taskOriginal)}
            if($Install -and -not $taskIsPatched -and -not $taskIsOld -and -not $taskIsOriginal){$taskStrange=$true}
            $taskRows+=@{Ktid=$taskKtid;At=$taskAt;Patched=$taskPatched;Original=$taskOriginal;IsPatched=$taskIsPatched;IsOld=$taskIsOld}
        }
        if($taskStrange -and -not $taskOff.ContainsKey($taskPart)){if($taskOptional){$taskOut[$taskPart]=$true}else{$taskForeign=$true}}
        $taskWork+=@{IndexPath=$taskIndexPath;BankPath=$taskBankPath;File=$taskFile;BankHash=$taskBankHash;BankOurs=$taskBankOurs;Group=$taskGroup;Optional=$taskOptional;Part=$taskPart;Rows=$taskRows}
    }
    if($Install -and $taskForeign) {
        $taskPlan.Messages+='일기토 동작 자료(0002의 색인 또는 bin30)가 알려진 원본과 달라 동작 묶기를 건너뜁니다.'
        return $taskPlan
    }
    if($taskOut.ContainsKey('ships')){$taskPlan.Messages+='새 배 모형 자료(0002의 색인 또는 bin30)가 알려진 원본과 달라 새 배의 모형을 건너뜁니다. 새 배는 원작 배 모습으로 나옵니다.'}
    if($taskOut.ContainsKey('troops')){$taskPlan.Messages+='새 부대 모형 자료(0002의 색인 또는 bin31)가 알려진 원본과 달라 새 부대의 모형을 건너뜁니다. 모양을 정한 부대는 원작 병사 모습으로 나옵니다.'}
    foreach($taskItem in $taskWork) {
        if($taskItem.Optional -and $taskOut.ContainsKey($taskItem.Part)){continue}
        $taskAdd=$Install -and -not ($taskItem.Optional -and $taskOff.ContainsKey($taskItem.Part));$taskHeld=$taskIndexes[$taskItem.IndexPath];$taskIndex=$taskHeld.Index
        foreach($taskRow in $taskItem.Rows) {
            if($taskAdd) {
                if($taskRow.IsPatched){continue}
                if($taskRow.At -lt 0){$taskIndex.ByKtid[$taskRow.Ktid]=$taskIndex.Entries.Count;$taskIndex.Entries.Add($taskRow.Patched)}else{$taskIndex.Entries[$taskRow.At]=$taskRow.Patched}
                $taskHeld.Touched=$true
            } elseif($taskRow.IsPatched -or $taskRow.IsOld) {
                if($null -eq $taskRow.Original){$taskHeld.Remove+=$taskRow.At}else{$taskIndex.Entries[$taskRow.At]=$taskRow.Original}
                $taskHeld.Touched=$true
            }
        }
        if($taskAdd){if($taskItem.BankHash -ne $taskItem.Group.bank_sha256){$taskPlan.Writes[$taskItem.BankPath]=[IO.File]::ReadAllBytes($taskItem.File);$taskChanged=$true}}
        elseif($taskItem.BankOurs){$taskPlan.Deletes+=$taskItem.BankPath;$taskChanged=$true}
    }
    foreach($taskPath in @($taskIndexes.Keys)) {   # places are taken out last, from the end, so the others stay right
        $taskHeld=$taskIndexes[$taskPath];if(-not $taskHeld.Touched){continue}
        foreach($taskAt in @($taskHeld.Remove | Sort-Object -Descending)){$taskHeld.Index.Entries.RemoveAt($taskAt)}
        $taskPlan.Writes[$taskPath]=Build-LayoutIndex $taskHeld.Index;$taskChanged=$true
    }
    if($taskChanged) {
        if($Install){$taskPlan.Messages+='일기토 동작과 새 배·부대 모형을 게임 자료에 더했습니다(0002의 색인과 bin30·bin31, 해제하면 원본으로 돌아갑니다).'}
        else{$taskPlan.Messages+='일기토 동작과 새 배·부대 모형 자료(0002의 색인)를 원본으로 되돌렸습니다.'}
    }
    return $taskPlan
}
# The bind's writes ride the layout plan: the same backup, atomic writes and put-back on failure. A bind that cannot be read never
# stops an install or a removal.
function Add-MotionBindPlan($Plan,[bool]$Install) {
    try {$taskMotion=Get-MotionBindPlan $Install}
    catch {$Plan.Messages+=('일기토 동작 자료를 처리하지 못해 건너뜁니다: '+$_.Exception.Message);return}
    foreach($taskPath in @($taskMotion.Writes.Keys)){$Plan.Writes[$taskPath]=$taskMotion.Writes[$taskPath]}
    $Plan.Deletes=@($Plan.Deletes)+@($taskMotion.Deletes)
    $Plan.Messages=@($Plan.Messages)+@($taskMotion.Messages)
}
function Remove-SeasonData($Keep) {
    $taskSeason=Join-Path $taskProject 'data\season'
    if(-not [IO.Directory]::Exists($taskSeason)){return}
    if([IO.Directory]::Exists((Join-Path $taskProject 'src')) -or (Test-Path -LiteralPath (Join-Path $taskProject '.git'))){return}
    $taskRemoved=0
    foreach($taskFile in [IO.Directory]::GetFiles($taskSeason)) {
        $taskName=[IO.Path]::GetFileName($taskFile)
        if(@('.dds','.cso','.dat','.log','.txt') -notcontains [IO.Path]::GetExtension($taskName).ToLowerInvariant()){continue}
        if($null -ne $Keep -and ($Keep -contains ('data/season/'+$taskName) -or $taskName -like '*.log' -or $taskName -like '*.txt')){continue}
        try{[IO.File]::Delete($taskFile);$taskRemoved++}catch{Write-Host ('계절 자료를 지우지 못했습니다: '+$taskName)}
    }
    if([IO.Directory]::GetFileSystemEntries($taskSeason).Length -eq 0){try{[IO.Directory]::Delete($taskSeason)}catch{}}
    if($taskRemoved){Write-Host ('4계절 자료 {0}개를 지웠습니다(AI_TacticsMod\data\season).' -f $taskRemoved)}
}
# v18.1 (user 2026-12-10 pub1210-1 「AI 모드 V18버전으로 업데이트 했는데 왜 설치/적용이 안되지? 그 전버전은 잘 됐었는데」,
# docs/V18_1_FIX.md 1): another mod that replaced or deleted dinput8.dll, a changed or missing own module, or a deleted AI_TacticsMod
# folder (no install record) used to stop both update and removal. Every loader this mod ever shipped carries the chain file name
# as a UTF-16 string (all 129 released dinput8.dll checked; none of 1,024 DLLs under reference_mod does), so the manager finds its
# own loader by content wherever another mod moved it, never chains its own loader (no load cycle), and backs up instead of refusing.
$taskLoaderMarker=[Text.Encoding]::GetEncoding(28591).GetString([Text.Encoding]::Unicode.GetBytes('SAN14_AI_PreviousInput.dll'))
function Test-AiLoaderBytes([byte[]]$Bytes){return $null -ne $Bytes -and [Text.Encoding]::GetEncoding(28591).GetString($Bytes).Contains($taskLoaderMarker)}
function Test-AiLoader([string]$Path){if(-not [IO.File]::Exists($Path)){return $false};return Test-AiLoaderBytes ([IO.File]::ReadAllBytes($Path))}
function Get-AiLoaderPlan([string[]]$OwnNames) {
    # Kind: own = dinput8.dll is a loader of this mod (any version); missing = no dinput8.dll; nested = another mod's dinput8.dll
    # loads our loader under another name (old fog loader: SAN14_Fog43_PreviousInput.dll), so only that file is updated;
    # foreign = another mod's dinput8.dll replaced ours without keeping it, so it becomes the chained previous DLL.
    $plan=[ordered]@{Kind='own';Path=$taskTarget;Name='dinput8.dll';ChainJunk=$false}
    # A chain file that is itself our loader would load itself again: it is backed up and dropped.
    if([IO.File]::Exists($taskChain) -and (Test-AiLoader $taskChain)){$plan.ChainJunk=$true}
    if(Test-AiLoader $taskTarget){return [pscustomobject]$plan}
    if(-not [IO.File]::Exists($taskTarget)){$plan.Kind='missing';return [pscustomobject]$plan}
    $chainName=[IO.Path]::GetFileName($taskChain)
    $alias=@(Get-ChildItem -LiteralPath $taskGame -Filter '*.dll' -File | Where-Object {
        $_.Name -ne 'dinput8.dll' -and $_.Name -ne $chainName -and $OwnNames -notcontains $_.Name -and $_.Length -lt 16MB -and (Test-AiLoader $_.FullName) })
    if($alias.Count -gt 1){throw ('다른 모드가 dinput8.dll을 바꾼 뒤 AI 모드 로더가 여러 이름('+(@($alias | ForEach-Object {$_.Name}) -join ', ')+')으로 남아 있어 자동으로 고치지 않습니다.')}
    if($alias.Count -eq 1) {
        $plan.Kind='nested';$plan.Path=$alias[0].FullName;$plan.Name=$alias[0].Name
        # A chain file that is a copy of the other mod's dinput8.dll would load our loader again through it: dropped too.
        if([IO.File]::Exists($taskChain) -and (Get-Digest $taskChain) -eq (Get-Digest $taskTarget)){$plan.ChainJunk=$true}
        return [pscustomobject]$plan
    }
    $plan.Kind='foreign';return [pscustomobject]$plan
}
function New-ManagerBackup([string]$Prefix,$Files) {
    $root=[IO.Path]::GetFullPath((Join-Path $taskProject 'backup'))
    $dir=[IO.Path]::GetFullPath((Join-Path $root ($Prefix+[Guid]::NewGuid().ToString('N'))))
    if(-not $dir.StartsWith($root+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw '백업 경로 오류입니다.'}
    [void][IO.Directory]::CreateDirectory($dir)
    foreach($f in $Files.Keys){if($null -ne $Files[$f]){[IO.File]::WriteAllBytes((Join-Path $dir ([IO.Path]::GetFileName($f))),$Files[$f])}}
    return $dir
}
# 리팩토링 2단계 (2026-12-14): feature packages SAN14F_<id>.dll (src/package_api.h) are optional modules like SAN14_Host.dll, and
# AI_TacticsMod\load_list.ini ([packages] name=1/0, src/load_list.h) names the installed ones for the loader. Apply writes it from the
# package's SAN14F_ files, keeping a 0 (switched off) that the file already holds; Restore deletes it. No package = no file.
$taskPackageModules=@('SAN14F_adjacency.dll','SAN14F_advisor.dll','SAN14F_caravan_stay.dll','SAN14F_duel.dll','SAN14F_encircle.dll','SAN14F_hire.dll','SAN14F_info.dll','SAN14F_merit.dll','SAN14F_name_lookup.dll','SAN14F_modpack.dll','SAN14F_perf.dll','SAN14F_personnel.dll','SAN14F_quick.dll','SAN14F_tactics.dll')
# 2026-12-28 edui1228-17: packages whose code went into another DLL (SAN14F_facing -> SAN14_ScenarioEditor). Never in a new package; an update takes the owned copy out.
$taskRetiredPackages=@('SAN14F_facing.dll','SAN14F_extra_traits.dll')
$taskLoadList=Join-Path $taskProject 'load_list.ini'
function Get-LoadListBytes([string[]]$Names) {
    $packages=@($taskPackageModules | Where-Object { $Names -contains $_ })
    if($packages.Count -eq 0){return $null}
    $old=@{}
    if([IO.File]::Exists($taskLoadList)) {
        $raw=[IO.File]::ReadAllBytes($taskLoadList)
        $text=if($raw.Length -ge 2 -and $raw[0] -eq 0xFF -and $raw[1] -eq 0xFE){[Text.Encoding]::Unicode.GetString($raw,2,$raw.Length-2)}else{[Text.Encoding]::UTF8.GetString($raw).TrimStart([char]0xFEFF)}
        foreach($line in ($text -split "`r?`n")){if($line -match '^\s*(SAN14F_[A-Za-z0-9_]+\.dll)\s*=\s*([01])\s*$' -and -not $old.ContainsKey($Matches[1])){$old[$Matches[1]]=$Matches[2]}}
    }
    $lines=@('[packages]')
    foreach($name in $packages){$lines+=($name+'='+$(if($old.ContainsKey($name)){$old[$name]}else{'1'}))}
    return [byte[]](@(0xFF,0xFE)+[Text.Encoding]::Unicode.GetBytes(($lines -join "`r`n")+"`r`n"))
}
# 2026-12-17: $x=if(..){ReadAllBytes} unrolls the file byte by byte through the pipeline (3 s per run for our DLLs); the comma keeps byte[].
function Read-FileOrNull([string]$Path){if([IO.File]::Exists($Path)){return ,[IO.File]::ReadAllBytes($Path)};return $null}
function Test-SameBytes([byte[]]$A,[byte[]]$B) {
    if($null -eq $A -or $null -eq $B){return $null -eq $A -and $null -eq $B}
    if($A.Length -ne $B.Length){return $false}
    for($i=0;$i -lt $A.Length;$i++){if($A[$i] -ne $B[$i]){return $false}}
    return $true
}
function Invoke-SplitPackage {
    Assert-GameClosed
    $taskAllowed=@('SAN14_CombatAI.dll','SAN14_Convenience.dll','SAN14_CCZ.dll','SAN14_Layout.dll','SAN14_ModPack.dll','SAN14_Multiplay.dll','SAN14_ScenarioEditor.dll','SAN14_Host.dll','SAN14_전법설명.txt')+$taskLegacyLayout+$taskPackageModules+$taskRetiredPackages
    # 2026-11-01 user: 조조전 탭 = SAN14_CCZ.dll (v15+). Optional in a package; older packages do not know the
    # name, so a restore drops it from the record it leaves (the file itself is deleted) for an older Apply.
    # 2026-11-05 user exception: SAN14_Layout.dll (5th DLL, loaded first by dinput8) is listed the same way, so packages from before
    # it existed still apply; a package that carries it is hash-checked, installed and restored like every other module.
    $taskOptionalModules=@('SAN14_CCZ.dll','SAN14_Layout.dll','SAN14_ModPack.dll','SAN14_Multiplay.dll','SAN14_ScenarioEditor.dll','SAN14_Host.dll')+$taskPackageModules+$taskRetiredPackages   # 2026-11-13 user: SAN14_ModPack.dll = other authors' patches
    # 2026-12-04 user (멀티플레이·180 모드팩 탭 퇴역): SAN14_ModPack.dll / SAN14_Multiplay.dll are no longer shipped. An update whose
    # package omits one removes the owned copy (hash-checked, backed up, put back on failure); any other omitted module still blocks it.
    $taskRetiredModules=@('SAN14_ModPack.dll','SAN14_Multiplay.dll')+$taskRetiredPackages
    $taskDropModules=@()
    # Reference text only; no DLL reads it. A same-named file from another mod or an
    # older copy never blocks install/update/restore: it is left as it is, not owned.
    $taskOptionalAssets=@('SAN14_전법설명.txt')
    $taskState=$null
    if([IO.File]::Exists($taskStateFile)){$taskState=Get-Content -LiteralPath $taskStateFile -Raw -Encoding UTF8 | ConvertFrom-Json}
    $taskOwned=@{}
    if($null -ne $taskState -and $taskState.PSObject.Properties.Name -contains 'modules' -and $null -ne $taskState.modules) {
        foreach($taskProperty in $taskState.modules.PSObject.Properties) {
            if($taskAllowed -notcontains $taskProperty.Name){throw '설치 기록에 지원하지 않는 DLL 이름이 있습니다.'}
            # Old whole-index layout records are migrated by Get-TraitLayoutPlan.
            if($taskLegacyLayout -notcontains $taskProperty.Name){$taskOwned[$taskProperty.Name]=$taskProperty.Value}
        }
    }
    $taskPatch=$null
    $taskPatchJson=Join-Path $taskPayload 'traits9_layout.json';$taskPatchBin=Join-Path $taskPayload 'traits9_layout.bin'
    if([IO.File]::Exists($taskPatchJson)) {
        $taskPatch=Get-Content -LiteralPath $taskPatchJson -Raw -Encoding UTF8 | ConvertFrom-Json
        if($taskPatch.format -ne 1 -or (Get-Digest $taskPatchBin) -ne $taskPatch.bank_sha256){throw '개성 9칸 화면 자료의 검사가 실패했습니다.'}
        $taskPatch | Add-Member -NotePropertyName Bytes -NotePropertyValue ([IO.File]::ReadAllBytes($taskPatchBin))
        $taskPatch | Add-Member -NotePropertyName Hash -NotePropertyValue $taskPatch.bank_sha256
    }
    $taskCurrent=Get-Digest $taskTarget
    $taskWasInstalled=$null -ne $taskState -and $taskState.installed
    if($Mode -eq 'Restore') {
        if($null -eq $taskState){Write-Host 'AI 모드 설치 기록이 없습니다. 파일을 변경하지 않았습니다.';return}
        if(-not $taskWasInstalled) {
            # v18.1: another mod may have installed its dinput8.dll after the removal; that file is not ours and stays as it is.
            # An earlier restore may have left our layout entries (missing layout record):
            # clean only entries that still carry this mod's exact patch locators.
            $taskLeft=Get-TraitLayoutPlan $taskState $taskPatch $false
            Add-MotionBindPlan $taskLeft $false
            if($taskLeft.Writes.Count -or $taskLeft.Deletes.Count) {
                Assert-GameClosed
                $taskBackup=@{}
                foreach($taskPath in @($taskLeft.Writes.Keys)+$taskLeft.Deletes){if([IO.File]::Exists($taskPath)){$taskBackup[$taskPath]=[IO.File]::ReadAllBytes($taskPath)}}
                try {
                    foreach($taskPath in $taskLeft.Writes.Keys){Write-Atomic $taskPath $taskLeft.Writes[$taskPath]}
                    foreach($taskPath in $taskLeft.Deletes){[IO.File]::Delete($taskPath)}
                } catch {
                    foreach($taskPath in $taskBackup.Keys){Write-Atomic $taskPath $taskBackup[$taskPath]}
                    throw
                }
                foreach($taskMessage in $taskLeft.Messages){Write-Host $taskMessage}
                Write-Host '남아 있던 개성 9칸·진행 속도 화면을 원본으로 되돌렸습니다.'
            }
            Write-Host 'AI 모드는 이미 해제되어 있습니다.';return
        }
        # v18.1: our loader is found by content (Get-AiLoaderPlan); a changed own module or a foreign dinput8.dll no longer stops the
        # removal. Changed files go to backup\split_restore_* first; a foreign dinput8.dll stays where it is.
        $taskLoader=Get-AiLoaderPlan $taskAllowed
        $taskOldFiles=@{$taskStateFile=[IO.File]::ReadAllBytes($taskStateFile)}
        foreach($taskPath in @($taskTarget,$taskChain,$taskLoader.Path)){if(-not $taskOldFiles.ContainsKey($taskPath)){$taskOldFiles[$taskPath]=Read-FileOrNull $taskPath}}
        $taskKeep=@{}
        foreach($taskName in @($taskOwned.Keys)) {
            $taskPath=Join-Path $taskGame $taskName
            $taskHash=Get-Digest $taskPath
            if($taskOptionalAssets -contains $taskName -and $taskHash -ne $taskOwned[$taskName]) {
                $taskOwned.Remove($taskName);Write-Host ($taskName+'은(는) 바뀌었거나 없어서 그대로 둡니다.');continue
            }
            if($null -eq $taskHash){continue}
            $taskOldFiles[$taskPath]=[IO.File]::ReadAllBytes($taskPath)
            if($taskHash -ne $taskOwned[$taskName]){$taskKeep[$taskPath]=$taskOldFiles[$taskPath]}
        }
        $taskLayout=Get-TraitLayoutPlan $taskState $taskPatch $false
        Add-MotionBindPlan $taskLayout $false
        foreach($taskPath in @($taskLayout.Writes.Keys)+$taskLayout.Deletes){if([IO.File]::Exists($taskPath)){$taskOldFiles[$taskPath]=[IO.File]::ReadAllBytes($taskPath)}}
        if([IO.File]::Exists($taskLoadList)){$taskOldFiles[$taskLoadList]=[IO.File]::ReadAllBytes($taskLoadList)}
        # The chained previous DLL goes back to where our loader sat; a chain file that is our own loader is only dropped.
        $taskOriginal=if([IO.File]::Exists($taskChain) -and -not $taskLoader.ChainJunk){,[IO.File]::ReadAllBytes($taskChain)}else{$null}
        if($taskLoader.ChainJunk -or ($taskLoader.Kind -eq 'foreign' -and [IO.File]::Exists($taskChain))){$taskKeep[$taskChain]=$taskOldFiles[$taskChain]}
        $taskRestoreBackup=if($taskKeep.Count){New-ManagerBackup 'split_restore_' $taskKeep}else{$null}
        Assert-GameClosed
        try {
            if($taskLoader.Kind -ne 'foreign') {
                if($null -eq $taskOriginal){if([IO.File]::Exists($taskLoader.Path)){[IO.File]::Delete($taskLoader.Path)}}else{Write-Atomic $taskLoader.Path $taskOriginal}
            }
            if([IO.File]::Exists($taskChain)){[IO.File]::Delete($taskChain)}
            foreach($taskName in $taskOwned.Keys){$taskPath=Join-Path $taskGame $taskName;if([IO.File]::Exists($taskPath)){[IO.File]::Delete($taskPath)}}
            if([IO.File]::Exists($taskLoadList)){[IO.File]::Delete($taskLoadList)}
            foreach($taskPath in $taskLayout.Writes.Keys){Write-Atomic $taskPath $taskLayout.Writes[$taskPath]}
            foreach($taskPath in $taskLayout.Deletes){[IO.File]::Delete($taskPath)}
            $taskLeftModules=@{};foreach($taskName in $taskOwned.Keys){if($taskOptionalModules -notcontains $taskName){$taskLeftModules[$taskName]=$taskOwned[$taskName]}}
            $taskNewState=@{installed=$false;installed_sha256=$taskState.installed_sha256;previous_sha256=(Get-Digest $taskTarget);exe_unchanged=$true;
                modules=$taskLeftModules;release_version=$null;install_backup=$taskState.install_backup}   # v16.3.1: no installed version once removed
            Write-State $taskNewState
        } catch {
            foreach($taskPath in $taskOldFiles.Keys){if($null -eq $taskOldFiles[$taskPath]){if([IO.File]::Exists($taskPath)){[IO.File]::Delete($taskPath)}}else{Write-Atomic $taskPath $taskOldFiles[$taskPath]}}
            throw
        }
        foreach($taskMessage in $taskLayout.Messages){Write-Host $taskMessage}
        if($taskLoader.Kind -eq 'foreign'){Write-Host '다른 모드의 dinput8.dll은 그대로 둡니다.'}
        if($taskLoader.Kind -eq 'nested'){Write-Host ('다른 모드가 불러오던 '+$taskLoader.Name+'을(를) AI 모드 설치 전 파일로 되돌렸습니다.')}
        if($null -ne $taskRestoreBackup){Write-Host ('바뀌어 있던 파일('+(@($taskKeep.Keys | ForEach-Object {[IO.Path]::GetFileName($_)}) -join ', ')+')은 지우기 전에 '+$taskRestoreBackup+'에 백업했습니다.')}
        Remove-SeasonData $null
        # v16.3.1 (user 2026-11-15 "모드 해제 ... 배포판 v15.14 받아서 설치했는데 계속 이게 뜨는데"): the installer's update record
        # (updates\state.json: installed / previous version) goes with the mod, so after removal an older package installs from
        # its own files and no "지난 업데이트" colours are left. The settings backups in updates\ stay.
        $taskUpdateState=Join-Path $taskProject 'updates\state.json'
        if([IO.File]::Exists($taskUpdateState)){try{[IO.File]::Delete($taskUpdateState)}catch{Write-Host '업데이트 기록(updates\state.json)을 지우지 못했습니다.'}}
        Write-Host '로더·전투 판단·편의·조조전 기능 DLL을 해제하고 설치 전 구성을 복구했습니다.'
        return
    }
    if(-not [IO.File]::Exists($taskExe)){throw 'SAN14CE_KO.exe가 없습니다. ZIP을 실제 게임 실행 파일과 같은 폴더에 풀어 주세요.'}
    try { Assert-GameBuild $taskExe }
    catch { Write-CompatibilityDiagnostic; throw }
    $taskExeHash=Get-Digest $taskExe
    if($taskOriginalHashes -notcontains $taskExeHash) {
        Write-Host '지원 PE 빌드 지문이 일치합니다. EXE 전체 해시 차이는 설치 차단 사유가 아닙니다.'
        Write-Host ('현재 EXE SHA256: ' + $taskExeHash)
        Write-Host '게임 실행 시 DLL이 복호화된 코드 CRC와 후킹 원본 바이트를 다시 검사합니다.'
    }
    $taskManifest=Get-Content -LiteralPath (Join-Path $taskPayload 'manifest.json') -Raw -Encoding UTF8 | ConvertFrom-Json
    if($taskManifest.split_modules.abi -ne 1){throw '지원하지 않는 분리 모드 형식입니다.'}
    $taskNames=@($taskManifest.split_modules.files.PSObject.Properties.Name)
    $taskRequired=@('dinput8.dll','SAN14_CombatAI.dll')
    if($taskManifest.split_modules.loader_only){$taskRequired+='SAN14_Convenience.dll'}
    if(@($taskNames | Where-Object { $taskOptionalModules -notcontains $_ }).Count -ne $taskRequired.Count){throw '분리 모드의 DLL 목록이 올바르지 않습니다.'}
    foreach($taskName in $taskRequired){if($taskNames -notcontains $taskName){throw '분리 모드의 필수 DLL이 없습니다.'}}
    $taskExpected=@{}
    foreach($taskName in $taskNames){$taskExpected[$taskName]=$taskManifest.split_modules.files.$taskName}
    if($taskManifest.PSObject.Properties.Name -contains 'assets') {
        foreach($taskAsset in $taskManifest.assets.PSObject.Properties) {
            if($taskAsset.Name -ne 'SAN14_전법설명.txt' -or $taskAsset.Value -notmatch '^[a-f0-9]{64}$'){throw '지원하지 않는 보조 파일입니다.'}
            $taskNames+=$taskAsset.Name;$taskExpected[$taskAsset.Name]=$taskAsset.Value
        }
    }
    # Current packages no longer carry the old reference text. Accept its old
    # ownership record on upgrade, but leave any existing file untouched. This
    # also handles an edited or missing copy without weakening DLL validation.
    foreach($taskName in $taskOptionalAssets) {
        if($taskNames -notcontains $taskName){$taskOwned.Remove($taskName)}
    }
    if($taskManifest.PSObject.Properties.Name -contains 'layout_patch') {
        if($null -eq $taskPatch -or $taskPatch.bank_sha256 -ne $taskManifest.layout_patch.bank_sha256 -or
           (Get-Digest $taskPatchJson) -ne $taskManifest.layout_patch.json_sha256){throw '개성 9칸 화면 자료가 배포 목록과 다릅니다.'}
    } else {$taskPatch=$null}
    $taskBytes=@{};$taskHashes=@{};$taskOldFiles=@{}
    foreach($taskName in $taskNames) {
        $taskSource=Join-Path $taskPayload $taskName
        $taskHash=Get-Digest $taskSource
        if(-not $taskHash -or $taskHash -ne $taskExpected[$taskName]){throw ('배포 '+$taskName+'의 해시 검사가 실패했습니다.')}
        $taskBytes[$taskName]=[IO.File]::ReadAllBytes($taskSource);$taskHashes[$taskName]=$taskHash
    }
    if($taskHashes['dinput8.dll'] -ne $taskManifest.dll_sha256){throw '배포 입력 DLL의 검사가 실패했습니다.'}
    foreach($taskName in @($taskNames | Where-Object { $taskOptionalAssets -contains $_ })) {
        $taskHash=Get-Digest (Join-Path $taskGame $taskName)
        $taskMine=$taskWasInstalled -and $taskOwned.ContainsKey($taskName) -and $taskHash -eq $taskOwned[$taskName]
        if($null -ne $taskHash -and -not $taskMine) {
            $taskNames=@($taskNames | Where-Object { $_ -ne $taskName });$taskOwned.Remove($taskName)
            Write-Host ('기존 '+$taskName+'은(는) 그대로 두고 설치합니다(모드 동작에 필요 없는 안내 파일).')
        } elseif($null -eq $taskHash -and $taskOwned.ContainsKey($taskName)) {$taskOwned.Remove($taskName)}
    }
    $taskRepaired=@()
    if($taskWasInstalled) {
        foreach($taskName in @($taskOwned.Keys)) {
            $taskInstalledHash=Get-Digest (Join-Path $taskGame $taskName)
            if($taskRetiredModules -contains $taskName -and $taskNames -notcontains $taskName) {
                # v18.1: a changed copy of a retired module is not deleted (it may be someone else's file now); it only leaves the record.
                $taskSame=$taskInstalledHash -eq $taskOwned[$taskName]
                $taskOwned.Remove($taskName)
                if($taskSame){$taskDropModules+=$taskName}
                elseif($null -ne $taskInstalledHash){Write-Host ('더 이상 배포하지 않는 '+$taskName+'이(가) 바뀌어 있어 그대로 둡니다.')}
                continue
            }
            if($taskNames -notcontains $taskName){throw '현재 모듈을 누락한 패키지로 업데이트할 수 없습니다.'}
        }
    }
    # v18.1: where our loader sits and what it chains (docs/V18_1_FIX.md 1); replaces the old 「설치된 입력 DLL 또는 보존 DLL이
    # 변경되었습니다」, 「보존용 DLL 이름이 이미 사용 중입니다」, 「AI DLL은 있으나 설치 기록이 없습니다」 and 「해제 후 입력 DLL이 변경되었습니다」 stops.
    $taskLoader=Get-AiLoaderPlan $taskAllowed
    $taskChainNow=Get-Digest $taskChain
    $taskChainAction='keep'
    if($taskLoader.Kind -eq 'foreign') {
        # The other mod's dinput8.dll becomes the chained previous DLL; an older chain file goes to the backup folder.
        $taskChainAction='write';$taskPrevious=$taskCurrent
        if($taskChainNow -eq $taskCurrent){$taskChainAction='keep'}
        Write-Host '다른 모드의 dinput8.dll을 백업하고, AI 모드 로더가 그 파일을 이어 불러오게 합니다.'
    } elseif($taskLoader.ChainJunk) {
        $taskChainAction='delete';$taskPrevious=$null
        Write-Host '보존 DLL 자리에 AI 모드 로더가 들어 있어 백업하고 치웁니다.'
    } else {
        $taskPrevious=$taskChainNow
        if($taskWasInstalled -and $taskChainNow -ne $taskState.previous_sha256 -and $null -ne $taskChainNow){Write-Host '보존 DLL이 설치 때와 달라 지금 파일을 그대로 이어 불러옵니다.'}
    }
    if($taskLoader.Kind -eq 'missing' -and $taskWasInstalled){Write-Host 'dinput8.dll이 없어 AI 모드 로더를 다시 놓습니다.'}
    if($taskLoader.Kind -eq 'nested'){Write-Host ('다른 모드의 dinput8.dll이 AI 모드 로더를 '+$taskLoader.Name+' 이름으로 불러오고 있어 그 파일만 새 판으로 바꿉니다. 다른 모드 로더는 그대로 둡니다.')}
    $taskAllCurrent=$taskWasInstalled -and $taskChainAction -eq 'keep' -and $taskPrevious -eq $taskState.previous_sha256 -and
        ([string]$taskState.loader_name) -eq $(if($taskLoader.Kind -eq 'nested'){$taskLoader.Name}else{''})
    foreach($taskName in $taskNames) {
        $taskPath=if($taskName -eq 'dinput8.dll'){$taskLoader.Path}else{Join-Path $taskGame $taskName};$taskHash=Get-Digest $taskPath
        # v18.1: a changed own module or one left without a record (deleted AI_TacticsMod folder) is backed up and replaced.
        if($taskName -ne 'dinput8.dll' -and $null -ne $taskHash -and (-not $taskWasInstalled -or -not $taskOwned.ContainsKey($taskName) -or $taskHash -ne $taskOwned[$taskName])){$taskRepaired+=$taskName}
        if($taskHash -ne $taskHashes[$taskName]){$taskAllCurrent=$false}
        $taskOldFiles[$taskPath]=Read-FileOrNull $taskPath
    }
    foreach($taskPath in @($taskTarget,$taskChain)){if(-not $taskOldFiles.ContainsKey($taskPath)){$taskOldFiles[$taskPath]=Read-FileOrNull $taskPath}}
    foreach($taskName in $taskDropModules){$taskAllCurrent=$false;$taskPath=Join-Path $taskGame $taskName;$taskOldFiles[$taskPath]=[IO.File]::ReadAllBytes($taskPath)}
    # Feature switches are chosen before any file changes (menu unless -NonInteractive).
    $taskSettings=Join-Path $taskProject '기능설정.ini'
    [void](Invoke-FeatureSelection $taskSettings (-not $NonInteractive))
    $taskFeatures=Get-FeatureValues (Read-FeatureIni $taskSettings)
    $taskLayout=Get-TraitLayoutPlan $taskState $taskPatch $true $taskFeatures
    Add-MotionBindPlan $taskLayout $true
    if($taskLayout.Changed -or $taskLayout.Writes.Count){$taskAllCurrent=$false}
    $taskLoadBytes=Get-LoadListBytes $taskNames
    $taskLoadNow=Read-FileOrNull $taskLoadList
    if(-not (Test-SameBytes $taskLoadBytes $taskLoadNow)){$taskAllCurrent=$false}
    if($taskAllCurrent) {
        # Files are current; still record a new release number or a released optional file.
        $taskRecorded=@{};foreach($taskName in $taskNames){if($taskName -ne 'dinput8.dll'){$taskRecorded[$taskName]=$taskHashes[$taskName]}}
        $taskStateModules=@{};foreach($taskProperty in $taskState.modules.PSObject.Properties){$taskStateModules[$taskProperty.Name]=$taskProperty.Value}
        $taskStateOwn=@($taskStateModules.Keys | Where-Object { $taskLegacyLayout -notcontains $_ })
        $taskSame=$taskStateOwn.Count -eq $taskRecorded.Count -and @($taskStateOwn | Where-Object { $taskStateModules[$_] -ne $taskRecorded[$_] }).Count -eq 0
        if($taskState.release_version -ne $taskManifest.release_version -or -not $taskSame) {
            foreach($taskName in @($taskStateModules.Keys)){if($taskLegacyLayout -notcontains $taskName){$taskStateModules.Remove($taskName)}}
            foreach($taskName in $taskRecorded.Keys){$taskStateModules[$taskName]=$taskRecorded[$taskName]}
            $taskState | Add-Member -NotePropertyName modules -NotePropertyValue ([pscustomobject]$taskStateModules) -Force
            $taskState | Add-Member -NotePropertyName release_version -NotePropertyValue $taskManifest.release_version -Force
            Assert-GameClosed
            Write-State $taskState
            Write-Host ('설치 기록을 '+$taskManifest.release_version+'(으)로 갱신했습니다.')
        }
        Remove-SeasonData @(if($taskManifest.PSObject.Properties.Name -contains 'season_assets'){$taskManifest.season_assets.PSObject.Properties.Name})
        Write-Host '모든 DLL이 최신 버전입니다.';return
    }
    foreach($taskPath in @($taskLayout.Writes.Keys)+$taskLayout.Deletes) {
        if(-not $taskOldFiles.ContainsKey($taskPath)){$taskOldFiles[$taskPath]=Read-FileOrNull $taskPath}
    }
    $taskOldFiles[$taskStateFile]=Read-FileOrNull $taskStateFile
    $taskOldFiles[$taskLoadList]=$taskLoadNow
    $taskBackupRoot=[IO.Path]::GetFullPath((Join-Path $taskProject 'backup'))
    $taskBackup=[IO.Path]::GetFullPath((Join-Path $taskBackupRoot ('split_install_'+[Guid]::NewGuid().ToString('N'))))
    if(-not $taskBackup.StartsWith($taskBackupRoot+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)){throw '백업 경로 오류입니다.'}
    [void][IO.Directory]::CreateDirectory($taskBackup)
    foreach($taskPath in $taskOldFiles.Keys) {
        if($null -ne $taskOldFiles[$taskPath]){[IO.File]::WriteAllBytes((Join-Path $taskBackup ([IO.Path]::GetFileName($taskPath))),$taskOldFiles[$taskPath])}
    }
    $taskNewModules=@{}
    foreach($taskName in $taskNames){if($taskName -ne 'dinput8.dll'){$taskNewModules[$taskName]=$taskHashes[$taskName]}}
    $taskNewState=@{installed=$true;installed_sha256=$taskHashes['dinput8.dll'];previous_sha256=$taskPrevious;exe_unchanged=$true;modules=$taskNewModules;release_version=$taskManifest.release_version;install_backup=$taskBackup}
    if($null -ne $taskLayout.State){$taskNewState.layout=$taskLayout.State}
    if($taskLoader.Kind -eq 'nested'){$taskNewState.loader_name=$taskLoader.Name}
    Assert-GameClosed
    try {
        # Every touched path (loader, chain, modules, layout, state) is in $taskOldFiles: a failure puts all of them back.
        if($taskChainAction -eq 'write'){Write-Atomic $taskChain $taskOldFiles[$taskTarget]}
        elseif($taskChainAction -eq 'delete'){[IO.File]::Delete($taskChain)}
        foreach($taskName in $taskNames){if($taskName -ne 'dinput8.dll'){Write-Atomic (Join-Path $taskGame $taskName) $taskBytes[$taskName]}}
        foreach($taskName in $taskDropModules){[IO.File]::Delete((Join-Path $taskGame $taskName))}
        foreach($taskPath in $taskLayout.Writes.Keys){Write-Atomic $taskPath $taskLayout.Writes[$taskPath]}
        foreach($taskPath in $taskLayout.Deletes){[IO.File]::Delete($taskPath)}
        if($null -ne $taskLoadBytes){Write-Atomic $taskLoadList $taskLoadBytes}elseif([IO.File]::Exists($taskLoadList)){[IO.File]::Delete($taskLoadList)}
        Write-Atomic $taskLoader.Path $taskBytes['dinput8.dll']
        Write-State $taskNewState
    } catch {
        foreach($taskPath in $taskOldFiles.Keys) {
            if($null -eq $taskOldFiles[$taskPath]){if([IO.File]::Exists($taskPath)){[IO.File]::Delete($taskPath)}}else{Write-Atomic $taskPath $taskOldFiles[$taskPath]}
        }
        throw
    }
    if($taskRepaired.Count){Write-Host ('바뀌었거나 설치 기록에 없던 '+($taskRepaired -join ', ')+'을(를) '+$taskBackup+'에 백업하고 새 판으로 바꿨습니다.')}
    foreach($taskMessage in $taskLayout.Messages){Write-Host $taskMessage}
    foreach($taskName in $taskDropModules){Write-Host ('더 이상 배포하지 않는 '+$taskName+'을(를) 지웠습니다.')}
    Remove-SeasonData @(if($taskManifest.PSObject.Properties.Name -contains 'season_assets'){$taskManifest.season_assets.PSObject.Properties.Name})
    Write-Host '로더·전투 판단·편의·조조전 기능 DLL을 설치했습니다. 평소 Steam/런처로 실행해 주세요.'
    Write-Host '기능을 나중에 바꾸려면 AI_TacticsMod\optional_tools\AI모드_기능선택.cmd를 실행하세요.'
}
