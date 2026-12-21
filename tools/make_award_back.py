"""title1217: the trade column's background of the 명품 board (src/native_awards.inl), from the user's picture.

  python tools/make_award_back.py <center_panel.webp> <out.bc3z> [--preview <png>]      (needs PIL + numpy)

The user's picture (1000 x 2000) has its ornament at half height; the board's divider lies at DIV_Y, so the ornament moves there.
The generator's sparkle mark in the lower right corner is covered with the mirrored lower left corner. Output: 512 x 1024
BC3, zlib; drawn 336 x 676 by the
layout node. tools/build_native_panels.py (no PIL) puts the blocks into the record of the unused item picture 149."""
import sys
import zlib
import numpy as np
from PIL import Image
DIV_REL=(320-60)/676          # BOARD DIV_Y inside the 676-tall middle frame (check_panel_pins compares)
def feather(h,w,r):
    y=np.minimum(np.arange(h)+1,np.arange(h)[::-1]+1)/r;x=np.minimum(np.arange(w)+1,np.arange(w)[::-1]+1)/r
    return np.clip(np.minimum.outer(y,np.ones(w))*np.minimum.outer(np.ones(h),x),0,1)[...,None]
def fill(a,x0,y0,x1,y1,r=12):     # a smooth patch between the rows just above and below, with the cloth's own grain
    top=a[y0-8:y0].mean(0)[x0:x1];bot=a[y1:y1+8].mean(0)[x0:x1];t=np.linspace(0,1,y1-y0)[:,None,None]
    h=y1-y0;src=a[y1+8:y1+8+h,x0:x1];k=np.ones(25)/25
    low=np.apply_along_axis(lambda v:np.convolve(np.pad(v,12,'edge'),k,'valid'),0,src)
    k2=np.ones(41)/41;sm=lambda row:np.stack([np.convolve(np.pad(row[:,c],20,'edge'),k2,'valid') for c in range(3)],1)
    patch=sm(top)[None]*(1-t)+sm(bot)[None]*t+(src-low)*.6;m=feather(h,x1-x0,r)
    a[y0:y1,x0:x1]=a[y0:y1,x0:x1]*(1-m)+patch*m
def bc3(rgb):     # opaque BC3: 4x4 blocks, endpoints on the block's main colour axis, then one least-squares refit
    h,w,_=rgb.shape;b=rgb.reshape(h//4,4,w//4,4,3).transpose(0,2,1,3,4).reshape(-1,16,3).astype(float)
    mean=b.mean(1,keepdims=True);c=b-mean;cov=np.einsum('nki,nkj->nij',c,c);axis=np.linalg.eigh(cov)[1][:,:,-1]
    t=np.einsum('nki,ni->nk',c,axis);lo,hi=mean[:,0]+axis*t.min(1)[:,None],mean[:,0]+axis*t.max(1)[:,None]
    def q(v):v=np.clip(v,0,255);r=np.round(v[:,0]*31/255).astype(int);g=np.round(v[:,1]*63/255).astype(int);l=np.round(v[:,2]*31/255).astype(int);return r<<11|g<<5|l
    def un(v):r,g,l=v>>11&31,v>>5&63,v&31;return np.stack([r*255/31,g*255/63,l*255/31],1)
    def solve(e0,e1):
        a,d=q(e0),q(e1);hi_,lo_=np.maximum(a,d),np.minimum(a,d);p0,p1=un(hi_),un(lo_)
        pal=np.stack([p0,p1,(2*p0+p1)/3,(p0+2*p1)/3],1);err=((b[:,:,None]-pal[:,None])**2).sum(3);i=err.argmin(2)
        return hi_,lo_,i,err.min(2).sum(1)
    r0=solve(hi,lo);wt=np.array([1,0,2/3,1/3])[r0[2]];u=1-wt
    aa,ab,bb=(wt*wt).sum(1),(wt*u).sum(1),(u*u).sum(1);det=aa*bb-ab*ab;ok=det>1e-6;det=np.where(ok,det,1)
    x,y=np.einsum('nk,nkc->nc',wt,b),np.einsum('nk,nkc->nc',u,b)
    n0,n1=(x*bb[:,None]-y*ab[:,None])/det[:,None],(y*aa[:,None]-x*ab[:,None])/det[:,None]
    r1=solve(np.where(ok[:,None],n0,hi),np.where(ok[:,None],n1,lo));better=r1[3]<r0[3]
    h0,l0,i=(np.where(better if v.ndim==1 else better[:,None],w_,v) for v,w_ in zip(r0[:3],r1[:3]))
    i=np.where((h0==l0)[:,None],0,i);bits=(i<<(2*np.arange(16))).sum(1)
    out=np.zeros((len(b),16),'u1');out[:,0:2]=255;out[:,8:10]=h0.astype('<u2').view('u1').reshape(-1,2);out[:,10:12]=l0.astype('<u2').view('u1').reshape(-1,2)
    out[:,12:16]=bits.astype('<u4').view('u1').reshape(-1,4);print('bc3 rms',round(float(np.sqrt(np.minimum(r0[3],r1[3]).mean()/48)),2))
    return out.tobytes()
def main():
    a=np.asarray(Image.open(sys.argv[1]).convert('RGB')).astype(float).copy();assert a.shape==(2000,1000,3)
    x0,x1,y0,y1=160,840,938,1062
    orn=a[y0:y1,x0:x1].copy();fill(a,x0,y0,x1,y1)
    base=a[y0:y1,x0:x1].copy()
    alpha=np.clip((np.abs(orn-base).max(2)-10)/22,0,1)[...,None]*feather(y1-y0,x1-x0,10)
    cy=round(DIV_REL*2000);s=cy-(y1-y0)//2
    a[s:s+y1-y0,x0:x1]=orn*alpha+a[s:s+y1-y0,x0:x1]*(1-alpha)
    n=110;m=feather(n,n,10);L=a[1870:1870+n,20:20+n][:,::-1]   # the mirrored corner over the sparkle (915, 1915)
    q=a[1870:1870+n,1000-20-n:1000-20];a[1870:1870+n,1000-20-n:1000-20]=q*(1-m)+L*m
    im=Image.fromarray(np.clip(a,0,255).round().astype('uint8'));blocks=bc3(np.asarray(im.resize((512,1024),Image.LANCZOS)))
    assert len(blocks)==512*1024;open(sys.argv[2],'wb').write(zlib.compress(blocks,9))
    if '--preview' in sys.argv:im.resize((336,676),Image.LANCZOS).save(sys.argv[sys.argv.index('--preview')+1])
if __name__=='__main__':main()
