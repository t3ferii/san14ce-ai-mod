# Writes src/scenario_editor_terrain.h from art/terrain_v2.webp: 18 flat-top hexagons (the cells of the map), 6 x 3, 480 x 416 each, clear
# outside (user 2026-12-19 baseid-76, redrawn baseid-107). 160 x 138 in the header: the palette shows them at up to about twice the old 80 x 69.
# RGB565 in base64, no literal longer than MSVC takes (16,380). Needs numpy.
# Usage: ffmpeg -i art/terrain_v2.webp -pix_fmt rgba -f rawvideo terrain.rgba ; python make_terrain.py terrain.rgba
import base64,os,sys
import numpy as np
W,H,CW,CH=160,138,480,416
IDS=[1,2,3,4,7,5,6,8,9,10,11,19,20,12,13,14,21,24]   # sedit::terrain_info numbers in the order of the picture
SOFT={5:1.4,6:1.4,24:1.2}                             # 숲·밀림·격류: their fine pattern flickers when it gets small
src=np.fromfile(sys.argv[1],np.uint8).reshape(CH*3,CW*6,4).astype(float)
def blur(a,s):
    r=int(3*s+1);k=np.exp(-np.arange(-r,r+1)**2/(2*s*s));k/=k.sum()
    for axis in (0,1):a=sum(np.roll(a,d-r,axis)*k[d] for d in range(2*r+1))
    return a
def shrink(a,n,axis):   # area average
    a=np.moveaxis(a,axis,0);m=a.shape[0];at=np.linspace(0,m,n+1);c=np.concatenate([np.zeros((1,)+a.shape[1:]),np.cumsum(a,0)])
    lo=np.floor(at).astype(int);f=(at-lo).reshape((-1,)+(1,)*(a.ndim-1));hi=np.minimum(lo+1,m);v=c[lo]*(1-f)+c[hi]*f
    return np.moveaxis((v[1:]-v[:-1])*n/m,0,axis)
out=[]
for k,t in enumerate(IDS):
    a=src[k//6*CH:(k//6+1)*CH,k%6*CW:(k%6+1)*CW];m=(a[...,3:]>127).astype(float);c=a[...,:3]*m
    if t in SOFT:c=blur(c,SOFT[t]);m=blur(m,SOFT[t])
    c=shrink(shrink(c,H,0),W,1);m=shrink(shrink(m,H,0),W,1)[...,0]
    have=m>.35;tile=np.zeros((H,W,3));tile[have]=c[have]/m[have][:,None]
    while not have.all():   # outside the hexagon: the colour beside it, so the edge never shows a seam
        add=np.zeros_like(tile);n=np.zeros((H,W))
        for dy,dx in ((1,0),(-1,0),(0,1),(0,-1)):
            s=np.roll(have,(dy,dx),(0,1));q=np.roll(tile,(dy,dx),(0,1))
            if dy==1:s[0]=False
            if dy==-1:s[-1]=False
            if dx==1:s[:,0]=False
            if dx==-1:s[:,-1]=False
            add+=q*s[...,None];n+=s
        new=(~have)&(n>0);tile[new]=add[new]/n[new][:,None];have|=new
    tile=np.clip(tile,0,255)
    v=(np.round(tile[...,0]/255*31).astype(int)<<11)|(np.round(tile[...,1]/255*63).astype(int)<<5)|np.round(tile[...,2]/255*31).astype(int)
    out.append((t,base64.b64encode(v.astype('<u2').tobytes()).decode()))
p=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','..','src','scenario_editor_terrain.h')
with open(p,'w',encoding='utf-8',newline='') as f:
    f.write('#pragma once\n// Terrain pictures of the editor palette. Written by development/proposals/editor_redesign/make_terrain.py: do not edit.\nnamespace editor_terrain {\n')
    f.write('constexpr int Wide=%d,High=%d,Count=%d;\nstruct Picture {unsigned terrain;const char *rgb565;};\nstatic const Picture pictures[Count]={\n'%(W,H,len(out)))
    for t,s in out:f.write('    {%d,%s},\n'%(t,'\n        '.join('"%s"'%s[i:i+16000] for i in range(0,len(s),16000))))
    f.write('};\n}\n')
print('ok',os.path.getsize(p))
