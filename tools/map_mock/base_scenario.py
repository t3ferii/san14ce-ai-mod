"""uv run --no-project python -X utf8 tools/map_mock/base_scenario.py <시나리오 번호> <결과.json> [세력 번호들]: 배율맵의 바탕이 될 원작 시나리오의 세력·무장·거점 자료(battle_ops.js가 읽음)를 뽑고 성마다 무장을 보인다."""
import sys,json;sys.path.insert(0,'C:/SAN14Dev/San14Library')
from origlib import fixdata,scenario
n=int(sys.argv[1]);s=scenario.load_scenario(n);f=fixdata.load_fixdata();cn={i:r.get('name') for i,r in enumerate(f['city'])};cn.update({51+i:r.get('name') for i,r in enumerate(f['gate']) if i})
C=list(s.table('corps'));B=s.bases();fc={b['base']:(C[b['force']]['force'] if b.get('force') else 0) for b in B if b['base']};who=lambda g:C[g['force']]['force'] if g['force'] else 0
check=1469598103934665603   # sedit::file_check: 편집기가 바탕 시나리오가 같은지 보는 값
for b in s.path.read_bytes():check=((check^b)*1099511628211)&(2**64-1)
P=list(s.generals());by={}
for g in P:
    if g['status'] in(1,2,3,4):by.setdefault((who(g),g['base']),[]).append(g)
show=[int(x) for x in sys.argv[3].split(',')] if len(sys.argv)>3 else sorted({k[0] for k in by})
for k in sorted(by):
    if k[0] in show:print(k,cn.get(k[1]),'군단',sorted({g['force'] for g in by[k]}),' '.join(f"{g['name']}{'*' if g['status']==1 else ''}({'/'.join(map(str,g['stats'][:3]))})" for g in by[k]))
import struct
lords=list(struct.unpack('<%dH'%fixdata._fix(True).chunks[3].count,b''.join(fixdata._fix(True).raw_records(3))))   # 세력 번호마다 기본 군주: 새 세력이 어느 번호를 받는지 정한다(rules_tribes.md 16)
json.dump({'scenario':n,'books':[list(struct.unpack('<5H5B',r)) for r in s.raw_records(19)],'year':s.year,'lords':lords,'check':f'{check:016x}','people':[dict(id=g['id'],name=g['name'],status=g['status'],force=who(g),base=g['base'],stats=g['stats'],policy=[g['policy'],g['policy_level']],clan=g['clan'],like=list(g['likes']),birth=g['birth'],death=g['death'],look=[g['face'],g['gender'],g['voice1'],list(g['traits']),list(g['tactics']),g['formation_mask'],g['principle'],g['policy'],g['policy_level'],list(g['aptitude'])]) for g in P],'treasure':[t.get('owner') or 0 for t in s.table('treasure')],'gear':[[t['name'],t['kind'],t['flag4'],list(t['attrs']),struct.unpack_from('<H',r,2)[0]] for t,r in zip(s.table('treasure'),s.raw_records(13))],'force':fc,'city':cn,
 'bases':{b['base']:{k:b.get(k,0) for k in('troops','gold','food','size','durability')} for b in B if b['base']},
 'area':[{k:v for k,v in r.items() if k!='_raw'} for r in f['area']],'region':[{k:r.get(k,0) for k in('population','security')} for r in s.table('region')],'trade':[r.get('port') for r in f['trade_nation']],'cs':[r.get('state') for r in f['city']],'scenic':[(r.get('name'),r.get('cell'),r.get('kind'),r.get('u4f')) for r in f['scenic']]},open(sys.argv[2],'w',encoding='utf-8'),ensure_ascii=False)
