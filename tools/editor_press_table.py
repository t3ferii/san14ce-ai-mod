"""Names for the numbers in presses*.tsv, the table the press check of the scenario editor writes (tests/scenario_editor_press_checks.inl).
Usage: python -X utf8 tools/editor_press_table.py <presses.tsv> [filter]        every press, named
       python -X utf8 tools/editor_press_table.py --doc <presses*.tsv ...>       writes section 6 of docs/SCENARIO_EDITOR_WIRING.md
       python -X utf8 tools/editor_press_table.py -e                             prints the enums only"""
import glob, pathlib, re, sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
UI = (ROOT / 'src/scenario_editor_ui.inl').read_text(encoding='utf-8')
DOC = ROOT / 'docs/SCENARIO_EDITOR_WIRING.md'
THING = {'AbNone': '—', 'AbBase': '거점', 'AbArea': '영역', 'AbPerson': '무장', 'AbForce': '세력', 'AbTrait': '개성', 'AbTactic': '전법', 'AbTreasure': '명품',
         'AbFormation': '진형', 'AbGeo': '지역이점', 'AbPost': '관직', 'AbDiplo': '두 세력', 'AbProvince': '주', 'AbState': '게임 규칙 값',
         'AbPolicy': '정책', 'AbEffect': '정책 효과', 'AbKingdom': '국호', 'AbWay': '주의', 'AbScenic': '명승지', 'AbBook': '전법서'}
NUMBER = ('HMinus', 'HPlus', 'HName', 'HNumCell')


def enum(head):
    body = re.sub(r'//[^\n]*', '', UI[UI.index(head):])
    body = body[body.index('{') + 1:]
    body = body[:body.index('}')]
    out, n = {}, -1
    for part in body.split(','):
        part = part.strip()
        if not part or part.startswith('#'):
            continue
        name, _, value = part.partition('=')
        base, _, more = value.strip().partition('+')   # ActTribe4=ActTribe0+4
        known = {v: k for k, v in out.items()}
        n = (known[base] if base in known else int(base, 0)) + int(more or 0) if base else n + 1
        out[n] = name.strip()
    return out


HOT, ACT, LIST, ABOUT = enum('enum Hot:unsigned'), enum('enum Act:unsigned'), enum('enum ListId'), enum('enum AboutKind')


def spot(i, arg):
    name = HOT.get(i, str(i))
    if name == 'HAct':
        below = max((k for k in ACT if k <= arg), default=arg)   # one of a row of buttons: its first one and the place
        return 'HAct ' + (ACT[arg] if arg in ACT else f'{ACT.get(below, 0)}+{arg - below}')
    if name in ('HRow', 'HCycle'):
        return f'{name} {LIST.get(arg >> 16, arg >> 16)}'
    return f'{name} {arg:#x}'


def rows(paths):
    for path in paths:
        for line in open(path, encoding='utf-8', errors='replace'):
            c = line.rstrip('\n').split('\t')
            if c[0] != 'page' and len(c) >= 10:
                yield c


def family(i, arg):
    """One line of the document: the − + and typed number of a kind together, the cells of one column together."""
    name = HOT.get(i, str(i))
    if name in ('HMinus', 'HPlus') or (name == 'HName' and arg >> 24):
        return 'number', arg & 0xFFFFFF
    if name == 'HChip':
        return 'chip', arg & 0xFF
    if name in ('HNumCell', 'HCell'):
        return name, arg & 0xFF
    if name in ('HMask', 'HFormBit', 'HMeritRank', 'HMeritTroops', 'HMeritArea', 'HSelf', 'HPrinciple', 'HFact'):
        return name, arg
    return spot(i, arg), None


def ranges(numbers):
    numbers, out = sorted(numbers), []
    for n in numbers:
        if out and n == out[-1][1] + 1:
            out[-1][1] = n
        else:
            out.append([n, n])
    return ', '.join(f'{a:#x}' if a == b else f'{a:#x}~{b:#x}' for a, b in out)


def document(paths):
    table = {}
    for c in rows(paths):
        ops = re.sub(r'x\d+', '', c[6])
        if not ops and not c[8]:
            continue
        head, n = family(int(c[2]), int(c[3], 16))
        about = THING.get(ABOUT.get(int(c[4].split(':')[0]), ''), '?')
        if head in ('HNumCell', 'HCell'):
            about = '고른 무장'
        e = table.setdefault((about, ops or '(시나리오 머리)', head), [set(), set(), ''])
        if n is not None:
            e[0].add(n)
        e[1].add(c[0])
        e[2] = e[2] or c[9]
    label = {'number': '숫자칸', 'chip': '이름 옆 숫자', 'HNumCell': '표의 숫자 칸', 'HCell': '표의 칸'}
    out = ['| 대상 | 파일에 적히는 작업 | 자리 | 보인 화면 | 안내문의 예 |', '|---|---|---|---|---|']
    for (about, ops, head), (numbers, pages, message) in sorted(table.items()):
        names = sorted(pages)
        shown = ', '.join(names[:4]) + (f' 외 {len(names) - 4}' if len(names) > 4 else '')
        place = label.get(head, head) + (f' {ranges(numbers)}' if numbers else '')
        out.append(f'| {about} | {ops.replace(",", ", ")} | {place} | {shown} | {message[:80].replace("|", "/")} |')
    text = DOC.read_bytes().decode('utf-8')
    nl = '\r\n' if '\r\n' in text else '\n'
    a, b = text.index('<!-- presses:begin -->') + len('<!-- presses:begin -->'), text.index('<!-- presses:end -->')
    DOC.write_bytes((text[:a] + nl + nl.join(out) + nl + text[b:]).encode('utf-8'))
    print(len(table), 'rows')


def main():
    if sys.argv[1] == '-e':
        for k, v in (('Hot', HOT), ('Act', ACT), ('List', LIST)):
            print(k, v)
        return
    if sys.argv[1] == '--doc':
        document(sorted(p for a in sys.argv[2:] for p in glob.glob(a)))
        return
    want = sys.argv[2] if len(sys.argv) > 2 else ''
    for c in rows([sys.argv[1]]):
        a = c[4].split(':')
        text = '\t'.join([c[0], spot(int(c[2]), int(c[3], 16)), ABOUT.get(int(a[0]), a[0]) + ' ' + a[1]] + c[5:])
        if want in text:
            print(text)


if __name__ == '__main__':
    main()
