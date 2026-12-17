# compat1211-13/21: settings_live (live keys agree), the layout residue parsers (tests/layout_residue_fixture.cpp) and the row patch journal. Mock checks, not in-game.
$ErrorActionPreference='Stop'
$taskProject=Split-Path -Parent $PSScriptRoot
& python -B -X utf8 (Join-Path $PSScriptRoot 'verify_settings_live.py')
if($LASTEXITCODE -ne 0){throw 'settings live keys differ'}
$taskVc='C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231'
$taskSdk='C:\Program Files (x86)\Windows Kits\10';$taskVersion='10.0.26100.0'
$taskSavedPath=$env:PATH;$taskSavedInclude=$env:INCLUDE;$taskSavedLib=$env:LIB
try {
    $env:PATH="$taskVc\bin\Hostx64\x64;$taskSavedPath"
    $env:INCLUDE="$taskVc\include;$taskSdk\Include\$taskVersion\ucrt;$taskSdk\Include\$taskVersion\shared;$taskSdk\Include\$taskVersion\um"
    $env:LIB="$taskVc\lib\x64;$taskSdk\Lib\$taskVersion\ucrt\x64;$taskSdk\Lib\$taskVersion\um\x64"
    $taskOut=Join-Path $taskProject 'build/development';[void][IO.Directory]::CreateDirectory($taskOut)
    Push-Location -LiteralPath $taskOut
    try {
        & cl.exe /nologo /W4 /WX /wd4505 /utf-8 /O2 /MT /std:c++17 /EHsc (Join-Path $PSScriptRoot 'layout_residue_fixture.cpp') /Fe'layout_residue_fixture.exe' /link kernel32.lib
        if($LASTEXITCODE -ne 0){throw 'layout residue fixture build failed'}
        & '.\layout_residue_fixture.exe'
        if($LASTEXITCODE -ne 0){throw 'layout residue fixture failed'}
        # refactor1214-18: the whole switch on the real ModFeatures (cut out of native_core.inl) and a fake game index
        $taskCore=[IO.File]::ReadAllText((Join-Path $taskProject 'src/native_core.inl'))
        $taskFrom=$taskCore.IndexOf('struct ModFeatures {');$taskTo=if($taskFrom -ge 0){$taskCore.IndexOf("`n};",$taskFrom)}else{-1}
        if($taskTo -lt 0){throw 'ModFeatures not found in native_core.inl'}
        [IO.File]::WriteAllText((Join-Path $taskOut 'settings_live_features.inl'),$taskCore.Substring($taskFrom,$taskTo-$taskFrom+3)+"`n",(New-Object Text.UTF8Encoding($false)))
        & cl.exe /nologo /W4 /WX /wd4505 /utf-8 /O2 /MT /std:c++17 /EHsc "/I$taskOut" (Join-Path $PSScriptRoot 'settings_live_fixture.cpp') /Fe'settings_live_fixture.exe' /link kernel32.lib
        if($LASTEXITCODE -ne 0){throw 'settings live fixture build failed'}
        & '.\settings_live_fixture.exe'
        if($LASTEXITCODE -ne 0){throw 'settings live fixture failed'}
        # compat1211-21: the row patch journal (src/patch_journal.h) on a private page
        & cl.exe /nologo /W4 /WX /wd4505 /utf-8 /O2 /MT /std:c++17 /EHsc (Join-Path $PSScriptRoot 'patch_journal_fixture.cpp') /Fe'patch_journal_fixture.exe' /link kernel32.lib
        if($LASTEXITCODE -ne 0){throw 'patch journal fixture build failed'}
        & '.\patch_journal_fixture.exe'
        if($LASTEXITCODE -ne 0){throw 'patch journal fixture failed'}
    } finally {Pop-Location}
} finally {$env:PATH=$taskSavedPath;$env:INCLUDE=$taskSavedInclude;$env:LIB=$taskSavedLib}
