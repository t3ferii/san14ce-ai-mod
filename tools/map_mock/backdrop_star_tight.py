# 받은 배경 그림의 별표를 별 모양만큼만 지운다(mapfix1229-1). 별 옆에 해안선이 있으면 네모째 지우는 backdrop_star.py는 해안을 번지게 한다
#   uv run --no-project --with pillow --with numpy --with scipy python -X utf8 tools/map_mock/backdrop_star_tight.py <받은 그림> <둘레_id.webp> <별 가운데 x,y> <확인.png>   2K 4:3은 2216,1632
import sys,numpy as np
from PIL import Image
from scipy import ndimage as nd
a=np.asarray(Image.open(sys.argv[1]).convert('RGB')).astype(float);x0,y0,x1,y1=2160,1575,2275,1690;b=a[y0:y1,x0:x1].copy();g=b.mean(2)
yy,xx=np.mgrid[y0:y1,x0:x1];cy,cx=map(float,sys.argv[3].split(',')[::-1]);r=np.hypot(xx-cx,yy-cy)
bg=nd.median_filter(g,41);m=(g>bg+4)&(r<34);m=nd.binary_dilation(m,iterations=4)&(r<38)
print('지울 점',m.sum(),'밝기',g[m].mean(),bg[m].mean())
w=(~m).astype(float)
for c in range(3):
    f=b[...,c].copy();num=nd.gaussian_filter(f*w,6);den=nd.gaussian_filter(w,6);fill=np.where(den>1e-3,num/np.maximum(den,1e-3),f)
    s=nd.gaussian_filter(m.astype(float),1.2);s=np.where(m,1,s);b[...,c]=f*(1-s)+fill*s
rng=np.random.default_rng(1);b[m]+=rng.normal(0,1.0,(m.sum(),1))
o=a.copy();o[y0:y1,x0:x1]=b;im=Image.fromarray(np.clip(o,0,255).astype(np.uint8));im.save(sys.argv[2],quality=92);
v=Image.new('RGB',(1400,700));box=(2130,1545,2305,1720)
for i,p in enumerate((Image.open(sys.argv[1]).convert('RGB'),im)):v.paste(p.crop(box).resize((700,700)).point(lambda q:min(255,int(q*2))),(i*700,0))
v.save(sys.argv[4])
