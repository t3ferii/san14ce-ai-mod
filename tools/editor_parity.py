"""Did a redesign of the scenario editor lose something? Compares what the press check could do before with what it can do now (edui1227).
Usage: python -X utf8 tools/editor_parity.py --keep <ui.inl of the version before> <its presses*.tsv ...>   writes tests/scenario_editor_before.json
       python -X utf8 tools/editor_parity.py <presses*.tsv ...>                                               compares; exit 1 = something is gone
Three lists: `did` = a thing and what the file gets, `press` = every button and list by its name, `field` = every number and text that can be typed.
What stands elsewhere now goes to MOVED: what does it now (it must be in the new lists) and where. A name nobody wrote down here is a miss."""
import json, re, sys, glob, pathlib
import editor_press_table as t

KEPT = t.ROOT / 'tests/scenario_editor_before.json'
MOVED = {
    '— · areafield': ('영역 · areafield', '이름 옆 숫자가 이제 어느 땅의 것인지 말한다'),
    '— · personnew': ('무장 · personnew', '새 무장 만들기 화면이 본뜰 무장을 말한다'),
    'HAct ActChips': ('HAct ActNumsOff', '이름 옆 숫자: 끄기 · 금·군량·병사 · 산출·인구'),
    'HAct ActFacesNext': ('HAct ActCardFace', '아래 무장 줄은 두 줄이고 금색 막대·휠·끌기로 넘긴다'),
    'HAct ActFind': ('text 0xb', '위의 「무엇이든 찾기」 칸(Ctrl+F)'),
    'HAct ActFormNew': ('HAct ActFormStart', '새 진형 만들기: 바탕 진형을 고르고 이름부터 적는다'),
    'HAct ActFormReach': ('HAct ActFormReachTo0', '사거리 단추 넷'),
    'HAct ActLandForces': ('HAct ActFormGiveForce', '진형 화면의 「세력에게」'),
    'HAct ActLandTraits': ('HAct ActFormGiveTrait', '진형 화면의 「개성에게」'),
    'HAct ActShipForces': ('HAct ActFormGiveForce', '진형 화면의 「세력에게」'),
    'HAct ActShipRapid0': ('HAct ActFormRapid', '고른 배의 격류 줄'),
    'HAct ActShipRapid0+': ('HAct ActFormRapid', '고른 배의 격류 줄'),
    'HAct ActShipRapidLast': ('HAct ActFormRapid', '고른 배의 격류 줄'),
    'HAct ActShipReach0': ('HAct ActFormReachTo0', '고른 배의 사거리 줄'),
    'HAct ActShipReach0+': ('HAct ActFormReachTo0', '고른 배의 사거리 줄'),
    'HAct ActShipReachLast': ('HAct ActFormReachTo0', '고른 배의 사거리 줄'),
    'HAct ActIdFace': ('HAct ActCardFace', '얼굴·목소리·집안을 한 화면에 모음'),
    'HAct ActIdVoice': ('HAct ActVoiceList', '얼굴·목소리·집안을 한 화면에 모음'),
    'HAct ActItemPick': ('HAct ActGiveItem', '무장 카드의 명품 줄'),
    'HBack': ('HAct ActGoBack', '돌아갈 곳의 이름이 적힌 단추'),
    'HRow LBaseAreas': ('HAct ActPlateOpen', '성 카드의 마을·항구 줄: 이름은 그 자리에서, 숫자는 「열기」'),
    'number 0x700': ('HRow LPolicyPick', '정책의 단계는 목록에서 고른다'),
}


def lists(paths):
    did, press, field = set(), set(), set()
    for c in t.rows(paths):
        i, arg = int(c[2]), int(c[3], 16)
        name = t.HOT.get(i, str(i))
        about = t.THING.get(t.ABOUT.get(int(c[4].split(':')[0]), ''), '?')
        for op in re.sub(r'x\d+', '', c[6]).split(','):
            if op.strip():
                did.add(f'{about} · {op.strip()}')
        if name in ('HMinus', 'HPlus') or (name == 'HName' and arg >> 24):
            field.add(f'number {arg & 0xFFFFFF:#x}')
        elif name == 'HName':
            field.add(f'text {arg >> 8:#x}')
        elif name == 'HChip':
            field.add(f'chip {arg & 0xFF:#x}')
        elif name in ('HNumCell', 'HCell'):
            field.add(f'cell {arg & 0xFF:#x}')
        elif name == 'HAct':
            press.add(re.sub(r'\+\d+$', '+', t.spot(i, arg)))
        elif name in ('HRow', 'HCycle'):
            press.add(t.spot(i, arg))
        else:
            press.add(name)
    return {'did': sorted(did), 'press': sorted(press), 'field': sorted(field)}


def main():
    if sys.argv[1] == '--keep':
        t.UI = pathlib.Path(sys.argv[2]).read_text(encoding='utf-8')
        t.HOT, t.ACT, t.LIST, t.ABOUT = t.enum('enum Hot:unsigned'), t.enum('enum Act:unsigned'), t.enum('enum ListId'), t.enum('enum AboutKind')
        now = lists(sorted(p for a in sys.argv[3:] for p in glob.glob(a)))
        KEPT.write_text(json.dumps(now, ensure_ascii=False, indent=0) + '\n', encoding='utf-8', newline='\n')
        print({k: len(v) for k, v in now.items()})
        return 0
    paths = sorted(p for a in sys.argv[1:] for p in glob.glob(a))
    now, was, gone = lists(paths), json.loads(KEPT.read_text(encoding='utf-8')), 0
    for k, v in was.items():
        for x in v:
            if x in now[k]:
                continue
            if x in MOVED and any(MOVED[x][0] in l for l in now.values()):
                print('moved', x, '->', *MOVED[x])
            else:
                gone += 1
                print('GONE', k, x)
        print(k, len(v), 'before,', len(now[k]), 'now')
    print('editor_parity', 'failed' if gone else 'passed', gone)
    return 1 if gone else 0


if __name__ == '__main__':
    sys.exit(main())
