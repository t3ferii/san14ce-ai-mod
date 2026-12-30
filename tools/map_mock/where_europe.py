"""유럽 마을·항구 이름의 제자리(europe_where.txt)의 칸을 다시 잰다. build_europe.py로 땅을 바꾼 뒤에 돌린다.
  uv run --no-project --with numpy python -X utf8 tools/map_mock/where_europe.py <build_europe.py의 출력 폴더>"""
import sys
from pathlib import Path
import numpy as np
F=Path(__file__).with_name('europe_where.txt');lon,lat=(v.reshape(-1) for v in np.load(Path(sys.argv[1])/'eu_ll.npy'));out=[]
for l in F.read_text(encoding='utf-8').splitlines():
    if not l or l[0]=='#':out.append(l);continue
    n,a,b,_,_,*port=l.split(',');k=int(((((lon-float(a))*np.cos(np.radians(float(b))))**2)+(lat-float(b))**2).argmin());out.append(','.join([n,a,b,str(k%220),str(k//220),*port]))
F.write_text('\n'.join(out)+'\n',encoding='utf-8');print(len(out)-1)
