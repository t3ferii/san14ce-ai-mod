"""The nine windows as the UI explorer paints them (record.py --pictures) beside those of the mod's own code (tests/face_screens_test.cpp).
  uv run --no-project --with pillow --with numpy python -X utf8 tools/editor_faces/compare.py <explorer folder> <mod folder> [sheet.png]
The ground behind a window differs by design, so only what is solid in the explorer's picture is measured."""
import sys
from pathlib import Path
import numpy as np
from PIL import Image
a,b=map(Path,sys.argv[1:3]); sheet=[]
for n in range(9):
    p=Image.open(a/f'{n}.png').convert('RGBA'); q=Image.open(b/f'{n}.png').convert('RGBA'); x,y=np.asarray(p).astype(int),np.asarray(q).astype(int); solid=x[...,3]>250; d=np.abs(x-y)[...,:3].max(2)*solid
    print(n,'solid %.0f%%'%(100*solid.mean()),'mean %.2f'%(d.sum()/max(1,solid.sum())),'far off (>40) %.2f%%'%(100*(d>40).sum()/max(1,solid.sum())))
    sheet.append((p,q))
if len(sys.argv)>3:
    W=Image.new('RGB',(2*640,9*360))
    for n,(p,q) in enumerate(sheet):
        for k,i in enumerate((p,q)): i=i.resize((640,360),Image.LANCZOS); W.paste(i.convert('RGB'),(k*640,n*360),i.getchannel('A'))
    W.save(sys.argv[3])
