"""부대 배치판 그림(사용자 나노바나나 그림 tools/group_board_art/의 parts2·parts = 무장 줄, frame = 테두리와 제목, parts3 = 버튼 아이콘의 모양, 2026-12-24)을 잘라 src/group_board_art.h로 만든다.
초록 바탕을 투명으로 바꾸고(가장자리의 초록 물도 뺀다) 줄인 뒤 zlib으로 눌러 담는다. 펴는 쪽은 src/group_board_panel.h의 art().
실행: uv run --no-project --with pillow --with numpy python -X utf8 tools/gen_group_board_art.py [미리보기.png]"""
import os,struct,sys,zlib
import numpy as np
from PIL import Image,ImageDraw
here=os.path.dirname(os.path.abspath(__file__))
load=lambda n:np.asarray(Image.open(os.path.join(here,'group_board_art',n)).convert('RGB')).astype(float)
src,old=load('parts2.webp'),load('parts.webp')   # the second picture (원작 색감); the ring's badge comes from the first one, where nothing lies on it
def badge():
    m=Image.new('L',(356,356),0);ImageDraw.Draw(m).polygon([(284,207),(356,229),(336,285),(292,328),(229,356),(203,294)],fill=255);m=np.asarray(m)>0
    o=old[1091:1447,1576:1932].copy();g=o[...,1]-np.maximum(o[...,0],o[...,2])>60;o[g]=src[4,4]
    src[1114:1470,1601:1957][m]=o[m]
badge();back=src[4,4].copy()
#        이름    상자(그림 좌표)              크기
PARTS=[('row',   (31,1024,1501,1343),(600,130)),
       ('pick',  (31,672,1501,993),  (600,130)),
       ('done',  (31,1024,1501,1343),(600,130)),
       ('ring',  (1599,1112,1955,1468),(176,176)),
       ('badge', (1599,1112,1955,1468),(176,176))]
def thin(pre,name):   # march1227-3 (사용자 2026-12-27 「테두리 더 가늘게 감싸줘」): 무늬 띠를 빼고 그림의 맨 바깥 테만 가는 띠로, 안쪽은 어두운 바탕(얼굴이 없을 때). 붉은 표는 얼굴 위에 따로 얹는다
    yy,xx=np.mgrid[0:356,0:356]
    if name=='badge':   # 옛 안쪽 원이 남은 자리(반지름 0.66 안)는 얼굴을 가리므로 뺀다
        m=Image.new('L',(356,356),0);ImageDraw.Draw(m).polygon([(286,209),(356,231),(338,287),(294,330),(231,356),(205,296)],fill=255);return pre*((np.asarray(m)>0)&(np.hypot(xx-176,yy-176)>116))[...,None]
    R,inner,rim=173.,.895,.925;r=np.hypot(xx-176,yy-176)/R;t=np.arctan2(yy-176,xx-176);q=(rim+(np.clip(r,inner,1)-inner)/(1-inner)*(1-rim))*R
    at=lambda a:pre[np.clip(176+q*np.sin(a),0,355).astype(int),np.clip(176+q*np.cos(a),0,355).astype(int)]
    own=(np.clip((t-1.5)/.8,0,1)+np.clip((.05-t)/.05,0,1))[...,None];o=at(t)*own+at(-t)*(1-own)   # 붉은 표가 덮은 쪽은 위쪽 테를 비춰 쓰고 아래에서 섞는다
    o[r<inner]=(30,24,18,255);o[r>1]=0;return o
def cut(name,box,size):
    x0,y0,x1,y1=box;c=src[y0:y1,x0:x1].copy()
    if name=='row':c[60:252,-32:]=c[60:252,:32][:,::-1]   # the plain row: no red strip on the right (the left edge, mirrored)
    green=np.clip((c[...,1]-np.maximum(c[...,0],c[...,2])-10)/(back[1]-back[0]-10),0,1);a=1-green
    if name in('ring','badge'):   # the generator's sparkle lies on the green beside the ring
        m=Image.new('L',(c.shape[1],c.shape[0]),0);d=ImageDraw.Draw(m);d.ellipse((1,1,351,351),fill=255);d.polygon([(286,209),(356,231),(338,287),(294,330),(231,356),(205,296)],fill=255)
        a=a*(np.asarray(m)>0)
    a=np.where(a<0.06,0,a);rgb=np.clip((c-(1-a[...,None])*back)/np.maximum(a,0.05)[...,None],0,255)
    rgb[...,1]=np.minimum(rgb[...,1],np.maximum(rgb[...,0],rgb[...,2])+4)   # 남은 초록 물
    pre=np.dstack([rgb*a[...,None],a*255])
    if name in('ring','badge'):pre=thin(pre,name)
    out=np.dstack([np.asarray(Image.fromarray(pre[...,i].astype('float32')).resize(size,Image.LANCZOS)) for i in range(4)])
    return np.clip(out+0.5,0,255).astype('uint8')   # 알파를 곱한 색
# ---- 테두리(frame)와 버튼 아이콘(parts3; 버튼 바탕과 스크롤은 원작 게임 파일의 그림을 쓴다). 크기는 화면 단위의 두 배: 테두리 폭 429 -> 858.
size=lambda a,w,h:np.dstack([np.asarray(Image.fromarray(a[...,i].astype('float32')).resize((w,h),Image.LANCZOS)) for i in range(a.shape[2])])
solid=lambda a:np.clip(np.dstack([a,np.full(a.shape[:2],255.0)])+0.5,0,255).astype('uint8')
fr=load('frame.webp')[:,62:1438];FW=858;q=FW/fr.shape[1]
def title():   # 글자가 없는 양 끝(모서리 무늬 포함)은 그대로, 그 안쪽 나뭇결만 가운데까지 늘이고 만나는 곳을 섞는다
    a=fr[62:232];h=round(a.shape[0]*q);e=round(138*q);half=FW//2+30
    L=np.hstack([size(a[:,:138],e,h),size(a[:,138:378],half-e,h)]);R=np.hstack([size(a[:,1000:1238],half-e,h),size(a[:,1238:],e,h)])
    f=np.linspace(0,1,60)[None,:,None];return solid(np.hstack([L[:,:half-60],L[:,half-60:]*(1-f)+R[:,:60]*f,R[:,60:]]))
def body():return solid(size(np.repeat(np.median(fr[1613:1633],axis=0)[None],8,axis=0),FW,8))   # 위아래로 늘여 쓰는 띠
def base():   # 오른쪽 아래에는 생성기 표식이 있어 왼쪽을 뒤집어 쓴다
    a=fr[1862:1938].copy();mid=np.median(fr[1862:1938,90:600],axis=1);mid[:20]=np.median(fr[1613:1633,600:700],axis=(0,1));a[:20,85:]=mid[:20,None];a[:,90:]=mid[:,None]
    a[:,-90:]=a[:,:90][:,::-1];return solid(size(a,FW,round(a.shape[0]*q)))
btn=load('parts3.webp');bg=np.array([0.,255.,3.])
def key(box):
    x0,y0,x1,y1=box;c=btn[y0:y1,x0:x1];g=np.clip((c[...,1]-np.maximum(c[...,0],c[...,2])-10)/242,0,1);a=1-g;a=np.where(a<0.06,0,a)
    rgb=np.clip((c-(1-a[...,None])*bg)/np.maximum(a,0.05)[...,None],0,255);rgb[...,1]=np.minimum(rgb[...,1],np.maximum(rgb[...,0],rgb[...,2])+4);return np.dstack([rgb*a[...,None],a*255])
done8=lambda a:np.clip(a+0.5,0,255).astype('uint8')
def icon(*box):
    a=key(box);k=min(120/a.shape[1],96/a.shape[0]);w,h=round(a.shape[1]*k),round(a.shape[0]*k);o=np.zeros((96,120,4),'uint8');o[(96-h)//2:(96-h)//2+h,(120-w)//2:(120-w)//2+w]=done8(size(a,w,h));return o
imgs=[(n,cut(n,b,s)) for n,b,s in PARTS]+[('title',title()),('body',body()),('base',base()),
      ('form',icon(74,1108,431,1400)),('undo',icon(594,1122,896,1386))]
for i,(n,im) in enumerate(imgs):imgs[i]=(n,np.dstack([np.minimum(im[...,:3],im[...,3:]),im[...,3]]))
raw=b''.join(im.tobytes() for _,im in imgs);z=zlib.compress(raw,9);z+=b'\0'*(-len(z)%4);v=struct.unpack('<%dI'%(len(z)//4),z)
L=['// Generated by tools/gen_group_board_art.py from tools/group_board_art/ (user art, 2026-12-24). Do not edit by hand.','#pragma once','namespace group_board_art {',
   'struct Part {int w,h;unsigned at;};   // at = first byte in the unpacked R, G, B, A picture bytes (colours multiplied by alpha)','enum {'+','.join('k'+n.capitalize() for n,_ in imgs)+',kParts};','inline constexpr Part kPart[kParts]={']
at=0
for n,im in imgs:L.append('    {%d,%d,%d},   // %s'%(im.shape[1],im.shape[0],at,n));at+=im.size
L+=['};','inline constexpr unsigned kBytes=%d,kPacked=%d;'%(at,len(z)),'inline const unsigned kData[%d]={   // zlib, little endian, in decimal (check_addresses reads hex)'%len(v)]
for i in range(0,len(v),16):L.append(','.join('%du'%x for x in v[i:i+16])+',')
with open(os.path.join(here,'..','src','group_board_art.h'),'w',encoding='utf8',newline='\n') as f:f.write('\n'.join(L+['};','}'])+'\n')
print(at,'->',len(z))
if len(sys.argv)>1:
    s=Image.new('RGB',(1300,1000),(96,84,150));x=y=4;line=0
    for n,im in imgs:
        f=im[...,:3].astype(float)*255/np.maximum(im[...,3:],1);p=Image.fromarray(np.dstack([np.clip(f,0,255),im[...,3]]).astype('uint8'),'RGBA')
        if x+p.width>1296:x=4;y+=line+4;line=0
        s.paste(p,(x,y),p);x+=p.width+4;line=max(line,p.height)
    s.save(sys.argv[1])
