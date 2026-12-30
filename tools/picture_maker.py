"""그림 한 장으로 신무장 얼굴(대·중·소) 또는 전법 컷인을 만든다(audit1226-11). 이 PC에서 쓰는 도구이고 배포본에는 넣지 않는다.
uv run --no-project python -X utf8 tools/picture_maker.py face <그림> [--frame 가운데x,가운데y,높이] [--key] [--try]
uv run --no-project python -X utf8 tools/picture_maker.py cut <그림> [--key] [--try]
uv run --no-project python -X utf8 tools/picture_maker.py dir <폴더> [--key] [--try]     폴더 안의 그림마다 얼굴을 만든다
--key: 한 가지 색 배경을 지운다. --try: 게임 폴더에 쓰지 않고 미리 보기만 만든다.
만든 파일은 게임 폴더 AI_TacticsMod/data/scenario_editor/made에 들어간다. 시나리오 편집기의 얼굴 고르기에 「추가 그림」으로 나온다.
미리 보기는 build/picture_maker/<그림 이름>.png: 왼쪽부터 대(무장 정보), 중(대화), 소(목록)."""
import os, subprocess, sys
from pathlib import Path
REPO = Path(__file__).resolve().parents[1]
OUT = REPO / 'build/picture_maker'
VC = r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231'
SDK = r'C:\Program Files (x86)\Windows Kits\10'
VER = '10.0.26100.0'
KINDS = {'.png', '.jpg', '.jpeg', '.bmp', '.webp', '.gif', '.tif', '.tiff'}
def exe():
    to = OUT / 'bin/picture_maker.exe'
    to.parent.mkdir(parents=True, exist_ok=True)
    deps = [REPO / 'tools/picture_maker.cpp'] + [REPO / 'src' / n for n in ('scenario_editor_face_art.h', 'scenario_editor_art.h', 'scenario_share.h', 'scenario_editor_model.h', 'advisor_face_files.h')]
    if to.exists() and all(d.stat().st_mtime < to.stat().st_mtime for d in deps):
        return to
    env = {**os.environ, 'PATH': rf'{VC}\bin\Hostx64\x64;' + os.environ['PATH'],
           'INCLUDE': rf'{VC}\include;{SDK}\Include\{VER}\ucrt;{SDK}\Include\{VER}\shared;{SDK}\Include\{VER}\um',
           'LIB': rf'{VC}\lib\x64;{SDK}\Lib\{VER}\ucrt\x64;{SDK}\Lib\{VER}\um\x64'}
    r = subprocess.run([VC + r'\bin\Hostx64\x64\cl.exe', '/nologo', '/utf-8', '/W4', '/WX', '/wd4505', '/O2', '/MT', '/bigobj', '/std:c++17', '/EHsc', str(REPO / 'tools/picture_maker.cpp'),
                        f'/Fe{to}', f'/Fo{to.parent / "picture_maker.obj"}', '/link', 'kernel32.lib', 'user32.lib', 'gdi32.lib', 'shell32.lib'], env=env, cwd=to.parent, capture_output=True)
    if r.returncode:
        sys.exit('\n'.join([x for x in r.stdout.decode('cp949', 'replace').splitlines() if 'error' in x or 'warning' in x][:8]))
    return to
def made(trying):
    if trying:
        to = OUT / 'made'
    else:
        sys.path.insert(0, str(REPO / 'tools'))
        import san14_paths
        to = Path(san14_paths.game_root()) / 'AI_TacticsMod/data/scenario_editor/made'
    to.mkdir(parents=True, exist_ok=True)
    return to
def main(args):
    if len(args) < 2 or args[0] not in ('face', 'cut', 'dir'):
        sys.exit(__doc__)
    kind, at, more = args[0], Path(args[1]).resolve(), args[2:]
    trying = '--try' in more
    more = [a for a in more if a != '--try']
    files = sorted(p for p in at.iterdir() if p.suffix.lower() in KINDS) if kind == 'dir' else [at]
    if not files or not all(p.is_file() for p in files):
        sys.exit('그림 파일이 없습니다.')
    tool, folder, bad = exe(), made(trying), 0
    for p in files:   # 하나가 틀려도 나머지는 만든다
        see = OUT / f'{p.stem}.png'
        r = subprocess.run([str(tool), 'cut' if kind == 'cut' else 'face', str(p), str(folder), str(see), *more], capture_output=True)
        text = r.stdout.decode('utf-8', 'replace').strip()
        bad += r.returncode != 0
        print(f'{p.name}: ' + (text.replace('\n', ' | ') + f'\n  미리 보기 {see}' if r.returncode == 0 else '실패. ' + text))
    print(f'{len(files) - bad}장을 만들었습니다. 넣은 곳: {folder}')
    if not trying and bad < len(files):
        print('게임이 켜져 있으면 게임을 다시 켠 뒤, 시나리오 편집기의 무장 → 얼굴 목록에서 고르세요.')
    return 1 if bad else 0
if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
