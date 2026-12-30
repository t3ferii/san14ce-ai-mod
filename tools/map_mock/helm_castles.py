"""조타 성 점검(audit1226-24): 시나리오 파일의 지도에서 모드가 어느 성에 조타 배를 맡기는지, 강 건너편 항구가 있는지 보인다.
uv run --no-project python -X utf8 tools/map_mock/helm_castles.py [시나리오.s14scn …]   (비우면 게임 폴더의 확대전장 모두와 원작 지도)
--table: 원작 지도의 표 src/river_castles_table.inl을 다시 만든다(게임 판이 바뀌었을 때만). 원작 지도는 읽기만 한다."""
import os, subprocess, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
REPO = HERE.parents[1]
OUT = REPO / 'build/development/helm_castles'
VC = r'C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231'
SDK = r'C:\Program Files (x86)\Windows Kits\10'
VER = '10.0.26100.0'
def base():
    """바탕.txt: 칸마다 「지형 지역」, 지역마다 「성 가운데칸 이름」"""
    to = OUT / 'base.txt'
    if not to.exists():
        sys.path.insert(0, 'C:/SAN14Dev/San14Library')
        import origlib
        m, fx = origlib.load_map(), origlib.load_fixdata()
        rows = [f'{int(m.terrain(h))} {int(m.area(h))}' for h in range(48400)]
        area = fx['area']
        rows.append(str(len(area)))
        rows += [f"{a.get('base') or 0} {a.get('center_cell', 48400) if a.get('base') else 48400} {str(a.get('name') or '-').replace(' ', '_') or '-'}" for a in area]
        to.write_text('\n'.join(rows) + '\n', encoding='utf-8')
    return to
def exe(name, *define):
    to = OUT / f'{name}.exe'
    deps = [HERE / 'helm_castles.cpp', REPO / 'src/river_castles.h', REPO / 'src/river_castles_table.inl', REPO / 'src/scenario_editor_model.h']
    if to.exists() and all(d.stat().st_mtime < to.stat().st_mtime for d in deps): return to
    env = {**os.environ, 'PATH': rf'{VC}\bin\Hostx64\x64;' + os.environ['PATH'], 'INCLUDE': rf'{VC}\include;{SDK}\Include\{VER}\ucrt;{SDK}\Include\{VER}\shared;{SDK}\Include\{VER}\um',
           'LIB': rf'{VC}\lib\x64;{SDK}\Lib\{VER}\ucrt\x64;{SDK}\Lib\{VER}\um\x64'}
    r = subprocess.run([VC + r'\bin\Hostx64\x64\cl.exe', '/nologo', '/utf-8', '/O2', '/MT', '/std:c++17', '/EHsc', *define, str(HERE / 'helm_castles.cpp'), f'/Fe{to}', f'/Fo{OUT / name}.obj', '/link', 'kernel32.lib', 'user32.lib', 'advapi32.lib', 'bcrypt.lib'],
                       env=env, cwd=OUT, capture_output=True)
    if r.returncode: sys.exit(r.stdout.decode('cp949', 'replace')[-3000:])
    return to
def main(args):
    OUT.mkdir(parents=True, exist_ok=True)
    if '--table' in args:
        r = subprocess.run([str(exe('table', '/DHELM_TABLE_MAKE')), str(base())], capture_output=True, text=True, encoding='utf-8')
        if r.returncode or r.stdout.count('\n') != 7: sys.exit('표를 못 만듦: ' + r.stdout)
        (REPO / 'src/river_castles_table.inl').write_text('// tools/map_mock/helm_castles.py --table: {성, 원작 자리, {방향마다 15칸 안의 큰 물 칸 수}} (river_castles.h Home). 손으로 고치지 않는다\n' + r.stdout, encoding='utf-8', newline='\n')
        print(r.stdout, end=''); return
    files = args
    if not files:
        sys.path.insert(0, str(REPO / 'tools'))
        import san14_paths
        root = Path(san14_paths.game_root()) / 'AI_TacticsMod/시나리오'
        files = [str(p) for p in sorted(root.glob('*.s14scn')) if '확대' in p.name or '유럽' in p.name]
        print(subprocess.run([str(exe('check')), str(base())], capture_output=True, text=True, encoding='utf-8').stdout, end='')
    for f in files:   # 하나씩: 하나가 틀려도 나머지를 본다
        r = subprocess.run([str(exe('check')), str(base()), f], capture_output=True, text=True, encoding='utf-8')
        print(r.stdout, end='')
        if r.returncode: print(f'  실패 {r.returncode}')
if __name__ == '__main__': main(sys.argv[1:])
