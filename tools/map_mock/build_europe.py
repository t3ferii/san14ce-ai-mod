# -*- coding: utf-8 -*-
"""유럽 프리셋(가상 대결)의 220x220칸 자료 만들기. build_world.py와 같은 basemap-data를 읽고 게임 파일은 읽지 않는다.

  uv run --no-project --with basemap-data --with numpy --with scipy --with pillow python -X utf8 tools/map_mock/build_europe.py <출력 폴더>

europe.json을 쓴다. build_world.py가 이것을 world.json의 eu에 넣고, 여기서도 이미 있는 world.json에 바로 넣는다."""
import base64,json,sys
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw
from scipy import ndimage as nd
from scipy.spatial import cKDTree
from scipy.interpolate import RBFInterpolator
import mpl_toolkits.basemap_data as bd
Image.MAX_IMAGE_PIXELS=None
OUT=Path(sys.argv[1]);D=Path(list(bd.__path__)[0]);H0=Path(__file__).parent;S=220
LO,HI,LA,LB=-18.,42.,32.,64.
# 이름난 곳의 칸(사용자 2026-12-27 「유럽 땅이 실제로 너무 좁은 느낌 (러시아는 엄청 넓은데 주무대인 영프독 이탈리아 그리스 터키가 주목 못받는 느낌)」).
# 이 점들에 맞춰 땅 전체를 휜다. 영국·프랑스·독일·이탈리아·그리스·터키는 넓히고 동쪽 초원과 전장이 아닌 바다는 좁힌다. 성끼리는 17칸 넘게 떼고 실제 방향을 지킨다
KEY="""에든버러 -3.2 55.95 38 24|요크 -1.08 53.96 54 43|런던 -0.12 51.5 54 67|브리스틀 -2.6 51.45 34 65|더블린 -6.4 53.35 16 46|콘월 -5.6 50.1 17 80|스코틀랜드끝 -3.2 58.6 37 5|야머스 1.7 52.6 69 57|도버 1.3 51.1 61 72|칼레 1.9 50.93 65 75|애버딘 -2.1 57.15 49 14
브레스트 -4.4 48.4 15 93|셰르부르 -1.6 49.65 36 87|낭트 -1.55 47.25 32 107|파리 2.35 48.85 62 95|보르도 -0.58 44.84 41 133|툴루즈 1.44 43.6 57 147|리옹 4.85 45.75 78 127|마르세유 5.4 43.35 82 150|디종 5.04 47.32 80 109|스트라스부르 7.6 48.55 97 102|베른 7.45 46.95 98 120
브뤼셀 4.35 50.7 76 77|암스테르담 4.9 52.4 82 59|쾰른 7.0 50.95 95 77|프랑크푸르트 8.7 50.15 107 88|함부르크 10.0 53.55 112 50|하노버 9.73 52.37 111 67|베를린 13.4 52.52 133 65|라이프치히 12.37 51.34 126 82|뉘른베르크 11.08 49.45 121 98|뮌헨 11.57 48.14 123 113|로스토크 12.1 54.1 127 45
프라하 14.42 50.08 139 92|빈 16.3 48.2 147 108|부다페스트 19.05 47.5 164 112|데브레첸 21.63 47.53 181 110|클루지 23.6 46.77 198 118|밀라노 9.19 45.46 104 137|베네치아 12.2 45.45 129 136|제노바 8.9 44.4 103 148|피렌체 11.25 43.77 120 153|로마 12.5 41.9 129 171|나폴리 14.3 40.85 142 183|바리 16.9 41.1 154 177|오트란토 18.5 40.1 160 188|레조 15.65 38.1 151 205|팔레르모 13.5 38.0 133 206
베오그라드 20.45 44.8 166 132|사라예보 18.4 43.86 149 145|두브로브니크 18.1 42.65 150 156|티라나 19.8 41.3 162 166|소피아 23.32 42.7 180 148|테살로니키 22.95 40.65 174 166|이오안니나 20.85 39.67 165 176|파트라 21.75 38.2 169 189|아테네 23.72 38.0 181 190|스파르타 22.4 37.0 174 202|이스탄불 28.9 41.1 198 159|스미르나 27.1 38.4 195 180|앙카라 32.85 39.9 211 171|안탈리아 30.7 36.9 209 191|종굴다크 31.8 41.4 211 159|로도스 28.0 36.2 200 202|크레타 25.0 35.2 188 213
부쿠레슈티 26.1 44.5 201 138|바르나 27.7 43.2 203 148|콘스탄차 28.6 44.2 211 141|이아시 27.6 47.15 211 113
그단스크 18.6 54.3 157 46|포즈난 16.93 52.4 151 65|바르샤바 21.0 52.23 171 66|크라쿠프 19.94 50.1 163 88|르비우 24.0 49.84 184 88|빌뉴스 25.3 54.7 191 46|리가 24.1 56.95 180 28|민스크 27.5 53.9 209 53|키이우 30.5 50.45 209 84|쾨니히스베르크 20.5 54.7 169 45|탈린 24.7 59.4 185 12
코펜하겐 12.45 55.7 130 32|스톡홀름 18.0 59.35 157 12|오슬로 10.75 59.9 113 12|예테보리 12.0 57.7 124 20|스카겐 10.6 57.7 115 22|에스비에르 8.4 55.5 103 35|스타방에르 5.7 59.0 88 13
마드리드 -3.7 40.42 23 172|사라고사 -0.88 41.65 40 163|바르셀로나 2.1 41.4 58 164|페르피냥 2.9 42.7 64 157|바욘 -1.5 43.5 33 149|발렌시아 -0.4 39.47 43 184|리스본 -9.1 38.75 9 187|세비야 -5.98 37.4 19 205|지브롤터 -5.4 36.1 22 216|알메리아 -2.4 36.8 35 208|라코루냐 -8.4 43.4 5 155|포르투 -8.6 41.1 7 171
아작시오 8.8 41.9 100 165|칼리아리 9.1 39.2 101 187"""
# 이탈리아(사용자 2026-12-29 「유럽은 이탈리아 좀 키워도 되지않아? 너무 산지인데」): 반도를 서쪽과 동쪽 바다로 넓힌다. 이 점들은 이탈리아 둘레에서만 쓴다(다른 나라의 칸은 그대로)
ITALY="""밀라노 9.19 45.46 104 137|베네치아 12.2 45.45 129 136|제노바 8.9 44.4 102 149|피사 10.3 43.7 107 158|피옴비노 10.5 42.95 109 164|치비타 11.75 42.1 115 172|오스티아 12.25 41.75 121 177|가에타 13.55 41.2 129 184|나폴리 14.25 40.82 137 189|살레르노 14.9 40.6 142 191|팔리누로 15.3 40.0 145 196
라벤나 12.3 44.42 131 146|안코나 13.55 43.6 138 152|페스카라 14.25 42.45 145 162|가르가노 16.15 41.85 153 168|바리 16.9 41.13 158 177|오트란토 18.5 40.1 164 188|타란토 17.2 40.45 156 186|피렌체 11.25 43.77 118 153|페루자 12.4 43.1 126 162|아퀼라 13.4 42.35 134 169|포자 15.55 41.45 149 175|포텐차 15.8 40.64 149 185
코센차 16.25 39.3 153 196|크로토네 17.1 39.05 159 197|레조 15.65 38.1 151 205|팔레르모 13.4 38.1 133 206|시라쿠사 15.25 37.05 147 213|트라파니 12.5 38.0 125 206|아작시오 8.7 41.9 93 167|바스티아 9.45 42.7 97 161|칼리아리 9.1 39.2 94 189|사사리 8.5 40.8 92 176
두브로브니크 18.1 42.65 152 156|스플리트 16.45 43.5 145 148|자다르 15.2 44.1 141 143|풀라 13.85 44.87 136 139|티라나 19.8 41.3 163 166"""
_read=lambda t:[(q[0],*map(float,q[1:])) for l in t.splitlines() for q in [p.split() for p in l.split('|')]]
KEY=[(q[0],*map(float,q[1:])) for l in KEY.splitlines() for q in [p.split() for p in l.split('|')]]
yy,xx=np.mgrid[0:S,0:S];yc=yy-(xx%2)*.5
_c=np.array([[k[3]*.866,k[4]-(int(k[3])%2)*.5] for k in KEY]);_g=np.array([[k[1],k[2]] for k in KEY])
_f=RBFInterpolator(_c,_g*[.67,1],kernel='thin_plate_spline',smoothing=1.);_v=_f(np.c_[xx.ravel()*.866,yc.ravel()])/[.67,1]
_it=_read(ITALY);_in={'밀라노','베네치아','제노바','피렌체','로마','나폴리','바리','오트란토','레조','팔레르모','아작시오','칼리아리','두브로브니크','티라나'};_k2=[k for k in KEY if k[0] not in _in]+_it
_f2=RBFInterpolator(np.array([[k[3]*.866,k[4]-(int(k[3])%2)*.5] for k in _k2]),np.array([[k[1]*.67,k[2]] for k in _k2]),kernel='thin_plate_spline',smoothing=.3);_v2=_f2(np.c_[xx.ravel()*.866,yc.ravel()])/[.67,1]
_im=Image.new('L',(S,S));ImageDraw.Draw(_im).polygon([(88,141),(100,138),(130,137),(139,143),(148,154),(157,166),(164,180),(165,192),(159,200),(152,214),(122,211),(118,196),(88,194),(86,165)],fill=255)
_w2=np.clip(1-nd.distance_transform_edt(np.asarray(_im)==0)/12,0,1).ravel()[:,None];_w2=_w2*_w2*(3-2*_w2);_v=_v*(1-_w2)+_v2*_w2   # 1 = 이탈리아, 둘레 12칸에서 옛 땅으로 돌아간다
lon,lat=_v[:,0].reshape(S,S),_v[:,1].reshape(S,S);ll=np.c_[lon.ravel()*.67,lat.ravel()]
_a=np.gradient(lon,axis=1)*np.gradient(-lat,axis=0)-np.gradient(lon,axis=0)*np.gradient(-lat,axis=1);print('접힌 칸',int((_a<=0).sum()))
def shapes(name):
    raw=(D/(name+'_i.dat')).read_bytes()
    for l in (D/(name+'meta_i.dat')).read_text().splitlines():
        t=l.split();o,nb=int(t[5]),int(t[6]);yield int(t[0]),np.frombuffer(raw[o:o+nb],'<f4').reshape(-1,2).astype(float)
PX=20;im=Image.new('L',(int((HI-LO)*PX),int((LB-LA)*PX)));dr=ImageDraw.Draw(im);G=list(shapes('gshhs'))
for lev in(1,2,3):
    for t,p in G:
        if t!=lev or len(p)<3:continue
        for off in(-360,0,360):
            q=p[:,0]+off
            if q.max()<LO or q.min()>HI or p[:,1].max()<LA or p[:,1].min()>LB:continue
            dr.polygon([((a-LO)*PX,(LB-b)*PX) for a,b in zip(q,p[:,1])],fill=0 if lev==2 else 255)
li=np.asarray(im);land=li[np.clip(((LB-lat)*PX).astype(int),0,li.shape[0]-1),np.clip(((lon-LO)*PX).astype(int),0,li.shape[1]-1)]>0
land&=~((lon<12)&((lat<36.0)|(lat<37.45)&(lon>-1.7))|(lat<34.8)|(lon>30.5)&(lat<35.9))   # 아프리카와 키프로스는 뺀다
# 고도: ETOPO1 색을 거꾸로 읽은 근사값, 험한 정도: 음영의 흩어짐
def crop(f,mode):
    a=np.asarray(Image.open(D/f).convert(mode),np.float32);h,w=a.shape[:2];r=((90-lat)/180*h).astype(int),((lon+180)/360*w).astype(int)
    y0,y1,x0,x1=r[0].min()-12,r[0].max()+12,r[1].min()-12,r[1].max()+12;return a[y0:y1,x0:x1],(r[0]-y0,r[1]-x0)
sr,i=crop('shadedrelief.jpg','L');mu=nd.uniform_filter(sr,9);rug=np.sqrt(np.maximum(nd.uniform_filter(sr*sr,9)-mu*mu,0))[i]
bm,i=crop('bmng.jpg','RGB');bm=bm[i];green=bm[...,1]-(bm[...,0]+bm[...,2])/2;dry=bm[...,0]-bm[...,1]
grid0=cKDTree(ll);rng=np.random.default_rng(14);noise=lambda s:(lambda a:(a-a.mean())/a.std())(nd.gaussian_filter(rng.standard_normal((S,S)),s));N3,N8=noise(2),noise(6)
T=np.ones((S,S),np.uint8);rl=rug+N3*.6;q=np.array([15.164191, 22.287088, 29.713216, 35.465604])   # 산지의 문턱 = 이탈리아를 넓히기 전 온 땅의 60·74·86·94%. 한 나라를 고쳐도 다른 나라의 칸이 바뀌지 않게 숫자로 적는다
# 이탈리아의 들(2026-12-29): 등뼈(아펜니노)에서 떨어진 곳은 낮춘다. 알프스와 발칸은 그대로
_m=Image.new('L',(int((HI-LO)*PX),int((LB-LA)*PX)));ImageDraw.Draw(_m).polygon([((a-LO)*PX,(LB-b)*PX) for a,b in((7.35,44.9),(7.6,45.35),(9.0,45.8),(11.2,45.6),(12.6,46.0),(13.7,45.85),(13.4,45.2),(12.9,44.3),(14.4,43.2),(16.6,42.1),(19.0,40.2),(17.4,38.4),(15.8,36.3),(12.0,37.3),(12.0,38.4),(14.6,39.4),(11.5,41.3),(9.6,43.6),(8.6,44.5))],fill=255)
_it2=np.asarray(_m)[np.clip(((LB-lat)*PX).astype(int),0,_m.size[1]-1),np.clip(((lon-LO)*PX).astype(int),0,_m.size[0]-1)]>0
_sp=np.array([(8.6,44.45),(9.8,44.4),(10.8,44.12),(11.9,43.75),(12.6,43.1),(13.3,42.4),(13.9,41.85),(14.6,41.3),(15.4,40.8),(16.1,40.0),(16.4,39.2),(16.1,38.4)]);_sp=np.concatenate([np.linspace(a,b,40) for a,b in zip(_sp,_sp[1:])]);_sc=grid0.query(_sp*[.67,1])[1]
_on=np.zeros((S,S),bool);_on.ravel()[_sc]=True;_ds=nd.distance_transform_edt(~_on);rl=np.where(_it2,rl-(rl-q[0]+.8)*np.clip((_ds-2.5)/3,0,1)*(rl>q[0]-.8)*np.where(N3+N8*.5>1.35,.35,1)*np.where((lat<38.4)&(lon<15.6),.62,1),rl)
for k,t in enumerate((8,9,10,19)):T[rl>q[k]]=t
flat=T==1;gq=22.5;T[flat&(green>gq)&(N3>.25)]=5;T[flat&(dry>-5.0)&(N8+N3*.4>0)]=3;T[flat&(N8>1.1)&(green>gq)]=4
T[~land]=14;far=nd.distance_transform_edt(~land);T[~land&(far>13)&~nd.binary_closing(land,iterations=15,structure=np.ones((3,3)))]=23
lb,n=nd.label(T==14,np.ones((3,3)));sz=np.bincount(lb.ravel());m=(lb>0)&(sz[lb]<130);T[m]=np.where(sz[lb[m]]<30,1,13)   # 작은 호수는 항구를 세울 수 없으므로 걸어서 건너는 물로
grid=cKDTree(ll);cell=lambda a,b:int(grid.query([a*.67,b])[1]);hist=[];big=[]
for l in (H0/'europe.txt').read_text(encoding='utf-8').splitlines():
    if not l or l[0]=='#':continue
    v=l.split(',')
    if v[3] in('강','큰강','산'):
        P=[[float(z) for z in p.split()] for p in v[1].split('/')];c=[cell(*p) for p in P]
        if v[3]=='큰강':
            for a,b in zip(P,P[1:]):
                for u in np.linspace(0,1,80):
                    j=cell(a[0]+(b[0]-a[0])*u,a[1]+(b[1]-a[1])*u);x=j%S;y=yc[j//S,x];T[((xx-x)*.9)**2+(yc-y)**2<2.9]=14
            hist.append(dict(n=v[0],op='이름',t=v[4],pts=[[j%S,j//S] for j in c]))
        else:hist.append(dict(n=v[0],op=v[3],t=v[4],pts=[[j%S,j//S] for j in c]))
        continue
    n,a,b,k,f,note=v[0],float(v[1]),float(v[2]),v[3],v[4],v[5];j=cell(a,b);kd={'관문':17,'항구':18,'마을':15}.get(k,16)
    hist.append(dict(n=n,k=kd,s=2 if kd!=16 else int(k),t=note,x=j%S,y=j//S,f=f,r=''))
gaz=[]
for l in (H0/'gazetteer.txt').read_text(encoding='utf-8').splitlines():
    if l.startswith('europe:'):
        for p in l[7:].split('/'):
            n,a,b=p.split()
            q=np.array([float(a)*.67,float(b)]);d,j=grid.query(q)
            if d<.2:gaz.append([n,int(j)%S,int(j)//S])
b64=lambda a:base64.b64encode(a.tobytes()).decode();z=np.zeros(S*S,np.uint8)
# 시작 전 화면의 둘레(battle_around.js와 같은 500x375칸, 1 물 2~15 땅). 지도 네모(1634,962)-(2489,1962)와 같은 경위도 비율로 바깥까지 넓힌다: 북미 동쪽부터 중앙아시아까지
XX,ZZ=np.meshgrid((np.arange(500)*8+4-1634)*(S-1)/855,(np.arange(375)*8+4-962)*(S-1)/1000)   # 지도 끝의 어긋남을 밖으로 갈수록 줄여 실제 땅으로 잇는다
_A=np.c_[xx.ravel(),yc.ravel(),np.ones(S*S)];_cx,_cy=np.clip(XX,0,S-1),np.clip(ZZ,0,S-1);_k=np.exp(-(np.hypot(XX-_cx,ZZ-_cy)/75)**2);_w=[]
for _q in(lon,lat):
    _t=np.linalg.lstsq(_A,_q.ravel(),rcond=None)[0];_o=nd.gaussian_filter(_q-(_A@_t).reshape(S,S),3,mode='nearest');_w.append(_t[0]*XX+_t[1]*ZZ+_t[2]+_k*nd.map_coordinates(_o,[_cy,_cx],order=1))
WLO,WLA=_w
wx=lambda a:(a+110)*10;wy=lambda b:(90-b)*10;wm=Image.new('L',(2300,900));dw=ImageDraw.Draw(wm)
for lev in(1,2,3):
    for t,p in G:
        if t!=lev or len(p)<3:continue
        for off in(-360,0,360):
            q=p[:,0]+off
            if q.max()<-105 or q.min()>115 or p[:,1].max()<0:continue
            dw.polygon([(wx(a),wy(b)) for a,b in zip(q,p[:,1])],fill=0 if lev==2 else 255)
wl=np.asarray(wm)[np.clip(wy(WLA).astype(int),0,899),np.clip(wx(WLO).astype(int),0,2299)]>0
sf=np.asarray(Image.open(D/'shadedrelief.jpg').convert('L').resize((3600,1800),Image.BILINEAR),np.float32);sm=nd.uniform_filter(sf,7);sd=nd.gaussian_filter(np.sqrt(np.maximum(nd.uniform_filter(sf*sf,7)-sm*sm,0)),4)
hi=sd[np.clip(((90-WLA)*10).astype(int),0,1799),((WLO+180)*10).astype(int)%3600];hi=np.clip(hi/np.quantile(hi[wl],.97),0,1)
ar=np.where(wl,2+np.round(hi*8),1).astype(np.uint8)
eu=dict(around=b64(ar),W=S,H=S,X0=0,Y0=0,t=b64(T),rim=b64(z),e=b64(z),area=[None]*344,city={},new=[],gaz=dict(europe=gaz),hist=dict(europe=[h for h in hist if 'k' in h],euline=[h for h in hist if 'op' in h]))
np.save(OUT/'eu_ll.npy',np.stack([lon,lat]));(OUT/'europe.json').write_text(json.dumps(eu,ensure_ascii=False),encoding='utf-8');w=OUT/'world.json'
if w.exists():J=json.loads(w.read_text(encoding='utf-8'));J['eu']=eu;w.write_text(json.dumps(J,ensure_ascii=False),encoding='utf-8')
print('유럽 땅',int(land.sum()),{int(t):int((T==t).sum()) for t in np.unique(T)},'이름난 자리',len(eu['hist']['europe']))
