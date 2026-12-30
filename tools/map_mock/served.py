"""원작 시나리오 40개에서 무장마다 어느 혈통의 군주를 몇 번 섬겼는지 센다(map1224-77): 전장 프리셋이 모자란 무장을 채울 때의 자.

  uv run --no-project python -X utf8 tools/map_mock/served.py <결과.json>

결과 = {무장 번호: {"c": {군주 혈통: 횟수}, "l": 군주였던 횟수}}. 원작 파일은 읽기만 한다."""
import json, sys
from collections import defaultdict
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parents[3] / 'San14Library'))
from origlib import scenario

out = defaultdict(lambda: {'c': defaultdict(int), 'l': 0})
for n in scenario.scenario_ids():
    if n >= 100:
        continue
    s = scenario.Scenario(n)
    if s.year > 249 or s.category == 0:   # 영웅집결 같은 가상 시나리오는 세지 않는다
        continue
    corps, people = s.table('corps'), s.generals()
    force = lambda g: corps[g['force']]['force'] if g['force'] else 0
    lord = {force(g): g['clan'] for g in people if g['status'] == 1}
    for g in people:
        if 1 <= g['status'] <= 4 and force(g) in lord and g['id'] <= 2000:
            out[g['id']]['c'][lord[force(g)]] += 1
            out[g['id']]['l'] += g['status'] == 1
json.dump(out, open(sys.argv[1], 'w', encoding='utf-8'))
print('무장', len(out))
