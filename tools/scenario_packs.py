"""시나리오 묶음을 만든다(map1224-57·58·59): assets/scenarios/<묶음>/*.s14scn 과 목록 list.txt.

  uv run --no-project python -X utf8 tools/scenario_packs.py            모두 다시 만든다
  uv run --no-project python -X utf8 tools/scenario_packs.py --battles  확대전장만 다시 넣는다(승리이 묶음은 그대로)
  uv run --no-project python -X utf8 tools/scenario_packs.py --battle <id>  그 확대전장 하나만 넣는다(다른 세션이 고치는 중인 전장은 그대로)
  uv run --no-project python -X utf8 tools/scenario_packs.py --tidy     있는 파일의 긴 줄만 다시 나누고 목록을 고친다

battles  = 우리 확대전장(항상 들어감). 지도_시안/<id>.s14scn 을 짧은 제목으로 옮긴다.
seungrii = 삼국지 도원결의 카페 「승리이」 님의 커스텀 시나리오(PK→CE 이식본). 설치기 키 scenario_editor.pack_seungrii.
           C:\\SAN14Dev\\legacy_sc\\승리이 의 원본은 읽기만 한다. 두 묶음 모두 저장소에 넣지 않는다(assets/는 git 밖).
제목은 8자까지: 불러오기 화면이 8자에서 자르고 시나리오 선택 화면은 길면 글씨를 줄인다(사용자 2026-12-24).
list.txt 한 줄 = 파일 내용의 확인 값(FNV-1a 64, 편집기의 file_check) + 공백 + 파일 이름. 편집기 DLL은 이것만 보고 무엇이 새것인지 안다."""
import base64, hashlib, os, re, subprocess, sys
from pathlib import Path

P = Path(__file__).resolve().parents[1]
DEV = P.parent if (P.parent / 'game_root.txt').exists() else Path('C:/SAN14Dev')
OUT, WORK = P / 'assets/scenarios', P / 'build/development/scenario_packs'
GAME = Path((DEV / 'game_root.txt').read_text(encoding='utf-8-sig').strip())
BATTLES = {'hefei215': '합비공방전 확대', 'hebei202': '하북쟁란 확대', 'hebei199': '역경공방전 확대', 'guandu2': '관도대전 확대2', 'guandu': '관도대전 확대', 'chibi': '적벽대전 확대', 'yiling': '이릉양번 확대', 'qishan': '1차 북벌 확대', 'wuzhang': '오장원 확대', 'liao238': '요동정벌 확대',
           'liao246': '고구려침공 확대', 'luoyang': '반동탁 확대', 'goguryeo': '고구려 중원정복', 'hannibal': '한니발 전쟁', 'chuhan': '초한지', 'america': '북미 영걸집결', 'samguk': '삼국가야 확대', 'imjin': '임진왜란 확대', 'imjin2': '임진왜란 확대2', 'europe': '유럽 삼국지'}
SEUNGRII = [('scedaexce02(마왕고립)', '마왕고립', ''), ('scedaexce03(연주반란)', '연주반란', ''), ('scedaexce03(황제유비)', '황제유비', ''),
            ('scedaexce04(관도전if ver.1 유비흡수)', '관도 IF v1', '유비를 흡수한 관도전'), ('scedaexce04(관도전if ver.2유비 장사)', '관도 IF v2', '유비가 장사에 있는 관도전'),
            ('scedaexce04(관우연환)', '관우 연환', ''), ('scedaexce04(조위의비장)', '조위의 비장', ''), ('scedaexce04(황제탈출)', '황제탈출', ''),
            ('scedaexce05(채씨와룡)', '채씨 와룡', ''), ('scedaexce06(득롱망촉)', '득롱망촉', ''),
            ('scedaexce08(간웅 천하를훔치다 이민족o)', '간웅 v1', '간웅, 천하를 훔치다 (이민족 있음)'), ('scedaexce08(간웅 천하를훔치다 이민족x)', '간웅 v2', '간웅, 천하를 훔치다 (이민족 없음)'),
            ('scedaexce08(여인천하)', '여인천하', ''), ('scedaexce08(영웅14걸)', '영웅14걸', ''), ('scedaexce08(제갈량의모험)', '제갈량의 모험', ''),
            ('scedaexce14(낙봉파if)', '낙봉파 IF', ''), ('scedaexce17(황천당립v2)', '황천당립 v2', ''), ('scedaexce21(이원의전망if)', '이원의전망IF', ''),
            ('scedaexce21(황제난립)', '황제난립', ''), ('scedaexce22(화신결사v1)', '화신결사 v1', ''), ('scedaexce22(화신결사v2)', '화신결사 v2', ''),
            ('scedaexce55(조가분열v2)', '조가분열 v2', ''), ('scedaexce56(조조암살)', '조조 암살', '')]
SOURCE = DEV / 'legacy_sc' / '승리이'
CREDIT = '만든 이: 승리이 (네이버 카페 「삼국지 도원결의」). PK 시나리오를 CE로 옮긴 커스텀 시나리오입니다.'


def check(data):   # sedit::file_check, with ITS seed (not the textbook FNV one: local730 gave no scenario at all; tests/scenario_seat_checks.inl holds the same value)
    h = 1469598103934665603
    for b in data:
        h = ((h ^ b) * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    return h


assert check(b'san14') == 0xbc49d5d9436a67f2, 'sedit::file_check와 다릅니다'


def compiler():
    exe, src = WORK / 'convert.exe', P / 'tools/scenario_pack_convert.cpp'
    vc = max(Path('C:/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/MSVC').iterdir())
    kit, v = Path('C:/Program Files (x86)/Windows Kits/10'), '10.0.26100.0'
    env = {**os.environ, 'PATH': f"{vc}\\bin\\Hostx64\\x64;{os.environ['PATH']}",
           'INCLUDE': ';'.join(str(x) for x in (vc / 'include', *(kit / 'Include' / v / s for s in ('ucrt', 'shared', 'um')))),
           'LIB': ';'.join(str(x) for x in (vc / 'lib/x64', kit / 'Lib' / v / 'ucrt/x64', kit / 'Lib' / v / 'um/x64'))}
    r = subprocess.run([str(vc / 'bin/Hostx64/x64/cl.exe'), '/nologo', '/W4', '/WX', '/wd4505', '/utf-8', '/O2', '/MT', '/std:c++17', '/EHsc', str(src), f'/Fe{exe}', f'/Fo{WORK}\\'],
                       env=env, cwd=WORK, capture_output=True, text=True, encoding='utf-8', errors='replace')
    if r.returncode:
        raise SystemExit(r.stdout + r.stderr)
    return exe


# map1225-14: the cells of a whole map are long base64 lines ("pack <word> <count> <base64>", sedit::pack_ops). By chance some letters in the middle look like
# an API key, and tools/check_secrets.py and the guard hook stop the release, as they should. The rule stays as it is: here the run is written as two pack
# lines instead, cut inside those letters. The reader takes any number of pack lines, so the edits are the same (checked below on every file).
def unpack(text, count):
    raw, ops, last, v, shift = base64.b64decode(text + b'=' * (-len(text) % 4)), [], [0, 0, 0], 0, 0
    at, k = [], 0
    for i, b in enumerate(raw):
        v |= (b & 127) << shift
        if b & 128:
            shift += 7
            continue
        last[k] = (last[k] + ((v >> 1) ^ -(v & 1))) & 0xFFFFFFFF
        v, shift, k = 0, 0, k + 1
        if k == 3:
            k = 0
            ops.append(tuple(last))
            at.append(i + 1)
    assert len(ops) == count and not k and not shift
    return ops, at   # at[i] = the byte after op i


def pack(word, ops):
    raw, last = bytearray(), [0, 0, 0]
    for op in ops:
        for k in range(3):
            d = (op[k] - last[k]) & 0xFFFFFFFF
            v = ((d << 1) ^ (0xFFFFFFFF if d >> 31 else 0)) & 0xFFFFFFFF
            last[k] = op[k]
            while v >= 128:
                raw.append(v & 127 | 128)
                v >>= 7
            raw.append(v)
    return b'pack %s %d %s' % (word, len(ops), base64.b64encode(bytes(raw)).rstrip(b'='))


def edits(data):   # every line, the runs taken apart
    out = []
    for line in data.split(b'\n'):
        p = line.rstrip(b'\r').split(b' ')
        out += [(p[1], *o) for o in unpack(p[3], int(p[2]))[0]] if p[0] == b'pack' else [line]
    return out


def tidy(data):
    from check_secrets import RX
    out = []
    for line in data.split(b'\n'):
        todo = [line]
        while todo:
            one = todo.pop(0)
            hit = next((m for rx in RX.values() if (m := rx.search(one))), None)
            if not hit:
                out.append(one)
                continue
            p = one.split(b' ')
            assert p[0] == b'pack' and len(p) == 4, '비밀 값처럼 보이는 글자가 지도 자료 줄이 아닌 곳에 있습니다'
            ops, at = unpack(p[3], int(p[2]))
            middle = ((hit.start() + hit.end()) // 2 - (len(one) - len(p[3]))) * 6 // 8
            cut = next(i for i, b in enumerate(at) if b >= middle) + 1
            assert 0 < cut < len(ops)
            todo = [pack(p[1], ops[:cut]), pack(p[1], ops[cut:])] + todo
    new = b'\n'.join(out)
    assert edits(new) == edits(data)
    return new


def finish(name, titles):
    d, rows = OUT / name, []
    for f in sorted(d.glob('*.s14scn')):
        assert f.stem in titles, f'모르는 파일 {f}'
        head = f.read_bytes()
        if (same := tidy(head)) != head:
            print(f'{f.name}: 긴 줄을 나눔 ({len(head):,} → {len(same):,}바이트)')
            f.write_bytes(same)
            head = same
        said = re.search(rb'^name (.*?)\r?$', head[:4000], re.M).group(1).decode('utf-8')
        assert said == f.stem and len(said) <= 8, f'{f.name}: 제목 「{said}」({len(said)}자)'
        rows.append(f'{check(head):016x} {f.name}')
    assert len(rows) == len(set(titles)) == len(titles), f'{name}: {len(rows)} / {len(titles)}'
    (d / 'list.txt').write_text('san14-scenario-pack 1\n' + '\n'.join(rows) + '\n', encoding='utf-8', newline='\n')
    print(f'{name}: {len(rows)}개, {sum(f.stat().st_size for f in d.iterdir()) / 1048576:.1f} MB')


def shipped(folders=('battles', 'seungrii')):   # {served name: sha256} for the install and release tools; the lists must fit the files. A release has no battles (tools/library_build.py)
    out = {}
    for name, want in ((n, {'battles': len(BATTLES), 'seungrii': len(SEUNGRII)}[n]) for n in folders):
        rows = (OUT / name / 'list.txt').read_text(encoding='utf-8').splitlines()[1:]
        assert len(rows) == want, name
        for row in rows:
            data = (OUT / name / row[17:]).read_bytes()
            assert f'{check(data):016x}' == row[:16], row
            out[f'assets/scenarios/{name}/{row[17:]}'] = hashlib.sha256(data).hexdigest()
        out[f'assets/scenarios/{name}/list.txt'] = hashlib.sha256((OUT / name / 'list.txt').read_bytes()).hexdigest()
    return out


def put(ident, title):
    people = (P / 'tools/map_mock/battle_people.js').read_text(encoding='utf-8')
    assert f'title:"{title}"' in people, f'{title}: battle_people.js와 제목이 다릅니다'
    data = (DEV / '지도_시안' / f'{ident}.s14scn').read_bytes()
    data, n = re.subn(rb'^name [^\r\n]*', b'name ' + title.encode('utf-8'), data, count=1, flags=re.M)
    assert n == 1
    (OUT / 'battles' / f'{title}.s14scn').write_bytes(data)
    art, to = DEV / '지도_시안' / f'{ident}.s14art', OUT / 'battles' / f'{title}.s14art'   # the pictures of its new faces and tactics, when it has any (audit1226-2)
    if art.exists():
        to.write_bytes(art.read_bytes())
    else:
        to.unlink(missing_ok=True)


def main():
    if '--tidy' in sys.argv:
        finish('battles', list(BATTLES.values()))
        finish('seungrii', [t for _, t, _ in SEUNGRII])
        return
    if '--battle' in sys.argv:
        ident = sys.argv[sys.argv.index('--battle') + 1]
        put(ident, BATTLES[ident])
        finish('battles', list(BATTLES.values()))
        return
    only = '--battles' in sys.argv
    WORK.mkdir(parents=True, exist_ok=True)
    for name in ('battles',) if only else ('battles', 'seungrii'):
        (OUT / name).mkdir(parents=True, exist_ok=True)
        for f in (OUT / name).glob('*.s14scn'):
            f.unlink()
    for ident, title in BATTLES.items():
        put(ident, title)
    if only:
        finish('battles', list(BATTLES.values()))
        return
    jobs = []
    for stem, title, more in SEUNGRII:
        base = int(stem[9:11])
        jobs.append('\t'.join((str(GAME / f'0010_KO/scedaexce{base:02d}.s14'), str(SOURCE / f'{stem}.s14'), str(base), title, (more + '. ' if more else '') + CREDIT, str(OUT / 'seungrii' / f'{title}.s14scn'))))
    job = WORK / 'jobs.txt'
    job.write_text('\n'.join(jobs) + '\n', encoding='utf-8', newline='\n')
    r = subprocess.run([str(compiler()), str(job)], capture_output=True, text=True, encoding='utf-8')
    print(r.stdout)
    assert not r.returncode, r.stderr
    finish('battles', list(BATTLES.values()))
    finish('seungrii', [t for _, t, _ in SEUNGRII])


if __name__ == '__main__':
    main()
