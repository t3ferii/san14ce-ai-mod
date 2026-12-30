"""자료실에 올릴 파일과 목록을 만든다(ships1226-30, docs/LIBRARY.md, 올리는 순서는 docs/PUBLISH.md 「자료실」).

  uv run --no-project --with numpy --with pillow python -X utf8 tools/library_build.py [--mod v19.3]   바뀐 것만 새로 만들고 build/library/library.json을 쓴다
  … tools/library_build.py --check       목록의 파일을 실제 자료실에서 모두 받아 크기와 SHA-256을 견준다(모드 ZIP을 공개하기 전에 반드시)
  … tools/library_build.py --published   올린 뒤: 원장에 올렸다고 적고 파일을 dist/library에 보관한다

원장 development/library.json(글자만, 저장소에 넣음)이 무엇을 어떤 이름으로 올렸는지 안다. 올린 파일은 갈아 끼우지 않는다: 내용이 바뀌면 이름의 번호가 하나 오르고,
지난 값은 older에 남는다(설치 관리자가 「새 판」을 알아보는 값). 그림이 든 목록과 파일은 build/library에만 둔다."""
import argparse
import base64
import concurrent.futures
import hashlib
import io
import json
import re
import shutil
import sys
import urllib.request
import zipfile
from pathlib import Path

P = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(P / 'tools'))
import scenario_packs as packs

LEDGER, OUT, KEEP = P / 'development/library.json', P / 'build/library', packs.DEV / 'AI_TacticsMod/dist/library'
URL = 'https://github.com/t3ferii/san14ce-ai-mod/releases/download/SAN14_LIBRARY/'
ORDER = ['chuhan', 'america', 'hannibal', 'goguryeo', 'imjin2', 'imjin', 'samguk', 'hefei215', 'hebei202', 'hebei199', 'guandu2', 'guandu', 'chibi', 'yiling', 'luoyang', 'qishan', 'wuzhang', 'liao238', 'liao246', 'europe']   # 여기에 없는 새 것은 맨 앞
ART = {'ccz_sprites': ('조조전 부대 그림', ['ccz_units.bin', 'ccz_catalog.bin']), 'band_portraits': ('의용병 무리 초상화', ['band_portraits.bin'])}


def sha(data):
    return hashlib.sha256(data).hexdigest()


def save(path, d, **more):
    path.write_text(json.dumps(d, ensure_ascii=False, **more) + '\n', encoding='utf-8', newline='\n')


def words():   # {제목: (나오는 사람, 설명)} from the scenario's own introduction
    text = (P / 'tools/map_mock/battle_people.js').read_text(encoding='utf-8')
    out = {}
    for part in text.split('title:"')[1:]:
        star, intro = re.search(r'star:\[([^\]]*)\]', part), re.search(r'intro:"([^"]+)"', part)
        if star and intro:
            names = [re.sub(r'=.*', '', s).replace('도요토미히데요시', '도요토미 히데요시') for s in re.findall(r'"([^"]+)"', star[1])]
            out[part[:part.index('"')]] = (' · '.join(names), intro[1])
    return out


def picture(ident):
    from PIL import Image
    im = Image.open(packs.DEV / '지도_시안' / f'{ident}_배치.png').convert('RGB')
    im.thumbnail((320, 320), Image.LANCZOS)
    to = io.BytesIO()
    im.save(to, 'JPEG', quality=84, optimize=True)
    return base64.b64encode(to.getvalue()).decode()


def zipped(*files):   # the same bytes every time; (name, data): the scenario, then its pictures when it has any
    to = io.BytesIO()
    with zipfile.ZipFile(to, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as z:
        for name, data in files:
            info = zipfile.ZipInfo(name, (2026, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, data, compresslevel=9)
    return to.getvalue()


def numbers(version):   # 'v19.2' -> (19, 2)
    return tuple(int(n) for n in re.findall(r'\d+', version))


def past(title):   # the values of the public ZIPs that carried the battles (v19 ~ v19.2)
    out = []
    for version in ('v19', 'v19.1', 'v19.1.1', 'v19.2'):
        with zipfile.ZipFile(packs.DEV / f'AI_TacticsMod/dist/SAN14_AI_{version}_integrated.zip') as z:
            rows = z.read('AI_TacticsMod/assets/scenarios/battles/list.txt').decode('utf-8').splitlines()[1:]
        out += [r[:16] for r in rows if r[17:] == title + '.s14scn' and r[:16] not in out]
    return out


def put(row, ident, ext, data):
    """The file of a changed thing. A name that was served never gets other bytes."""
    if row.get('published') or 'file' not in row:
        row.update(n=row.get('n', 0) + 1, published=False)
        row['file'] = f"{ident}_{row['n']}.{ext}"
    row.update(bytes=len(data), sha256=sha(data))
    (OUT / row['file']).write_bytes(data)
    print(f"{row['file']}: {len(data):,}바이트")


def stands(row):   # what the ledger names is there (or was served already)
    f = OUT / row['file'] if 'file' in row else None
    return f is not None and (row.get('published') or (f.exists() and sha(f.read_bytes()) == row['sha256']))


def packed(ident):
    import library_pack
    data = [(P / 'assets/ccz' / f).read_bytes() for f in ART[ident][1]]
    return library_pack.portraits(*data) if ident == 'band_portraits' else (library_pack.sprites(*data), '')


def build(mod):
    from check_secrets import RX
    OUT.mkdir(parents=True, exist_ok=True)
    ledger = json.loads(LEDGER.read_text(encoding='utf-8')) if LEDGER.exists() else {'schema': 1, 'assets': {}, 'scenarios': {}}
    todo = {}
    for ident, (name, files) in ART.items():
        makes = [sha((P / 'assets/ccz' / f).read_bytes()) for f in files]
        row = ledger['assets'].setdefault(ident, {})
        if row.get('makes') != makes or not stands(row):
            todo[ident] = makes
    if todo:   # about half a minute each
        with concurrent.futures.ProcessPoolExecutor(2) as pool:
            for (ident, makes), (pack, raw) in zip(todo.items(), pool.map(packed, todo)):
                ledger['assets'][ident].update(makes=makes, raw_sha256=raw)
                put(ledger['assets'][ident], ident, 'pack', pack)
        save(LEDGER, ledger, indent=1)
    said, text = words(), {}
    for ident, title in packs.BATTLES.items():
        data = (P / f'assets/scenarios/battles/{title}.s14scn').read_bytes()
        row, value = ledger['scenarios'].setdefault(ident, {}), f'{packs.check(data):016x}'
        head = data[:200000].decode('utf-8', 'replace')
        assert not any(rx.search(line) for line in data.split(b'\n') for rx in RX.values()), title + ': 비밀 값처럼 보이는 글자(tools/scenario_packs.py --tidy)'
        assert f'name {title}' in head, title
        older = row.get('older') or []
        if row.get('published') and row.get('check') not in (None, value):
            older = [row['check']] + older
        # 공개판이 넣어 준 값은 늘 모두 든다: 올리기 전에 파일이 한 번 더 바뀌었을 때 v19.2의 값이 빠져, 그 사용자에게 「새 판」이 안 보일 뻔했다(ships1226-32)
        older = [c for c in dict.fromkeys(older + past(title)) if c != value]
        if row.get('check') != value or not stands(row):
            if row.get('check') != value:
                row['mod'] = mod
            row.update(title=title, check=value)
            art = P / f'assets/scenarios/battles/{title}.s14art'   # audit1226-2: the installers up to v19.2 take a ZIP with one file only
            assert not art.exists() or numbers(row['mod']) > numbers('v19.2'), f'{title}: 그림 파일이 있는 시나리오는 v19.2 뒤의 판부터 받을 수 있습니다(--mod)'
            files = [(title + '.s14scn', data), *([(art.name, art.read_bytes())] if art.exists() else [])]
            pack = zipped(*files)   # Library.SceneMost of the installer: a bigger one would not be shown to anybody (cast1228-7)
            assert max(len(pack), *(len(d) + 1 for _, d in files)) < 512 << 20, f'{title}: 시나리오 파일은 512 MB보다 작아야 합니다'
            put(row, ident, 'zip', pack)
        row['older'] = older
        text[ident] = said[title]
    save(LEDGER, ledger, indent=1)
    for row in (*ledger['assets'].values(), *ledger['scenarios'].values()):   # served from another folder: the kept copy is enough for the checks
        if not (OUT / row['file']).exists():
            shutil.copyfile(KEEP / row['file'], OUT / row['file'])
    shown = {'schema': 1,
             'assets': [{'id': i, 'name': ART[i][0], **{k: r[k] for k in ('file', 'bytes', 'sha256', 'raw_sha256', 'makes')}} for i, r in ledger['assets'].items()],
             'scenarios': [{'id': i, 'title': r['title'], 'people': text[i][0], 'text': text[i][1], **{k: r[k] for k in ('file', 'bytes', 'sha256', 'check', 'older', 'mod')}, 'picture': picture(i)}
                           for i, r in sorted(ledger['scenarios'].items(), key=lambda x: ORDER.index(x[0]) if x[0] in ORDER else -1)]}
    save(OUT / 'library.json', shown, separators=(',', ':'))
    new = [r['file'] for r in (*ledger['assets'].values(), *ledger['scenarios'].values()) if not r['published']]
    print(f"library.json: {(OUT / 'library.json').stat().st_size:,}바이트, 시나리오 {len(shown['scenarios'])}개. 아직 올리지 않은 파일 {len(new)}개" + (': ' + ', '.join(new) if new else ''))


def fits(scenarios=True):
    """The list that goes into a package names what is in assets now (for the release and install tools; no numpy needed)."""
    ledger, shown = json.loads(LEDGER.read_text(encoding='utf-8')), json.loads((OUT / 'library.json').read_text(encoding='utf-8'))
    again = ': tools/library_build.py를 먼저 돌리세요'
    for ident, (name, files) in ART.items():
        assert ledger['assets'][ident]['makes'] == [sha((P / 'assets/ccz' / f).read_bytes()) for f in files], name + again
    if scenarios:
        for ident, title in packs.BATTLES.items():
            row = ledger['scenarios'][ident]
            assert row['check'] == f"{packs.check((P / f'assets/scenarios/battles/{title}.s14scn').read_bytes()):016x}", title + again
            assert set(past(title)) <= {row['check'], *row['older']}, title + ': 공개판이 준 값이 older에 없습니다' + again
    for part in ('assets', 'scenarios'):
        assert {r['id']: (r['sha256'], r.get('older')) for r in shown[part]} == {i: (r['sha256'], r.get('older')) for i, r in ledger[part].items()}, 'library.json' + again
    return OUT / 'library.json'


def served(name):
    with urllib.request.urlopen(urllib.request.Request(URL + name, headers={'User-Agent': 'SAN14-AI-Installer'}), timeout=60) as r:
        return r.read()


def check():
    shown = json.loads((OUT / 'library.json').read_text(encoding='utf-8'))
    assert json.loads(served('library.json')) == shown, '자료실의 library.json이 build/library/library.json과 다릅니다'
    for row in shown['assets'] + shown['scenarios']:
        data = served(row['file'])
        assert (len(data), sha(data)) == (row['bytes'], row['sha256']), row['file'] + ': 올린 파일이 목록과 다릅니다'
    print(f"자료실 확인: 파일 {len(shown['assets'] + shown['scenarios'])}개가 모두 목록과 같음")


def published():
    ledger = json.loads(LEDGER.read_text(encoding='utf-8'))
    KEEP.mkdir(parents=True, exist_ok=True)
    for row in (*ledger['assets'].values(), *ledger['scenarios'].values()):
        if (OUT / row['file']).exists():
            assert sha((OUT / row['file']).read_bytes()) == row['sha256']
            shutil.copyfile(OUT / row['file'], KEEP / row['file'])
        row['published'] = True
    shutil.copyfile(OUT / 'library.json', KEEP / 'library.json')
    save(LEDGER, ledger, indent=1)


if __name__ == '__main__':
    a = argparse.ArgumentParser()
    a.add_argument('--mod', default='v19.2', help='새로 만들거나 바뀐 시나리오가 필요로 하는 모드 판')
    a.add_argument('--check', action='store_true')
    a.add_argument('--published', action='store_true')
    o = a.parse_args()
    check() if o.check else published() if o.published else build(o.mod)
