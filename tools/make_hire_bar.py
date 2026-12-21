"""title1217-11: the picture of the 「개성 수」 bar in the 고용무장 편집기 (src/native_hire_window.inl bar()).

  python tools/make_hire_bar.py <out.bc3z> [--sheet <png>] [--preview <png>]      (needs PIL + numpy)

Source = two pictures the user had an image model paint (development/proposals/hire_bar/bar.webp and marker.webp on flat magenta, PROMPT.md).
This tool takes the magenta away, cuts them to the sizes of HIRE_ART without stretching the gold lines, turns the gray silk inside the bar
into a see-through weave (the plain fills lie below it and move), and writes one 2048 x 256 BC3 sheet, zlib;
tools/build_native_panels.py (no PIL) puts it into the record of the unused item picture 148."""
import sys
import zlib
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter
sys.path.insert(0,str(Path(__file__).resolve().parent))
from make_award_back import bc3
from build_native_panels import HIRE_ART, HIRE_SHEET, HIRE_BAR_W, HIRE_BAR_H, HIRE_EDGE_X, HIRE_EDGE_Y
SRC=Path(__file__).resolve().parents[1]/'development/proposals/hire_bar'
BAR,HOLE=(54,81,1947,319),(86,113,1915,288)      # outer box and the silk inside the gold lines, in bar.webp
TAG,SHAFT,TIP=(115,119,1086,714),(760,1770),(1770,1882)   # the plate with its point; needle rows, in marker.webp
NEEDLE_X=(558,642)
SILK=(232,214,178)                               # colour of the weave over the fills
FILLS=((66,62,60),(94,70,50),(132,100,58),(116,44,34))   # none / 1 / 2 / 3 traits: ink, dark brown, bronze, dark red (user 「너무 색깔이 알록달록하면 조금 그래」)
def keyed(path):   # magenta away: float RGBA, premultiplied
    a=np.asarray(Image.open(path).convert('RGB')).astype(float)
    k=np.clip((np.minimum(a[...,0],a[...,2])-a[...,1])/250,0,1);k[k<.10]=0;k[k>.85]=1
    c=np.clip(a-k[...,None]*np.array((255,0,255)),0,255);c=np.minimum(c,(1-k[...,None])*255);return np.dstack((c,(1-k)*255))
def size(a,w,h):
    w,h=int(round(w)),int(round(h))
    return np.stack([np.asarray(Image.fromarray(a[...,k].astype('float32'),'F').resize((w,h),Image.LANCZOS if w<a.shape[1] or h<a.shape[0] else Image.BICUBIC)) for k in range(4)],2).clip(0,255)
def image(a):   # premultiplied floats -> straight RGBA
    out=a.copy();out[...,:3]=out[...,:3]*255/np.maximum(out[...,3:],1);return Image.fromarray(out.clip(0,255).round().astype('uint8'),'RGBA')
def fit(a,w,h,scale,cols,rows):   # like a nine-slice: the named column and row bands take up the difference, all else keeps one scale
    def along(a,axis,total,bands):
        n=a.shape[axis];fixed=n-sum(b-c for c,b in bands);left=total/scale-fixed;assert left>0,(axis,left);parts=[];at=0
        for c,b in bands:
            keep=np.take(a,range(at,c),axis);mid=np.take(a,range(c,b),axis);want=left/len(bands)
            parts+=[keep,size(mid,want,a.shape[0]) if axis==1 else size(mid,a.shape[1],want)];at=b
        return np.concatenate(parts+[np.take(a,range(at,n),axis)],axis)
    return size(along(along(a,1,w,cols),0,h,rows),w,h)
def frame_piece(w,h):
    a=keyed(SRC/'bar.webp');x0,y0,x1,y1=HOLE;s=a[y0:y1,x0:x1,:3];light=s.mean(2)
    soft=np.asarray(Image.fromarray(light.round().astype('uint8')).filter(ImageFilter.GaussianBlur(60))).astype(float)
    ink=np.clip((light-soft)*4.2+8,0,72)                       # the clouds and the cloth, freed from the picture's own light and shade
    hh,ww=light.shape;y,x=np.mgrid[0:hh,0:ww];corner=(np.minimum(x,ww-1-x)<30)&(np.minimum(y,hh-1-y)<30)
    solid=corner&((s[...,0]-s[...,2]>38)|(light<84));solid=np.asarray(Image.fromarray(solid.astype('uint8')*255).filter(ImageFilter.MaxFilter(3)))>0   # the knots reach into the silk
    edge=np.minimum(np.minimum(x,ww-1-x),np.minimum(y,hh-1-y));dark=np.clip(1-edge/16,0,1)**1.6*150        # shade under the gold line
    al=ink/255;over=np.dstack((np.array(SILK)*al[...,None],ink));over=over*(1-dark[...,None]/255)+np.dstack((np.zeros_like(s),dark))
    a[y0:y1,x0:x1]=np.where(solid[...,None],a[y0:y1,x0:x1],over);a=a[BAR[1]:BAR[3],BAR[0]:BAR[2]]
    n=a.shape[1];return image(fit(a,w,h,(h-0)/a.shape[0],((int(n*.40),int(n*.60)),),((a.shape[0]//2-20,a.shape[0]//2+20),)))
def lit(im,blur):   # the same piece in brighter light with a thin warm rim
    a=np.asarray(im).astype(float);a[...,:3]=np.clip(a[...,:3]*(1.24,1.16,1.12)+4,0,255);im2=Image.fromarray(a.round().astype('uint8'),'RGBA')
    g=Image.new('RGBA',im.size,(246,214,140,0));g.putalpha(im.getchannel('A').filter(ImageFilter.GaussianBlur(blur)).point(lambda v:int(v*.75)));g.alpha_composite(im2);return g
def padded(im,w,h,x,y):out=Image.new('RGBA',(w,h),(0,0,0,0));out.paste(im,(x,y));return out
def shade(im):
    g=Image.new('RGBA',im.size,(0,0,0,0));g.putalpha(im.getchannel('A').filter(ImageFilter.GaussianBlur(1.4)).point(lambda v:int(v*.6)));g.alpha_composite(im);return g
def tag_piece(w,h):
    a=keyed(SRC/'marker.webp')[TAG[1]:TAG[3],TAG[0]:TAG[2]]
    return padded(image(fit(a,w-6,h-3,.16,((60,390),(581,911)),((60,460),))),w,h,3,2)   # 3 px of room for the rim
def needle_piece(w,h):
    a=keyed(SRC/'marker.webp')[:,NEEDLE_X[0]:NEEDLE_X[1]];k=.17;tip=a[TIP[0]:TIP[1]];wide=round(a.shape[1]*k);th=round(tip.shape[0]*k)
    body=size(a[SHAFT[0]:SHAFT[1]],wide,h-th-3);return padded(image(np.concatenate((body,size(tip,wide,th)))),w,h,(w-wide)//2,0)
def fill_piece(w,h,c):
    y=np.interp(np.linspace(0,1,h),(0,.15,.5,1),(.80,1.06,1.0,.70))[:,None,None]
    return Image.fromarray(np.dstack((np.repeat(y,w,1)*np.array(c),np.full((h,w),255.))).clip(0,255).round().astype('uint8'),'RGBA')
def shine_piece(w,h):
    x=np.linspace(-1,1,w)[None,:];y=np.linspace(-.28,.28,h)[:,None];a=np.exp(-((x+y)/.22)**2)*34*(1-x*x).clip(0)
    return Image.fromarray(np.dstack((np.full((h,w),255.),np.full((h,w),240.),np.full((h,w),205.),a)).round().astype('uint8'),'RGBA')
def bc3a(rgba):   # make_award_back's colour blocks with a real alpha block (8 levels between the block's ends)
    h,w,_=rgba.shape;rgb=rgba[...,:3].copy();out=np.frombuffer(bc3(rgb),'u1').reshape(-1,16).copy()
    a=rgba[...,3].reshape(h//4,4,w//4,4).transpose(0,2,1,3).reshape(-1,16).astype(int);hi,lo=a.max(1),a.min(1)
    same=hi==lo;span=np.where(same,1,hi-lo)[:,None];t=np.rint((hi[:,None]-a)*7/span).astype(int)   # 0 = hi .. 7 = lo
    code=np.where(t==0,0,np.where(t==7,1,t+1)).astype(np.uint64);code[same]=0
    bits=(code<<(3*np.arange(16,dtype=np.uint64))).sum(1)
    out[:,0]=hi;out[:,1]=lo
    for k in range(6):out[:,2+k]=((bits>>np.uint64(8*k))&np.uint64(255)).astype('u1')
    return out.tobytes()
def sheet():
    make={'frame':frame_piece,'needle':lambda w,h:shade(needle_piece(w,h)),'needle_lit':lambda w,h:lit(needle_piece(w,h),2.2),
          'tag':lambda w,h:shade(tag_piece(w,h)),'tag_lit':lambda w,h:lit(tag_piece(w,h),1.6),'shine':shine_piece}
    for k,c in enumerate(FILLS):make['fill%d'%k]=lambda w,h,c=c:fill_piece(w,h,c)
    im=Image.new('RGBA',HIRE_SHEET,(0,0,0,0))
    for name,(x,y,w,h) in HIRE_ART.items():
        p=make[name](w,h);assert p.size==(w,h),(name,p.size,(w,h));im.paste(p,(x,y))
    return im
def bleed(im):   # transparent pixels take the colour near them, so the filter and the block colours draw no dark edge
    a=np.asarray(im).astype(float).copy();m=a[...,3]>8;c=a[...,:3]*m[...,None];n=m.astype(float)
    for _ in range(6):
        cs=sum(np.roll(c,s,(0,1)) for s in ((0,1),(0,-1),(1,0),(-1,0)));ns=sum(np.roll(n,s,(0,1)) for s in ((0,1),(0,-1),(1,0),(-1,0)))
        new=(n==0)&(ns>0);c[new]=cs[new]/ns[new][...,None];n[new]=1
    a[...,:3]=np.where(m[...,None],a[...,:3],c);return a.clip(0,255).round().astype('uint8')
def preview(im,path,cuts=(16,59,79),held=1):
    W,H=1280,260;out=Image.new('RGBA',(W,H),(38,30,26,255));p=lambda n:im.crop((HIRE_ART[n][0],HIRE_ART[n][1],HIRE_ART[n][0]+HIRE_ART[n][2],HIRE_ART[n][1]+HIRE_ART[n][3]))
    x0,y0=76,90;c=(0,)+cuts+(100,);at=lambda v:x0+HIRE_BAR_W*v//100
    for k in range(4):
        if at(c[k+1])>at(c[k]):out.alpha_composite(p('fill%d'%k).resize((at(c[k+1])-at(c[k]),HIRE_BAR_H)),(at(c[k]),y0))
    out.alpha_composite(p('frame'),(x0-HIRE_EDGE_X,y0-HIRE_EDGE_Y));out.alpha_composite(p('shine'),(800,y0))
    for k,v in enumerate(cuts):
        a=p('needle_lit' if k==held else 'needle');b=p('tag_lit' if k==held else 'tag')
        out.alpha_composite(a,(at(v)-a.width//2,y0-HIRE_EDGE_Y));out.alpha_composite(b,(at(v)-b.width//2,y0-HIRE_EDGE_Y-b.height))
    out.convert('RGB').save(path)
def main():
    opt=lambda n:sys.argv[sys.argv.index(n)+1] if n in sys.argv else None
    im=sheet()
    if opt('--sheet'):im.save(opt('--sheet'))
    blocks=bc3a(bleed(im));assert len(blocks)==HIRE_SHEET[0]*HIRE_SHEET[1];Path(sys.argv[1]).write_bytes(zlib.compress(blocks,9))
    if opt('--preview'):preview(im,opt('--preview'))
if __name__=='__main__':main()
