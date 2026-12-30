"""What the game's own windows are made of, for 「얼굴 맞추기」 of the scenario editor (edui1227): every picture a window is drawn with, as "this part of that texture, there".
  uv run --no-project --with pillow --with numpy python -X utf8 tools/editor_faces/record.py [--write] [--pictures <folder>]
--write makes src/scenario_editor_face_screens.inl; --pictures paints the nine for tools/editor_faces/compare.py.
The drawing itself is the UI explorer's (tools/ui_explorer, its model.pkl is only read); here its brush is watched. No picture leaves the game folder: the table holds places and numbers."""
import collections,pickle,re,sys
from pathlib import Path
import numpy as np
from PIL import Image
ROOT=Path(__file__).resolve().parents[2]; sys.path.insert(0,str(ROOT/'tools/ui_explorer')); sys.path.insert(0,str(ROOT/'tools'))
import build,draw,res
from build import Screen
# name, key of the screen, face size, [(layout, nodes)], ground, the part that is shown (1920 x 1080)
SCREENS=[
 ('격파','own_36AEA1','L',[('00_86_00_01_butai_direct_gekiha~100',[1])],'map',None),
 ('세력 선택','02_04_00_offset_02+02_03_01_seiryoku_sel_pk_kr_cn','L',[('02_03_01_seiryoku_sel_pk_kr_cn',[3])],'dark',None),
 ('시정','06_04_01_seihu_pk','L',[('06_04_01_seihu_pk',[2])],'dark',None),
 ('무장상세','11_01_02_00_info_busho0_cn','M',[('cmn_ani_chara_3parts_cn',None)],'map',None),
 ('보고','state_CReportDisplayState','M',[('cmn_ani_chara_3parts_cn',None)],'map',None),
 ('신무장 편집','state_CNewPersonEditState','M',[('cmn_ani_chara_3parts_cn',None)],'dark',None),
 ('출진','06_01_01_unit_setup+','S',[('06_01_01_unit_setup_tab1_offset_01_pk',[3])],'map',(790,100,1080,608)),
 ('부대 요약','own_9186A0','S',[('00_82_03_sum_butai_offset_01',[1])],'map',(0,262,960,540)),
 ('둥근 얼굴','02_04_00_offset_02+02_03_01_seiryoku_sel_pk_kr_cn','S',[('02_03_01_seiryoku_sel_offset_00',None)],'dark',(40,640,640,360)),
]
SIZE={'L':(1024,1024),'M':(636,900),'S':(484,512)}
class Cmd:
    change=999   # one stroke: src (texture, page, x0,y0,x1,y1 in pixels; x0>x1 is mirrored), tint of 4 parts, box, how, clip, quad (turned: the four corners), or a text or a shape
    def __init__(s,**k): s.src=None; s.tint=(1.,1.,1.,1.); s.box=None; s.how='over'; s.clip=None; s.turn=None; s.text=None; s.poly=None; s.round=False; s.img=None; s.__dict__.update(k)
LOG=[]; ON=[False]; PART=[(0,0,1920,1080)]
I=Image.Image; _crop,_paste,_copy,_trans,_conv,_resize,_transform,_putalpha,_ac,_rot=I.crop,I.paste,I.copy,I.transpose,I.convert,I.resize,I.transform,I.putalpha,I.alpha_composite,I.rotate
def moved(r,p):
    if p: r.prov=p
    return r
def crop(s,box=None):
    r=_crop(s,box); p=getattr(s,'prov',None)
    if p and box:
        k,pg,x0,y0,x1,y1=p[0]; w,h=s.size; r.prov=((k,pg,x0+(x1-x0)*box[0]/w,y0+(y1-y0)*box[1]/h,x0+(x1-x0)*box[2]/w,y0+(y1-y0)*box[3]/h),)+p[1:]
    if getattr(s,'canvas',None): r.part_of=(s.canvas,tuple(box))
    return r
def transpose(s,m):
    r=_trans(s,m); p=getattr(s,'prov',None)
    if p: k,pg,x0,y0,x1,y1=p[0]; r.prov=((k,pg,x1,y0,x0,y1) if m==Image.FLIP_LEFT_RIGHT else (k,pg,x0,y1,x1,y0),)+p[1:]
    return r
N=[0]
def canvas(im): N[0]+=1; im.canvas=N[0]; return im
def copy(s):
    r=_copy(s); moved(r,getattr(s,'prov',None))
    if getattr(s,'canvas',None): canvas(r)
    return r
def paste(s,im,box=None,mask=None):
    p=getattr(im,'part_of',None)
    if ON[0] and getattr(s,'canvas',None) and p:   # a window drawn beside and cut to a frame
        for c in LOG:
            if c.img==p[0]: b=p[1]; q=c.clip; c.clip=b if not q else (max(b[0],q[0]),max(b[1],q[1]),min(b[2],q[2]),min(b[3],q[3])); c.img=s.canvas
    return _paste(s,im,box,mask)
def rotate(s,*a,**k):
    r=_rot(s,*a,**k)
    if getattr(s,'canvas',None): print('  a turned window is taken straight'); r.whole_of=s.canvas
    return r
def comp(s,im,*a,**k):
    if ON[0] and getattr(im,'whole_of',None):
        for c in LOG:
            if c.img==im.whole_of: c.img=s.canvas
    return _ac(s,im,*a,**k)
I.crop,I.transpose,I.copy,I.paste,I.rotate,I.alpha_composite=crop,transpose,copy,paste,rotate,comp
I.convert=lambda s,*a,**k:moved(_conv(s,*a,**k),getattr(s,'prov',None)); I.resize=lambda s,*a,**k:moved(_resize(s,*a,**k),getattr(s,'prov',None))
def putalpha(s,a):   # the round frame of a ruler: where its circle lies in the picture, in parts of it
    b=a.getbbox() if isinstance(a,Image.Image) and getattr(s,'prov',None) else None; r=_putalpha(s,a)
    if b: s.round_=(b[0]/a.width,b[1]/a.height,b[2]/a.width,b[3]/a.height)
    return r
I.putalpha=putalpha
_sprite=res.sprite
def source(name,near):
    if '@' in name: return None
    c=res.IDX.get('kr_'+name) or res.IDX.get(name)
    if not c: return None
    k,s=next((x for x in reversed(c) if x[0] in near),c[-1])
    if k not in res.TEX: return None
    im=res._page(res.TEX[k],s['page']); u=s['uv']; return (res.TEX[k],s['page'],round(min(u[0::2])*im.width),round(min(u[1::2])*im.height),round(max(u[0::2])*im.width),round(max(u[1::2])*im.height))
FACE={}
def sprite(name,near=frozenset()):
    if name.startswith('face_zz_'): w,h=SIZE[name[-1]]; im=Image.new('RGBA',(w,h),(255,0,255,255)); im.prov=(('FACE',0,0,0,w,h),(1.,)*4); return im
    im=_sprite(name,near)
    if im is None: return None
    if '@' in name:
        n,k=name.split('@'); p=source(n,near); h=p[5]-p[3]; k=int(k); im=_copy(im); im.prov=((p[0],p[1],p[2]+(k-1)*h,p[3],p[2]+k*h,p[5]),(1.,)*4); return im
    p=source(name,near); im=_copy(im); im.name_=name
    im.prov=((p or ('NAME:'+name,0,0,0,*im.size)),(1.,)*4); return im
res.sprite=sprite
_tint=draw.tint
def tint(im,cols,alpha):
    r=_tint(im,cols,alpha)
    if r is not im and getattr(im,'prov',None): c=[sum(q[i] for q in cols)/4/255 for i in range(4)]; t=im.prov[1]; r.prov=(im.prov[0],(t[0]*c[0],t[1]*c[1],t[2]*c[2],t[3]*c[3]*alpha))
    if getattr(im,'round_',None): r.round_=im.round_
    return r
draw.tint=tint
_put=draw.put; QUIET=[0]
def put(img,im,x,y,w,h,how='over'):
    if ON[0] and not QUIET[0] and how!='skip' and w>0 and h>0 and w<=6000 and h<=6000:
        if not getattr(img,'canvas',None): canvas(img)
        p=getattr(im,'prov',None)
        if p is None and im.size==(8,8): c=im.getpixel((0,0)); p=(('FLAT',0,0,0,1,1),tuple(v/255 for v in c))
        LOG.append(Cmd(src=p and p[0],tint=p[1] if p else (1.,)*4,box=(x,y,w,h),how=how,img=img.canvas,size=im.size))
    if ON[0] and not QUIET[0] and LOG and LOG[-1].img==getattr(img,'canvas',None) and how in('over','add'):   # what does it change?
        c=LOG[-1]; c.round=getattr(im,'round_',None); b=(max(0,int(x)-1,PART[0][0]),max(0,int(y)-1,PART[0][1]),min(img.width,int(x+w)+2,PART[0][2]),min(img.height,int(y+h)+2,PART[0][3]))
        if b[0]<b[2] and b[1]<b[3]:
            old=np.asarray(_crop(img,b)).astype(int); _put(img,im,x,y,w,h,how); new=np.asarray(_crop(img,b)).astype(int)
            c.change=int(np.abs(old*[1,1,1,0]*old[...,3:]//255-new*[1,1,1,0]*new[...,3:]//255).max()+np.abs(old[...,3]-new[...,3]).max()); return
        c.change=0
    _put(img,im,x,y,w,h,how)
draw.put=put
_write=draw.write
def write(img,s,x,y,w,h,size,cols,align,valign):
    if ON[0]:
        if not getattr(img,'canvas',None): canvas(img)
        t=draw.plain(s.replace('\r',''))
        if '\n' not in t and w>0 and h>=2*size and res.text_width(t,size)>1.5*w:   # the lines a paragraph is set in (draw.write)
            out,line='',''
            for word in re.findall(r'\S+\s*|\s+',t):
                if line and res.text_width(line+word.rstrip(),size)>w: out+=line+'\n'; line=''
                line+=word
            t=out+line
        LOG.append(Cmd(text=t,box=(x,y,w,h),size=size,tint=tuple((cols[0][i]+cols[1][i])/510 for i in range(4)),low=tuple((cols[2][i]+cols[3][i])/510 for i in range(4)),align=align,valign=valign,img=img.canvas))
    QUIET[0]+=1
    try: return _write(img,s,x,y,w,h,size,cols,align,valign)
    finally: QUIET[0]-=1
draw.write=write
_turned=draw.turned
def turned(img,im,X,Y,W,H,p,M,at,how):
    if ON[0]:
        if not getattr(img,'canvas',None): canvas(img)
        q=getattr(im,'prov',None)
        if getattr(im,'canvas',None):   # nine slices drawn beside, then turned as one
            for c in LOG:
                if c.img==im.canvas: c.img=img.canvas; b=c.box; c.box=(b[0]+X,b[1]+Y,b[2],b[3]); c.turn=(M,at,(X+(p>>4)*.5*W,Y+(p&15)*.5*H)); c.how=how
        else: LOG.append(Cmd(src=q and q[0],tint=q[1] if q else (1.,)*4,box=(X,Y,W,H),turn=(M,at,(X+(p>>4)*.5*W,Y+(p&15)*.5*H)),how=how,img=img.canvas))
    QUIET[0]+=1
    try: return _turned(img,im,X,Y,W,H,p,M,at,how)
    finally: QUIET[0]-=1
draw.turned=turned
_wedge=draw.wedge
def wedge(im,deg): r=_wedge(im,deg); r.round_=None; r.deg=deg; moved(r,getattr(im,'prov',None)); return r
draw.wedge=wedge
_pent=draw.pentagon
def pentagon(img,P,c,al):
    if ON[0]:
        if not getattr(img,'canvas',None): canvas(img)
        LOG.append(Cmd(poly=P,tint=(c[0]/255,c[1]/255,c[2]/255,c[3]/255*al),box=(0,0,0,0),img=img.canvas))
    QUIET[0]+=1
    try: return _pent(img,P,c,al)
    finally: QUIET[0]-=1
draw.pentagon=pentagon
def paint(s):
    LOG.clear(); ON[0]=True; img=canvas(Image.new('RGBA',(1920,1080),(0,0,0,0)))
    for r in s.roots:
        if not r.get('off'): draw.window(img,r['objs'],0,0,0,None,[])
    for h in s.hits:
        if h.get('skin') and h['obj'] is None and not h.get('ghost') and not(not h.get('text') and h['skin'].startswith(('cmn_btn_pulldown','cmn_btn_hanyou'))): draw.button(img,dict(skin=h['skin'],box=h['box'],text=h.get('text') or None),0,0,report=[])
    ON[0]=False; lost=[c for c in LOG if c.img!=img.canvas]; return img,[c for c in LOG if c.img==img.canvas],len(lost)
def screen(screens,key,spots):
    for k in [k for k in screens if k==key] or [k for k in screens if k.startswith(key) and '#' not in k]:
        s=screens[k]; hit=[]
        for l,nodes in spots:
            o=next((o for r in s.roots if not r.get('off') for o in r['objs'] if o['layout']==l),None)
            if o: hit.append((o,nodes or [n for n,p in o['pics'].items() if str(p).startswith('face_')]))
        if hit: return k,s,hit
    return None,None,[]
def record():
    screens,_=pickle.loads((res.OUT/'model.pkl').read_bytes()); out=[]
    for name,key,kind,spots,ground,part in SCREENS:
        k,s,hit=screen(screens,key,spots)
        if not s: raise SystemExit('no such screen: '+name)
        for o,nodes in hit: o['hidden']=[n for n in o.get('hidden') or () if n not in nodes]
        o,nodes=hit[0]; keep=o.get('pics'); o['pics']={**(keep or {}),**{n:'face_zz_'+kind for n in nodes}}
        P=part or(0,0,1920,1080); PART[0]=(P[0],P[1],P[0]+P[2],P[1]+P[3]); img,cmds,lost=paint(s); o['pics']=keep; out.append((name,kind,ground,part or(0,0,1920,1080),img,cmds,lost))
    return out
def tidy(name,cmds):
    """the strokes a window needs. The parts of a talking face (three over each other, once more through a mask) are one picture; of the round frame of a ruler, which lies there in all its states, the resting one stays"""
    F=[k for k,c in enumerate(cmds) if c.src and c.src[0]=='FACE']
    if F: last=F[-1]; cut=set(range(F[0]+1,last+1))
    if name=='둥근 얼굴' and len(F)>1: cut=set(range(F[0]+2,last+3))|{k for k,c in enumerate(cmds[:F[0]]) if c.src and c.src[2:]==(0,0,484,512) and not c.round}
    P=PART[0]; out=[]; had=set()
    for k,c in enumerate(cmds):
        if k in cut or c.how not in('over','add'): continue
        if c.src is None and c.text is None and not c.poly: raise SystemExit('a picture from nowhere: %s %s'%(name,c.box))
        if c.src and c.src[0]==0x67e5b8bf and c.src[4]-c.src[2]==108 and c.src[2:4]!=(0,0): continue   # the other states of a ruler's frame
        if c.round and c.src[0]!='FACE':
            if c.box in had: continue
            had.add(c.box)
        if c.src and c.src[0]!='FACE' and (c.change<=6 or c.tint[3]<.01): continue
        if c.text is not None and (not c.text.strip() or c.box[0]>P[2] or c.box[1]>P[3] or c.box[0]+c.box[2]<P[0] or c.box[1]+c.box[3]<P[1]): continue
        out.append(c)
    return out
GROUND={'map':1,'dark':0}
def q4(v): return round(v*4)
def rows(R):
    """the table in the words of src/scenario_editor_face_screens.h"""
    tex=[]; strokes=[]; more=[]; words=[]; looks=[]
    def color(t): return ''.join('%02X'%max(0,min(255,round(v*255))) for v in t)
    for name,kind,ground,part,img,cmds,lost in R:
        PART[0]=(part[0],part[1],part[0]+part[2],part[1]+part[3]); T=tidy(name,cmds); first=len(strokes); face=None
        for c in T:
            x,y,w,h=c.box; X,Y=round(x),round(y); box=(X,Y,round(x+w)-X,round(y+h)-Y); extra=-1; how=1 if c.how=='add' else 0
            if c.text is not None:
                words.append((c.text,round(c.size*4),c.align,c.valign,color(c.low))); strokes.append((-2,len(words)-1,0,0,0,*(q4(v) for v in(x,y,w,h)),color(c.tint),0,-1)); continue
            if c.poly:
                P=[q4(v) for p in c.poly for v in p]; P+=P[-2:]*(6-len(P)//2); more.append(tuple(P[:12])); strokes.append((-3,len(c.poly),0,0,0,0,0,0,0,color(c.tint),0,len(more)-1)); continue
            if c.turn:
                (a,b,cc,d),at,o=c.turn; f=lambda u,v:(at[0]+a*(u-o[0])+b*(v-o[1]),at[1]+cc*(u-o[0])+d*(v-o[1])); how|=2; more.append(tuple(q4(v) for p in(f(x,y),f(x+w,y),f(x,y+h)) for v in p)+(0,)*6); extra=len(more)-1
            elif c.round:
                e=c.round; how|=4; more.append(tuple(q4(v) for v in(box[0]+e[0]*box[2],box[1]+e[1]*box[3],box[0]+e[2]*box[2],box[1]+e[3]*box[3]))+(0,)*8); extra=len(more)-1
            if c.src[0]=='FACE':
                if face is not None: raise SystemExit('two faces: '+name)
                face=len(strokes); strokes.append((-1,*(round(v) for v in c.src[2:]),*box,color(c.tint),how,extra)); continue
            k=c.src[:2]
            if k not in tex: tex.append(k)
            strokes.append((tex.index(k),*(round(v) for v in c.src[2:]),*box,color(c.tint),how,extra))
        looks.append((name,'LMS'.index(kind),GROUND[ground],part,first,len(strokes)-first,face-first))
    return tex,strokes,more,words,looks
def cpp(s): return 'L"'+s.replace('\\','\\\\').replace('"','\\"').replace('\n','\\n')+'"'
def emit(R):
    tex,strokes,more,words,looks=rows(R); o=['// Made by tools/editor_faces/record.py --write (edui1227). Do not edit. Nine windows of the game as strokes: which part of which picture of the game goes where. No picture is in here.']
    o.append('static const Page pages[]={'+','.join('{0x%08Xu,%d}'%k for k in tex)+'};')
    o.append('static const short more[][12]={\n'+'\n'.join('    {'+','.join(map(str,m))+'},' for m in more)+'\n};')
    o.append('static const Words words[]={\n'+'\n'.join('    {%s,%d,%d,%d,0x%su},'%(cpp(w[0]),*w[1:]) for w in words)+'\n};')
    o.append('static const Stroke strokes[]={'); line='   '
    for s in strokes:
        q=' {%s,0x%su,%d,%d},'%(','.join(map(str,s[:9])),*s[9:])
        if len(line)+len(q)>210: o.append(line); line='   '
        line+=q
    o+=[line,'};','static const Look looks[]={']
    o+=['    {%s,%d,%s,{%d,%d,%d,%d},%d,%d,%d},'%(cpp(n),k,'true' if g else 'false',*p,a,c,f) for n,k,g,p,a,c,f in looks]; o.append('};')
    return '\n'.join(o)+'\n'
OUT=ROOT/'src/scenario_editor_face_screens.inl'
def pictures(R,to):
    """what the UI explorer paints, the face a flat violet: only for the comparison on this PC, the game's art stays out of git"""
    to=Path(to); to.mkdir(parents=True,exist_ok=True)
    for n,(name,kind,ground,part,img,cmds,lost) in enumerate(R): img.crop((part[0],part[1],part[0]+part[2],part[1]+part[3])).save(to/('%d.png'%n))
if __name__=='__main__':
    R=record()
    for name,kind,ground,part,img,cmds,lost in R:
        PART[0]=(part[0],part[1],part[0]+part[2],part[1]+part[3]); T=tidy(name,cmds); print(name,len(cmds),'->',len(T),'turned',sum(bool(c.turn) for c in T),'text',sum(c.text is not None for c in T),'round',sum(bool(c.round) for c in T))
    if '--write' in sys.argv: t=emit(R); OUT.write_text(t,encoding='utf-8',newline='\n'); print(OUT.name,len(t))
    if '--pictures' in sys.argv: pictures(R,sys.argv[sys.argv.index('--pictures')+1])
