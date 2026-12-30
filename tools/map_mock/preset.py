"""배율맵 프리셋 하나를 처음부터 끝까지 만든다(map1224-3). 정의는 algo.js의 BATTLES(땅·성)와 battle_people.js(세력·무장·병력·바탕 번호), battle_provinces.js(지방·지역이점) 같은 표에만 적는다.

  uv run --no-project --with pillow --with numpy --with scipy python -X utf8 tools/map_mock/preset.py <전장 id> [--plan] [--world world.json] [--install]

바탕 자료 뽑기 → 땅과 작업 줄 → 성 배치 규칙 → 원작 엔진에 적용해 거절·이웃·소속 대조 → 둘레 그림 → 미리보기 → C:\\SAN14Dev\\지도_시안 에 두기.
--plan = 배치와 미리보기만(몇 초). --install = 게임의 시나리오 폴더에도 넣는다. 그 파일이 이 도구가 마지막에 넣은 것과 다르면(사용자가 고친 것) 넣지 않는다.
둘레 그림 = 지도_시안\\나노바나나\\둘레_<id>.webp|png. 없으면 밑그림_<id>.png를 만들어 두고 땅 자료로 그린 둘레를 쓴다."""
import hashlib, json, os, re, shutil, subprocess, sys, time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPO, DEV = HERE.parents[1], HERE.parents[2]
if not (DEV / 'game_root.txt').exists():
    DEV = Path('C:/SAN14Dev')
BOARD, HEADLESS = Path(os.environ.get('S14_BOARD') or DEV / '지도_시안'), DEV / 'San14Headless'   # S14_BOARD = 시험 삼아 만들 때의 다른 결과 폴더
GAME = Path((DEV / 'game_root.txt').read_text(encoding='utf-8-sig').strip())


def bash():
    for p in ('C:/Program Files/Git/bin/bash.exe', 'C:/Program Files/Git/usr/bin/bash.exe'):
        if Path(p).exists():
            return p
    raise SystemExit('Git Bash를 찾지 못했습니다')


def run(name, cmd, env=None, quiet=False):
    t = time.time()
    r = subprocess.run([str(c) for c in cmd], cwd=REPO, env={**os.environ, **(env or {})}, capture_output=True, text=True, encoding='utf-8', errors='replace')
    if r.returncode:
        raise SystemExit(f'[실패] {name}\n' + '\n'.join(l[:300] for l in (r.stdout + r.stderr).splitlines() if re.search('error|warning|오류|틀림|Error', l))[:2000] + '\n' + (r.stdout + r.stderr)[-1500:])
    print(f'[{name}] {time.time() - t:.1f}초')
    if not quiet:
        for line in r.stdout.strip().splitlines():
            print('  ' + line[:1200])
    return r.stdout


def digest(p):
    return hashlib.sha256(Path(p).read_bytes()).hexdigest()


def keep_world(world):
    """땅 자료(world.json)를 바뀔 때마다 옆의 자동보관 폴더에 남긴다. 최신 다섯 개(2026-12-29 다른 도구가 결과 파일로 덮은 사고). 땅이 줄었으면 멈춘다"""
    raw, box = world.read_bytes(), world.parent / '자동보관'
    lands = {k for k, v in json.loads(raw).items() if isinstance(v, dict) and 't' in v}
    old = sorted(box.glob('world_*.json')) if box.exists() else []
    if not lands:
        raise SystemExit(f'{world}은 땅 자료가 아닙니다. 온전한 사본: {old[-1] if old else "없음"}')
    if old:
        last = old[-1].read_bytes()
        if last == raw:
            return
        lost = {k for k, v in json.loads(last).items() if isinstance(v, dict) and 't' in v} - lands
        if lost:
            raise SystemExit(f'{world}에서 땅이 사라졌습니다: {" ".join(sorted(lost))}. 온전한 사본: {old[-1]}')
    box.mkdir(exist_ok=True)
    new = box / f'world_{time.strftime("%Y%m%d_%H%M%S")}.json'
    new.with_suffix('.part').write_bytes(raw)
    new.with_suffix('.part').replace(new)
    for p in old[:-4]:
        p.unlink()


def main(a):
    flags, world = {x for x in a if x in ('--plan', '--install')}, BOARD / '자료' / 'world.json'
    if '--world' in a:
        world = Path(a[a.index('--world') + 1])
    keep_world(world)
    ident, py = a[0], [sys.executable, '-X', 'utf8']
    d = json.loads(subprocess.run(['node', '-e', "const p=require(process.argv[1])[process.argv[2]]||{};console.log(JSON.stringify({base:p.base,title:p.title}))",
                                   str(HERE / 'battle_people.js'), ident], capture_output=True, text=True, encoding='utf-8', check=True).stdout)
    out = REPO / 'build' / 'development' / 'presets' / ident
    out.mkdir(parents=True, exist_ok=True)
    plan, view = out / 'plan.json', BOARD / f'{ident}_배치.png'
    run('배치', ['node', HERE / 'preset_plan.js', world, ident, plan])
    run('배치 그림', py + [HERE / 'preset_view.py', plan, view], quiet=True)
    print('  ', view)
    if '--plan' in flags:
        return
    if not d.get('base'):
        raise SystemExit(f'battle_people.js에 {ident}의 base·title·intro·세력·무장을 적으세요')
    base, scn = out / 'base.json', out / f'{ident}.s14scn'
    run('바탕 자료', py + [HERE / 'base_scenario.py', d['base'], base], quiet=True)
    served = out.parent / 'served.json'
    if not served.exists():
        run('원작의 소속 세기', py + [HERE / 'served.py', served], quiet=True)
    run('땅과 작업 줄', [bash(), 'tools/map_mock/battle_build.sh', ident, base.as_posix(), out.as_posix()], {'WORLD': world.as_posix()})
    run('세력 견주기', ['node', HERE / 'battle_roll.js', ident, scn])
    names = [ident] + (['한반도'] if ident == 'imjin' else [])   # 임진왜란의 옛 그림
    pic = next((p for n in names for e in ('.png', '.webp', '.jpg') if (p := BOARD / '나노바나나' / f'둘레_{n}{e}').exists()), None)

    def engine():
        tables = out / 'tables.txt'
        tables.unlink(missing_ok=True)
        said = run('원작 엔진에 적용', [bash(), (HEADLESS / 'tools_editor/static_check.sh').as_posix(), f"{d['base']:02d}", scn.as_posix()],
                   {'S': out.as_posix(), 'S14H_EDIT_TABLES': str(tables), 'N': '400', 'PYTHONUTF8': '1', 'EXE': os.environ.get('S14H_EXE') or max((HEADLESS / 'engine' / 'build').glob('s14h*.exe'), key=lambda p: p.stat().st_mtime).name})
        if not tables.exists():
            raise SystemExit('엔진이 표를 쓰지 않았습니다')
        if '새로 틀린 것 0' not in said:
            raise SystemExit('원작 자료의 정적 검사가 0이 아니거나 끝까지 나오지 않았습니다')
        run('시안과 대조', ['node', HERE / 'battle_check.js', world, ident, scn, tables])
        return said

    def picture():
        if pic:
            run('둘레 그림', py + [HERE / 'backdrop_picture.py', done, pic, BOARD / '자료' / '원작_배경.png', out / 'around.png'])
        else:
            sheet = BOARD / '나노바나나' / f'밑그림_{ident}.png'
            run('둘레 밑그림', py + [HERE / 'backdrop_sheet.py', scn, sheet], quiet=True)
            print('   둘레 그림이 없습니다. 나노바나나에', sheet, '와 가장 최근의 프롬프트_*.md를 넣고, 받은 그림을', f'둘레_{ident}.webp 로 두세요')

    done = out / f'{ident}_done.s14scn'
    shutil.copyfile(scn, done)
    with ThreadPoolExecutor(2) as pool:
        for job in [pool.submit(engine), pool.submit(picture)]:
            job.result()
    shutil.copyfile(done, BOARD / f'{ident}.s14scn')
    print('만듦:', BOARD / f'{ident}.s14scn', done.stat().st_size, '바이트')
    if '--install' in flags:
        # map1224-59: the battles come with the mod now (assets/scenarios/battles; the editor copies them into 시나리오), so a finished one goes there
        subprocess.run([sys.executable, '-X', 'utf8', str(Path(__file__).resolve().parents[1] / 'scenario_packs.py')], check=True)
        print('묶음에 넣음. 게임에는 다음 로컬 설치(editor 모듈) 때 들어갑니다')


if __name__ == '__main__':
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    main(sys.argv[1:])
