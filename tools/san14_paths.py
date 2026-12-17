"""Dev folder vs game folder (user 2026-12-11 layout-sep: 「원본게임 폴더 / AI모드 폴더 이렇게 구분하자」).

The dev tree (git checkouts, worktrees, San14Library, references) lives outside the game, e.g. C:\\SAN14Dev\\AI_TacticsMod.
Siblings of the repo (San14Library, other worktrees, the dev main checkout) stay at REPO.parent.
Only the game itself (SAN14CE_KO.exe, 0000..0010 data, logs, the installed AI_TacticsMod runtime folder) comes from GAME:
    env SAN14_GAME -> <REPO.parent>/game_root.txt (first non-empty line) -> nearest ancestor holding SAN14CE_KO.exe
    -> REPO.parent (the old layout, where the repo sat inside the game folder).
RUNTIME = GAME/AI_TacticsMod, the folder the release package installs (기능설정.ini, backup, build/input_package, 관리.ps1).
In the old layout RUNTIME is the main checkout itself, so nothing changes there.
"""
from pathlib import Path
import os

REPO = Path(__file__).resolve().parents[1]
DEV = REPO.parent


def game_root():
    e = os.environ.get('SAN14_GAME')
    if e:
        return Path(e)
    f = DEV / 'game_root.txt'
    if f.is_file():
        for line in f.read_text(encoding='utf-8-sig').splitlines():
            if line.strip():
                return Path(line.strip())
    for q in REPO.parents:
        if (q / 'SAN14CE_KO.exe').is_file():
            return q
    return DEV


GAME = game_root()
RUNTIME = GAME / 'AI_TacticsMod'
