# -*- coding: utf-8 -*-
"""battles.txt의 구절이 받은 원문에 그대로 있는지, 전장마다 근거가 있는지 본다: python -X utf8 tools/map_mock/check_battles.py <원문 폴더>"""
import re,sys
from pathlib import Path
here=Path(__file__).parent;src=Path(sys.argv[1]);bad=0;have=set()
same=str.maketrans('爲為絕絶彊强強衆眾鬪鬥説說','为为绝绝强强强众众斗斗说说')
def clean(s):
    s=re.sub(r'<[^>]*/>|<ref[^>]*>.*?</ref>|<[^>]+>','',s,flags=re.S)
    for _ in range(6):s=re.sub(r'\{\{([^{}]*)\}\}',lambda m:m[1].split('|')[-1],s)
    return re.sub(r"\[\[(?:[^|\]]*\|)?([^\]]*)\]\]|'''?|-\{|\}-|\s",lambda m:m[1] or '',s).translate(same)
for l in (here/'battles.txt').read_text(encoding='utf-8').splitlines():
    if not l or l[0]=='#':continue
    b,book,text,why=l.split('|');have.add(b);f=[p for p in src.glob('*.txt') if all(w in p.stem for w in re.split(r'[ _]',book.replace('선조수정실록','수정실록')))]
    if '日本書紀' in book or '일본서기' in book:bad+=1;print('쓰지 않는 책',l)
    if not f:bad+=1;print('원문 없음',book)
    elif not any(text.translate(same) in clean(p.read_text(encoding='utf-8')) for p in f):bad+=1;print('원문에 없음',b,book,text)
ids=set(re.findall(r'\{id:"(\w+)"',(here/'algo.js').read_text(encoding='utf-8')))-{'europe','free'}
for i in sorted(ids-have):bad+=1;print('근거 없는 전장',i)
print('틀림 %d'%bad if bad else '모두 맞음 (%d 전장)'%len(have));sys.exit(1 if bad else 0)
