# -*- coding: utf-8 -*-
"""동북아 전체지도 시안의 칸 자료 만들기 (docs/MAP_WORLD_PROPOSAL.md). 게임 파일은 읽기만 한다.

  uv run --no-project --with basemap-data --with numpy --with scipy --with pillow python -X utf8 tools/map_mock/build_world.py <출력 폴더> [flat]

flat = 늘리지 않은 땅(flat.json, 전장 프리셋용). 먼저 만들면 전체지도(world.json)에 함께 들어간다.

원작 220x220칸은 한 칸도 바꾸지 않고 큰 격자 가운데에 놓는다. 바깥 칸만 실제 지형으로 채운다.
실제 지형 = basemap-data 패키지의 그림(ETOPO1 색 고도, Blue Marble, 음영)과 GSHHS 해안선·강. 고도는 색에서 거꾸로 읽은 근사값이다.
"""
import base64,json,os,sys
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw
from scipy import ndimage as nd
from scipy.spatial import cKDTree
import mpl_toolkits.basemap_data as bd
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT.parent/'San14Library'))
import origlib
Image.MAX_IMAGE_PIXELS=None
OUT=Path(sys.argv[1]);OUT.mkdir(parents=True,exist_ok=True);D=Path(list(bd.__path__)[0]);S=220
# 옛터의 현대 좌표(근사): 성 번호 -> 경도, 위도
PL={1:(123.17,41.27),3:(116.4,39.9),4:(112.5,37.75),5:(116.7,38.05),6:(114.6,36.3),7:(116.4,37.15),9:(117.95,34.3),10:(116.95,34.7),11:(119.4,32.4),12:(116.8,32.55),
 14:(115.5,35.6),15:(114.35,34.7),16:(113.85,34.0),17:(114.35,33.0),18:(112.6,34.7),19:(112.5,33.0),20:(108.9,34.3),21:(110.2,32.2),23:(105.7,34.6),24:(102.6,37.9),25:(118.8,32.05),26:(120.6,31.3),
 27:(120.6,30.0),28:(116.0,29.7),29:(118.3,27.05),30:(113.3,23.1),31:(106.0,21.1),33:(112.35,32.5),34:(112.15,32.0),35:(112.2,30.35),36:(113.0,28.2),37:(111.7,29.05),38:(113.0,25.8),39:(111.6,26.4),
 40:(109.55,31.05),41:(107.0,33.1),42:(105.2,31.65),43:(106.55,29.55),44:(104.05,30.65),45:(103.8,25.5),46:(100.2,25.6)}
m=origlib.load_map();fx=origlib.load_fixdata()
T0=np.array([m.cell(i)['terrain'] for i in range(S*S)],np.uint8).reshape(S,S);A0=np.array([m.cell(i)['area'] for i in range(S*S)],np.uint16).reshape(S,S)
centre={a['base']:a['center_cell'] for a in fx['area'][1:344] if T0.flat[a['center_cell']]==16}
P=np.array([(centre[c]%S,centre[c]//S) for c in PL],float);L=np.array(list(PL.values()))
# 1차식(칸 = 경위도의 1차식) + 원작에서 멀어질수록 0이 되는 도시별 오차
G=np.c_[L,np.ones(len(L))];K,_,_,_=np.linalg.lstsq(G,P,rcond=None);R=P-G@K
print('1차식 맞춤 평균 오차(칸)',round(float(np.hypot(*R.T).mean()),1),' 경도 1도 =',np.round(K[0],1),' 위도 1도 =',np.round(K[1],1))
Ki=np.linalg.inv(K[:2])
def to_cell(lon,lat):
    q=np.array([lon,lat]);p=np.r_[q,1]@K
    for _ in range(12):p=np.r_[q,1]@K+resid(p[None])[0]
    return p
tree=cKDTree(P)
def resid(q):
    d,i=tree.query(q,k=8);w=1/(d+4)**2;r=(R[i]*w[...,None]).sum(1)/w.sum(1)[:,None]
    out=np.maximum(np.maximum(-q,q-(S-1)),0).max(1);return r*np.exp(-(out/70.0)**1.5)[:,None]
FLAT='flat' in sys.argv[2:]
X0,X1,Y0,Y1=-300,470 if FLAT else 550,-190,400   # 짝수: 육각 이웃은 열의 홀짝에 달려 있다
W,H=X1-X0,Y1-Y0
yy,xx=np.mgrid[Y0:Y1,X0:X1];Q=np.c_[xx.ravel(),yy.ravel()].astype(float);Q[:,1]-=(np.abs(Q[:,0]).astype(int)%2)*0.5
# 게임적 허용(사용자 2026-12-23 「일본을 좀더 우하단으로 밀어넣고 한반도 더키울 수 있잖아 사실적이지 않아도 돼」): 원작 동쪽 바깥만 늘린다.
# 옛 x 236~296(한반도 폭)은 2.3배, 옛 y 20~92(평안도~남해안)는 2.2배, 그 너머(일본)는 그만큼 오른쪽 아래로 밀린다. x 220~236에서 천천히 시작한다
KX,KY=(236,296,2.3),(20,92,2.2)
def unwarp(q):
    X,Y=q[:,0],q[:,1];a,b,s=KX;m=a+(b-a)*s;x=np.where(X<a,X,np.where(X<m,a+(X-a)/s,X-m+b))
    a,b,s=KY;t=1+(s-1)*np.clip((X-220)/16,0,1);m=a+(b-a)*t;return np.c_[x,np.where(Y<a,Y,np.where(Y<m,a+(Y-a)/t,Y-m+b))]
if not FLAT:Q0=Q;Q=unwarp(Q)
ll=(Q-resid(Q)-K[2])@Ki
if not FLAT:Q=Q0
lon,lat=ll[:,0].reshape(H,W),ll[:,1].reshape(H,W)
print('큰 격자',W,H,'경도 %.0f~%.0f 위도 %.0f~%.0f'%(lon.min(),lon.max(),lat.min(),lat.max()))
def pick(im):
    a=np.asarray(im);h,w=a.shape[:2];return a[np.clip(((90-lat)/180*h).astype(int),0,h-1),((lon+180)/360*w).astype(int)%w]
# ETOPO1 색띠를 거꾸로 읽는다(밝기는 음영이라 버린다)
RAMP=[(0,0x336600),(100,0x33CC66),(200,0xBBE492),(500,0xFFDCB9),(1000,0xF3CA89),(1500,0xE6B858),(2000,0xD9A627),(2500,0xA89A1F),(3000,0xA49019),(3500,0xA28613),(4000,0x9F7B0D),(4500,0x9C7107),(5000,0x996600),(5500,0xA25959),(6000,0xB27676),(6500,0xB79393)]
rz=np.array([r[0] for r in RAMP],float);rc=np.array([[(r[1]>>s)&255 for s in(16,8,0)] for r in RAMP],float)
z=np.linspace(0,6500,131);c=np.c_[[np.interp(z,rz,rc[:,k]) for k in range(3)]].T
et=nd.uniform_filter(np.asarray(Image.open(D/'etopo1.jpg').convert('RGB'),float)[300:1300],(3,3,1));full=np.zeros((2700,5400),np.float32)
sub=et[:,3700:5000].reshape(-1,3);n=lambda v:v/(np.linalg.norm(v,axis=1)[:,None]+1e-6)
b,i=cKDTree(np.c_[n(c)*300,np.linalg.norm(c,axis=1)*0.12]).query(np.c_[n(sub)*300,np.linalg.norm(sub,axis=1)*0.12]);full[300:1300,3700:5000]=nd.median_filter(z[i].reshape(1000,1300),5)
elev=pick(full).astype(float)
sr=np.asarray(Image.open(D/'shadedrelief.jpg').convert('L'),np.float32)[600:2600,7400:10400];mu=nd.uniform_filter(sr,9);rg=np.zeros((5400,10800),np.float32);rg[600:2600,7400:10400]=np.sqrt(np.maximum(nd.uniform_filter(sr*sr,9)-mu*mu,0))
rug=pick(rg).astype(float);bm=pick(Image.open(D/'bmng.jpg').convert('RGB')).astype(float);green=bm[...,1]-(bm[...,0]+bm[...,2])/2;dry=bm[...,0]-bm[...,1]
# 해안선·강: 경위도 그림에 그린 뒤 칸마다 읽는다
PX=24;LO,HI,LA,LB=60,165,0,65;land_im=Image.new('L',((HI-LO)*PX,(LB-LA)*PX));dr=ImageDraw.Draw(land_im);riv_segs=[]
def shapes(name):
    raw=(D/(name+'_i.dat')).read_bytes()
    for l in (D/(name+'meta_i.dat')).read_text().splitlines():
        t=l.split();o,nb=int(t[5]),int(t[6]);yield int(t[0]),float(t[1]),float(t[3]),float(t[4]),np.frombuffer(raw[o:o+nb],'<f4').reshape(-1,2)
for lev in(1,2,3):
    for t,ar,s,nn,p in shapes('gshhs'):
        if t==lev and nn>LA and s<LB and len(p)>2:
            q=p.astype(float).copy()
            if q[:,0].max()<LO or q[:,0].min()>HI:continue
            dr.polygon([((a-LO)*PX,(LB-b)*PX) for a,b in q],fill=0 if lev==2 else 255)
li=np.asarray(land_im)
land=li[np.clip(((LB-lat)*PX).astype(int),0,li.shape[0]-1),np.clip(((lon-LO)*PX).astype(int),0,li.shape[1]-1)]>0
# 한두 칸짜리 섬과 물구멍은 뺀다(원작 해안은 매끈하다). 제주도·울릉도·독도는 아래에서 따로 세운다
land=nd.median_filter(land,3)
for m,v in((land,False),(~land,True)):
    lb,k=nd.label(m);sz=nd.sum(m,lb,range(1,k+1));land[np.isin(lb,[i+1 for i in range(k) if sz[i]<8])]=v
grid=cKDTree(ll);river=np.zeros((H,W),bool)
for t,ar,s,nn,p in shapes('rivers'):
    if nn<LA or s>LB:continue
    q=p.astype(float);q=q.copy();q[:,0]=np.where(q[:,0]<0,q[:,0]+360,q[:,0])
    if q[:,0].max()<70 or q[:,0].min()>150 or len(q)<2:continue
    st=np.hypot(*np.diff(q,axis=0).T)
    if st[st<2].sum()<4:continue   # 잔가지 강은 뺀다(원작 강 칸은 땅의 약 2%)
    d=[np.linspace(q[k],q[k+1],max(2,int(st[k]/0.025)+1)) for k in range(len(q)-1) if st[k]<2]   # 2도 넘게 뛰는 마디는 자료가 끊긴 자리
    if not d:continue
    d=np.concatenate(d)
    e,i=grid.query(d,distance_upper_bound=0.09)
    river.flat[i[np.isfinite(e)]]=True
rng=np.random.default_rng(14);noise=lambda s:(lambda a:(a-a.mean())/a.std())(nd.gaussian_filter(rng.standard_normal((H,W)),s))
N3,N8=noise(2),noise(6)
T=np.full((H,W),1,np.uint8);rl=rug+N3*0.6
# 산은 원작처럼 만든다(사용자 2026-12-23 「원작하고 비교해서 디테일좀 살려봐」): 거친 땅의 등마루를 이어진 산줄기(19)로 세우고,
# 줄기에서 멀어질수록 고산 → 중산 → 저산으로 낮아지게 하며, 줄기 사이는 평평한 분지로 비운다. 넓은 산덩이 안에는 고산 띠를 넣는다
z=lambda a:(a-a[land].mean())/a[land].std()
cw=land*np.clip((nd.distance_transform_edt(np.pad(land,1,mode='edge'))[1:-1,1:-1]-2)/3,.02,1)   # 해안은 바다와의 밝기 차이가 거친 땅으로 읽힌다: 안쪽 땅의 값을 빌린다
hh=nd.gaussian_filter(rug*cw,1.6)/np.maximum(nd.gaussian_filter(cw,1.6),1e-4);wide=nd.gaussian_filter(hh,5)
crest=z(hh)*.55+z(hh-wide)*.75+z(wide)*.35+N3*.22;crest=nd.gaussian_filter(crest,.9)
ok=land&(elev<4500);lw=np.maximum(nd.gaussian_filter(land*1.,11),.05);lm=nd.gaussian_filter(crest*land,11)/lw;ls=np.sqrt(np.maximum(nd.gaussian_filter(crest**2*land,11)/lw-lm**2,.01))
core=land&(crest>np.maximum(np.quantile(crest[ok],.74),lm+.95*ls));   # 온통 산인 곳도 둘레보다 높은 데만 줄기로 세워 분지를 남긴다
rv=nd.binary_dilation(river&land,np.ones((3,3)))
core=nd.binary_closing(core,np.ones((3,3)),iterations=1)&land&~rv
lb,k=nd.label(core,np.ones((3,3)));sz=nd.sum(core,lb,range(1,k+1));core&=~np.isin(lb,[i+1 for i in range(k) if sz[i]<14])
wob=noise(1.4)*.45;do=nd.distance_transform_edt(~core)+wob;di=nd.distance_transform_edt(core)+wob
for a,t in((5.6,8),(4.0,9),(2.2,10)):T[do<=a]=t
T[core]=19;T[core&(di>3.4)&(di<5.2)]=10;T[core&(di>8)&(di<9.6)]=10
low=(T==1)&(nd.gaussian_filter(rl,1.5)>np.quantile(nd.gaussian_filter(rl,1.5)[land],.6))&(N3>.5);T[low]=8
flat=T==1;jungle=lat<24.5
T[flat&(green>np.quantile(green[land],.55))&(N3>0.35)]=5
T[flat&(green>np.quantile(green[land],.55))&(N3>0.1)&jungle]=6
T[flat&(dry>np.quantile(dry[land],.55))&(N8+N3*.4>-.5)]=3
T[flat&(elev<130)&(N8>1.0)&(green>0)]=4
T[(T==8)&(green>np.quantile(green[land],.6))&(N3>0.8)]=5
high=(elev>4300)&land;T[high]=23;T[(rl>np.quantile(rl[land],.975))&land&(elev>1800)]=23
T[river&land&(T!=23)]=13
T[~land]=14
# 먼 바다는 원작처럼 못 가는 칸. 단 가까운 땅덩이 사이(30칸 안)는 항로로 남긴다
far=nd.distance_transform_edt(~land);lab,k=nd.label(land|(far<=9));sz=nd.sum(land,lab,range(1,k+1));big=[i+1 for i in range(k) if sz[i]>=12]
sea=(far<=9)|((far<=18)&(nd.binary_closing(land,iterations=17,structure=np.ones((3,3)))))
T[~land&~sea]=23
# 원작 동해안은 실제보다 서쪽에 그려져 있다: 바깥에 남는 실제 해안 조각은 바다로
strip=(xx>=S)&(xx<S+14)&(yy>=100)&(yy<=196);T[strip]=np.where(xx[strip]<S+8,14,23)
# 원작을 가운데에
oy,ox=-Y0,-X0;W0=T.copy();T[oy:oy+S,ox:ox+S]=T0
# 제주도·울릉도·독도는 한반도의 섬이다(사용자 2026-12-23). 실제 크기로는 한두 칸이라 거점이 서게 조금 키우고, 한반도 쪽 바다로만 잇는다.
# 게임은 맞닿은 칸으로 이웃을 정하므로, 한반도 쪽과 일본 쪽이 만나는 바다는 부산·대마도 사이의 해협만 남기고 못 가는 먼바다로 막는다
ISL={'제주도':(126.55,33.38,2 if FLAT else 4),'울릉도':(130.87,37.5,2 if FLAT else 3),'독도':(131.87,37.24,0)}
hexd=lambda x,y,cx,cy:(lambda q,r:np.maximum(np.maximum(abs(q),abs(r)),abs(q+r)))(x-cx,(y-((x+(x&1))>>1))-(cy-((cx+(cx&1))>>1)))
isl={n:(int(Q[i,0]),int(yy.flat[i]),r) for n,(a,b,r) in ISL.items() for i in[grid.query([a,b])[1]]};print('한반도의 섬',isl)
krl=land&(lon>124)&(lon<130.8)&(lat>34.2)&(lat<43)&~((lon>129.05)&(lat<34.95));jpl=land&(lon>128.5)&(lat<46)&~krl&((lat<34.95)|(lon>132.2)&(lat<41.6)|(lon>139))
for n,(cx,cy,r) in isl.items():
    assert cx>=S;d=hexd(xx,yy,cx,cy);krl|=d<=max(r,1);jpl&=d>3;T[(d<=r+5)&~land]=14;T[(d<=max(r,1))&(T!=14)]=1;T[d<=r]=1
for n,(cx,cy,r) in isl.items():
    d=hexd(xx,yy,cx,cy)
    if n=='독도':T[(d<=2)]=14;T[cy-Y0,cx-X0]=1
    else:T[(d<=r)]=1;T[(d==r+1)]=14
dk,dj=nd.distance_transform_edt(~krl),nd.distance_transform_edt(~jpl);jp=(dj<dk)&(lon>126)&(lat<46)
for a,b in(('울릉도',(129.42,37.1)),('독도',isl['울릉도'][:2])):   # 한반도 쪽 뱃길
    if a!='독도':j=grid.query(b)[1];b=(int(Q[j,0]),int(yy.flat[j]))
    for u in np.linspace(0,1,60):
        p=(hexd(xx,yy,int(round(isl[a][0]+(b[0]-isl[a][0])*u)),int(round(isl[a][1]+(b[1]-isl[a][1])*u)))<=3)&(T==23)&~jp;T[p]=14
# 대마도는 일본 쪽 섬이다. 성 하나가 서게 조금 키운다
j=grid.query([129.3,34.35])[1];T[(hexd(xx,yy,int(Q[j,0]),int(yy.flat[j]))<=1)&~krl]=1
strait=(lon>128.2)&(lon<130.0)&(lat>34.0)&(lat<35.6)
wall=(abs(dk-dj)<=2.2)&~land&(lon>125)&(lon<140)&(lat>28)&(lat<44)&~strait;wall[oy:oy+S,ox:ox+S]=False
for n,(cx,cy,r) in isl.items():wall&=hexd(xx,yy,cx,cy)>r+2
T[wall]=23
ring=np.isin(T0,(22,23));lb,k=nd.label(ring,np.ones((3,3)));edge=set(np.r_[lb[0],lb[-1],lb[:,0],lb[:,-1]])-{0};rim=np.isin(lb,list(edge))
print('원작 가장자리 못 가는 칸(다른 자리를 고르면 실제 지형으로 바꿈)',int(rim.sum()),'/',int(ring.sum()))
real=W0[oy:oy+S,ox:ox+S].copy();e2=elev.copy()
near=nd.binary_dilation(np.isin(T0,(13,14)),iterations=6)
(OUT/'world.bin').write_bytes(T.tobytes());rimv=np.zeros((S,S),np.uint8);rimv[rim]=np.maximum(real[rim],1);(OUT/'rim.bin').write_bytes(rimv.tobytes())
sh=np.clip(elev/6500*255,0,255).astype(np.uint8);sh[~land]=0;(OUT/'elev.bin').write_bytes(sh.tobytes())
# 이름난 자리(places.txt): 옛터 경위도 -> 칸
pl=[];hist={}
for l in (Path(__file__).parent/'places.txt').read_text(encoding='utf-8').splitlines():
    if not l or l[0]=='#':continue
    g,n_,a,b,k,f,r,note=l.split(',',7)
    if k in('강','산'):
        e,i=grid.query([[float(v) for v in q.split()] for q in a.split('/')]);hist.setdefault(g,[]).append(dict(n=n_,op=k,t=note,pts=[[int(Q[j,0]),int(yy.flat[j])] for j in i]));continue
    kind={'관문':17,'항구':18,'마을':15}.get(k,16);o=dict(n=n_,k=kind,s=2 if kind!=16 else int(k),t=note)
    if n_ in isl:o['isl']=1
    if a:
        # 큰 격자는 원작 안에서도 경위도와 맞춰져 있으므로 가장 가까운 칸을 찾으면 된다
        e,i=grid.query([float(a),float(b)]);o['x'],o['y']=int(Q[i,0]),int(yy.flat[i])
        if n_ in isl:o['x'],o['y']=isl[n_][:2]
    if g.isdigit():
        if '=' in n_:o['n'],o['as']=n_.split('=')
        pl.append(dict(o,e=int(g)))
    else:hist.setdefault(g,[]).append(dict(o,f=f,r=r))
gaz={}
for l in (Path(__file__).parent/'gazetteer.txt').read_text(encoding='utf-8').splitlines():
    if not l or l[0]=='#':continue
    g,v=l.split(':');v=[q.split() for q in v.split('/')];e,i=grid.query([[float(q[1]),float(q[2])] for q in v]);gaz.setdefault(g,[]).extend([q[0],int(Q[j,0]),int(yy.flat[j])] for q,j in zip(v,i))
ar=[None]*344
for i in range(1,344):
    a=fx['area'][i];ar[i]=[a['name'],a['base'],a['center_cell'],[j for j in a['adjacent'] if j]]
b64=lambda a:base64.b64encode(a.tobytes()).decode()
eu=OUT/'europe.json';fl=OUT/'flat.json';im2=OUT/'imjin2.json';sg=OUT/'samguk.json'   # samguk.json = samguk_land.py가 만든 삼국의 땅, imjin2.json = imjin2_land.py가 만든 임진왜란 2의 땅
real={k:json.loads((OUT/f'{k}.json').read_text(encoding='utf-8')) for k in ('luoyang','guandu','chibi','qishan','wuzhang','liao238','liao246') if (OUT/f'{k}.json').exists() and not FLAT}   # real_land.py가 만든 여섯 땅
json.dump(dict(**real,eu=json.loads(eu.read_text(encoding='utf-8')) if eu.exists() and not FLAT else None,im2=json.loads(im2.read_text(encoding='utf-8')) if im2.exists() and not FLAT else None,sg=json.loads(sg.read_text(encoding='utf-8')) if sg.exists() and not FLAT else None,fl=json.loads(fl.read_text(encoding='utf-8')) if fl.exists() and not FLAT else None,gaz=gaz,jp=b64(np.packbits(jp,bitorder='little')),W=W,H=H,X0=X0,Y0=Y0,t=b64(T),rim=b64(rimv),e=b64(sh),a0=b64(A0.astype('<u2')),area=ar,city={i:fx['city'][i]['name'] for i in range(1,52)},gate={51+i:fx['gate'][i]['name'] for i in range(1,11)},new=pl,hist=hist),open(OUT/('flat.json' if FLAT else 'world.json'),'w',encoding='utf-8'),ensure_ascii=False,separators=(',',':'))
C=np.zeros((25,3),np.uint8);C[[1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24]]=[(170,184,120),(205,190,140),(216,198,146),(128,160,112),(88,124,70),(60,104,66),(96,90,110),(150,150,100),(128,120,84),(108,98,74),(170,150,110),(130,170,190),(90,140,180),(84,132,170),(230,80,60),(230,30,30),(250,160,0),(60,60,200),(86,78,66),(76,70,64),(70,120,170),(52,50,52),(44,44,48),(70,120,170)]
im=C[T];im[oy,ox:ox+S]=im[oy+S-1,ox:ox+S]=im[oy:oy+S,ox]=im[oy:oy+S,ox+S-1]=(255,0,0)
for p in pl+[q for v in hist.values() for q in v if 'x' in q]:im[p['y']-Y0-2:p['y']-Y0+3,p['x']-X0-2:p['x']-X0+3]=(255,40,200)
Image.fromarray(im).resize((W*2,H*2),0).save(OUT/'world.png');land2=land.copy();print('새 땅',int(land.sum()),{int(t):int((T[land]==t).sum()) for t in np.unique(T[land])})
