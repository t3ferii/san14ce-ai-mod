# Dev folder vs game folder (user 2026-12-11 layout-sep). Same rule as tools/san14_paths.py:
#   env SAN14_GAME -> <repo parent>\game_root.txt (first non-empty line) -> nearest ancestor holding SAN14CE_KO.exe -> repo parent.
# Dot-source: . (Join-Path $PSScriptRoot 'San14Paths.ps1'); $game=Get-San14Game (Split-Path -Parent $PSScriptRoot)
function Get-San14Game([string]$Repo) {
    if($env:SAN14_GAME){return $env:SAN14_GAME}
    $dev=Split-Path -Parent $Repo
    $file=Join-Path $dev 'game_root.txt'
    if(Test-Path -LiteralPath $file -PathType Leaf) {
        foreach($line in [IO.File]::ReadAllLines($file)){ $t=$line.Trim([char]0xFEFF,' ',"`t"); if($t){return $t} }
    }
    $q=Split-Path -Parent $Repo
    while($q) { if(Test-Path -LiteralPath (Join-Path $q 'SAN14CE_KO.exe') -PathType Leaf){return $q}; $q=Split-Path -Parent $q }
    return $dev
}
