# Writes src/scenario_editor_shapes.h (shape pictures, dial, knobs) and appends / refreshes the eight te1222 icons in src/scenario_editor_icons.h.
# uv run --no-project --with numpy --with pillow python -X utf8 development/proposals/terrain_v3/make_shapes.py
import base64,os,re,numpy as np
from PIL import Image
here=os.path.dirname(os.path.abspath(__file__));root=os.path.abspath(os.path.join(here,'..','..','..'))
def load(n):
    a=np.asarray(Image.open(os.path.join(here,n)).convert('RGB')).astype(float);h,w=a.shape[:2]
    r,g,b=a[...,0],a[...,1],a[...,2]
    m=np.clip((np.minimum(r,b)-g)/255,0,1)               # the share of magenta
    al=1-m;al=np.where(al<.12,0,np.where(al>.88,1,al))
    al[int(h*.87):,int(w*.92):]=0                          # the star of the picture maker
    rgb=np.clip((a-(1-al)[...,None]*np.array([255,0,255.]))/np.maximum(al,.02)[...,None],0,255)
    return rgb,al
def cut(rgb,al,box=None):
    if box:
        y0,y1,x0,x1=box;rgb,al=rgb[y0:y1,x0:x1],al[y0:y1,x0:x1]
    z,x=np.nonzero(al>.4);return rgb[z.min():z.max()+1,x.min():x.max()+1],al[z.min():z.max()+1,x.min():x.max()+1]
def fit(rgb,al,w,h,size=None):                               # centred, alpha-weighted
    sh,sw=al.shape;k=min(size or 9,w/sw,h/sh);nw,nh=max(1,round(sw*k)),max(1,round(sh*k))
    pm=[np.asarray(Image.fromarray((rgb[...,c]*al).astype('f4')).resize((nw,nh),Image.LANCZOS)) for c in range(3)]
    a=np.clip(np.asarray(Image.fromarray(al.astype('f4')).resize((nw,nh),Image.LANCZOS)),0,1)
    out=np.zeros((h,w,4));y,x=(h-nh)//2,(w-nw)//2
    out[y:y+nh,x:x+nw,:3]=np.clip(np.stack(pm,2)/np.maximum(a,.02)[...,None],0,255);out[y:y+nh,x:x+nw,3]=a*255
    return out
pics=[]
for n in ('shapes_a.webp','shapes_b.webp'):
    rgb,al=load(n);h,w=al.shape
    for k in range(8):
        r,c=divmod(k,4);q=cut(rgb,al,(r*h//2,(r+1)*h//2,c*w//4,(c+1)*w//4));pics.append(('shape%d'%len(pics),fit(*q,104,84,0.238)))
rgb,al=load('dial.webp');pics.append(('dial',fit(*cut(rgb,al),126,126)))
rgb,al=load('parts.webp');h,w=al.shape
g=lambda r,c:cut(rgb,al,(r*h//2,(r+1)*h//2,c*w//3,(c+1)*w//3))
pics+=[('knob',fit(*g(0,1),28,56)),('arrow',fit(*g(0,2),96,96)),('corner',fit(*g(1,0),64,64))]
o=['#pragma once','// Pictures of the terrain page (te1222): the 16 shapes in terrain_shape::Shape order, the direction dial, the slider knob, the arrow (it points up) and',
 '// the corner handle. RGB565 (low byte first) + alpha, base64, 4 letters a pixel. Written by development/proposals/terrain_v3/make_shapes.py: do not edit.',
 'namespace editor_shapes {','enum Picture:unsigned {Dial=16,Knob,Arrow,Corner,Count};','struct Art {int w,h;const char *px;};','static const Art art[Count]={']
sheet=Image.new('RGB',(8*112,430),(46,38,27))
for i,(n,p) in enumerate(pics):
    q=p.astype(int);v=((q[...,0]>>3)<<11)|((q[...,1]>>2)<<5)|(q[...,2]>>3)
    raw=np.stack([v&255,v>>8,q[...,3]],2).astype('u1').tobytes();s=base64.b64encode(raw).decode();assert len(s)<65000
    o.append('    {%d,%d,'%(p.shape[1],p.shape[0]));o+=['        "%s"'%s[k:k+200] for k in range(0,len(s),200)];o[-1]+='},'
    im=Image.fromarray(p.astype('u1'),'RGBA');sheet.paste(im,((i%8)*112+4,i//8*140+6),im)
o+=['};','}'];open(os.path.join(root,'src','scenario_editor_shapes.h'),'w',encoding='utf-8',newline='\n').write('\n'.join(o)+'\n')
# icons: 56 x 56 alpha, one hex digit a pixel
names=['Banner','ShapeHands','CellDetail','Cliff','JoinCells','GateFree','WaterDepth','Pattern']
rgb,al=load('icons.webp');h,w=al.shape
im=np.asarray(Image.open(os.path.join(here,'icons.webp')).convert('RGB')).astype(float);gold=np.array([228,195,120.]);mag=np.array([255,0,255.]);v=gold-mag
a=np.clip((np.clip(((im-mag)@v)/(v@v),0,1)-.5)/.42,0,1);a[int(h*.87):,int(w*.92):]=0
rows=[]
for k in range(8):
    r,c=divmod(k,4);q=a[r*h//2:(r+1)*h//2,c*w//4:(c+1)*w//4];z,x=np.nonzero(q>.3);q=q[z.min():z.max()+1,x.min():x.max()+1]
    if names[k]=='WaterDepth':                               # its lines are thin: thicker, so they stay at 32 pixels
        from PIL import ImageFilter
        q=np.asarray(Image.fromarray((np.pad(q,9)*255).astype('u1')).filter(ImageFilter.MaxFilter(13))).astype(float)/255
    m=max(q.shape);p=np.zeros((m,m));p[(m-q.shape[0])//2:(m-q.shape[0])//2+q.shape[0],(m-q.shape[1])//2:(m-q.shape[1])//2+q.shape[1]]=q
    i=Image.fromarray((p*255).astype('u1')).resize((56,56),Image.LANCZOS);t=''.join('%X'%round(e/17) for e in np.asarray(i).ravel())
    rows.append('\n'.join('    "%s"'%t[j:j+168] for j in range(0,len(t),168))+',');sheet.paste((231,193,119),(k*112+20,350),i)
p=os.path.join(root,'src','scenario_editor_icons.h');t=open(p,encoding='utf-8',newline='').read();nl='\r\n' if '\r\n' in t else '\n';t=t.replace('\r\n','\n')
t=re.sub(r',\n    // te1222:.*?Count\};',',Count};',t,flags=re.S);t=re.sub(r'\n    // te1222 icons\n.*?(?=\n\};)','',t,flags=re.S)
t=t.replace(',Count};',',\n    // te1222: the new terrain page, 세력, 주인 없는 관문\n    '+','.join(names)+',Count};');e=t.rindex('\n};');body=t[:e].rstrip()
body+='' if body.endswith(',') else ','
t=body+'\n    // te1222 icons\n'+'\n'.join(rows).rstrip(',')+t[e:]
open(p,'w',encoding='utf-8',newline='').write(t.replace('\n',nl));import sys
if len(sys.argv)>1:sheet.save(sys.argv[1])
