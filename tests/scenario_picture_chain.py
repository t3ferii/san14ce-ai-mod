"""s14scn1225-10: what the battle does with a picture of ours, by the machine code of the original (no game, no DLL).
The writing: the calls of 36C670 after its layout is up: 8AA550 (entry), 8A8FA0 (loading), 8AA920 (the sprite into the layout), next to those of a tactic of the original. The cut-in: all of 932DD0.
A picture the game refuses has to leave the grey sample of the layout (answer 0), and one whose file is not there the face 2000: that is how the two looked to the player.
    uv run --no-project --with unicorn --with pefile python -X utf8 tests/scenario_picture_chain.py <writing_L.zp> <cut_L.zp>      files with an old head are mended here as art::mend does"""
import pathlib,struct,sys,pefile
from unicorn import *
from unicorn.x86_const import *
ROOT=pathlib.Path(__file__).resolve().parents[1];B=0x140000000
pe=pefile.PE(str(ROOT/'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe'),fast_load=True)
IMG=bytes(pe.get_memory_mapped_image());u=Uc(UC_ARCH_X86,UC_MODE_64);u.mem_map(B,(pe.OPTIONAL_HEADER.SizeOfImage+0xFFFF)&~0xFFFF);u.mem_write(B,IMG)
HEAP,STACK,END,TEB,DEV=0x220000000,0x300000000,0x310000000,0x320000000,0x330000000
for a,n in((HEAP,0x8000000),(STACK,0x400000),(END,0x40000),(TEB,0x10000),(DEV,0x20000)):u.mem_map(a,n)
u.reg_write(UC_X86_REG_GS_BASE,TEB);u.mem_write(TEB+0x58,struct.pack('<Q',TEB+0x1000));u.mem_write(TEB+0x1000,struct.pack('<Q',TEB+0x2000)*16)
R=[UC_X86_REG_RCX,UC_X86_REG_RDX,UC_X86_REG_R8,UC_X86_REG_R9]
q=lambda a:struct.unpack('<Q',u.mem_read(a,8))[0];d=lambda a:struct.unpack('<i',u.mem_read(a,4))[0]
w=lambda a,v:u.mem_write(a,struct.pack('<Q',v));top=[HEAP]
def cs(a):
    b=bytes(u.mem_read(a,0x100));return b[:b.index(0)].decode('latin1')
def ret(v):
    sp=u.reg_read(UC_X86_REG_RSP);u.reg_write(UC_X86_REG_RAX,v&(2**64-1));u.reg_write(UC_X86_REG_RIP,q(sp));u.reg_write(UC_X86_REG_RSP,sp+8)
def al(n):
    a=top[0];top[0]+=(n+0x4F)&~0x3F;assert top[0]<HEAP+0x8000000;return a
def at(rva,f):u.hook_add(UC_HOOK_CODE,lambda *_:f(*[u.reg_read(r) for r in R]),begin=B+rva,end=B+rva)
n=[0]
def stub(f):
    a=END+0x100+n[0]*0x10;n[0]+=1;u.hook_add(UC_HOOK_CODE,lambda *_:f(*[u.reg_read(r) for r in R]),begin=a,end=a);return a
zero=stub(lambda *_:ret(0))
pe.parse_data_directories([pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_IMPORT']])
for m in pe.DIRECTORY_ENTRY_IMPORT:
    for i in m.imports:w(i.address,zero)
at(0x00FFC1CC,lambda *_:ret(0));at(0x1037244,lambda a,b,*_:ret(al(a*b)));at(0x1029714,lambda s,*_:ret(al(s)));at(0x102970C,lambda *_:ret(0));at(0x3F90E0,lambda s,*_:ret(al(s)));at(0x3F9170,lambda *_:ret(0));w(B+0x27DF6F0,DEV+0x100)
def call(rva,*args,stack=()):
    sp=STACK+0x300000;w(sp,END)
    for i,v in enumerate(stack):w(sp+0x28+8*i,v)
    u.reg_write(UC_X86_REG_RSP,sp)
    for r,v in zip(R,args):u.reg_write(r,v)
    try:u.emu_start(B+rva,END,timeout=60000000)
    except UcError as e:
        sp=u.reg_read(UC_X86_REG_RSP);print('stack',[hex(v-B) for v in struct.unpack('<200Q',u.mem_read(sp,1600)) if B<v<B+0x1200000][:12]);raise SystemExit('stop %X %s'%(u.reg_read(UC_X86_REG_RIP)-B,e))
    assert u.reg_read(UC_X86_REG_RIP)==END,hex(u.reg_read(UC_X86_REG_RIP)-B);return u.reg_read(UC_X86_REG_RAX)
import re
def fmt_(out,f,a,b):
    sp=u.reg_read(UC_X86_REG_RSP);v=[a,b]+[q(sp+0x28+8*i) for i in range(6)];it=iter(v)
    t=re.sub(r'%([-0-9]*)([sdu])',lambda m:('%'+m[1]+m[2])%(cs(next(it)) if m[2]=='s' else next(it)&0xffffffff),cs(f));u.mem_write(out,t.encode('latin1')+b'\0');ret(len(t))
at(0x341190,fmt_)
call(0x42C0)
M=DEV+0x1000;call(0x8ACAD0,M+0x198);total=d(M+0x19C);print('lists',d(M+0x198),'numbers',total)
w(B+0x27D73E0,M);w(M+0x178,al(total*8));ref=al(0x40);w(M+0x180,ref);u.mem_write(ref+8,struct.pack('<2i',0,total));w(ref+0x10,al(total*4))
# D3D device, as in scenario_picture_emulate.py
D=DEV+0x4000;w(B+0x27DF718,D);fr=zero
AL,TX,CX=DEV+0xA000,DEV+0xB000,DEV+0xC000
def view(c,t,x,out):w(out,TX);ret(0)
def make(out,desc,*_):w(out,TX);made.append(struct.unpack('<2I',u.mem_read(desc,8)));ret(0)
for o,own in((AL,{0x28:lambda s,k,*_:ret(al(k)),0x30:lambda s,k,*_:ret(al(k))}),(TX,{}),(CX,{0x38:view})):
    w(o,o+0x100)
    for k in range(0,0x200,8):w(o+0x100+k,stub(own[k]) if k in own else zero)
def fmt(out,want,*_):u.mem_write(out,bytes(u.mem_read(want,4)));ret(0)
w(D+0x2EC0,AL);w(D+0x3078,CX);w(D+0x3350,stub(fmt));w(D+0x3360,stub(make));made=[]
cfg={};log=[]
import zlib
def mended(f):   # as art::mend leaves it
    b=open(f,'rb').read();n,part,k=struct.unpack_from('<3I',b,4);p=0x800;o=b''
    for i in range(k):
        s=struct.unpack_from('<I',b,16+4*i)[0];o+=b[p:p+part] if i+1<k and s>=part else zlib.decompress(b[p+4:p+s]);p=(p+s+127)&~127
    if o[4:8]==b'0060' and not cfg.get('old'):o=o[:4]+b'0600'+o[8:0x33]+b'\1'+o[0x34:]
    if cfg.get('old'):o=o[:4]+b'0060'+o[8:]
    out=[];ch=[o[i:i+part] for i in range(0,len(o),part)]
    for i,c in enumerate(ch):
        z=zlib.compress(c,9);z=struct.pack('<I',len(z))+z;out.append(c if i+1<len(ch) and len(z)>=part else z)
    h=b[:4]+struct.pack('<3I',len(o),part,len(ch))+b''.join(struct.pack('<I',len(z)) for z in out);h=h.ljust(0x800,b'\0')
    for z in out:h+=z.ljust((len(z)+127)&~127,b'\0')
    return h

def path_hook(entry,out,num,_):   # what share::hook_entry leaves
    log.append('8AA620 list kind %X number %d'%(d(entry),num));u.mem_write(out,cfg['path'].encode()+b'\0');ret(0)
at(0x8AA620,path_hook)
def load(_,p,out,size):
    log.append('3E6240 opens '+cs(p));b=mended(cfg['file']);a=al(len(b));u.mem_write(a,b);w(out,a);u.mem_write(size,struct.pack('<I',len(b)));ret(1)
at(0x3E6240,load)
old=al(0x40);w(old+8,1)
at(0xAD4610,lambda c,name,*_:(log.append('AD4610 has '+cs(name)),ret(old)))
def new(atlas,name,tex,uv):log.append('AC5650 sprite %s texture %s uv %s'%(cs(name),'yes' if q(tex) else 'NONE',struct.unpack('<8f',u.mem_read(uv,32))));ret(0x1234)
at(0xAC5650,new)
at(0xAD51B0,lambda c,name,s,f:(log.append('AD51B0 puts %X in %s of the layout, over %d'%(s,cs(name),f&255)),ret(0x5678)))
at(0xE0BF80,lambda t,name,*_:(log.append('E0BF80 looks for '+cs(name)),ret(0x4321)))
at(0xE13650,lambda c,name,s,f:(log.append('E13650 puts %X in %s of the layout, over %d'%(s,cs(name),f&255)),ret(0x5678)))
def bank(m,e,*_):
    e&=0xffffffff
    if e==call_2000[0]:log.append('8ACF20 loads entry %d = face 2000 of the original'%e);ret(0)
call_2000=[-1]
u.hook_add(UC_HOOK_CODE,lambda *_:bank(*[u.reg_read(r) for r in R]),begin=B+0x8ACF20,end=B+0x8ACF20)
C=al(0x100);C2=al(0x100);w(C+0x20,C2);w(C2+0x10,al(0x200));NAME=al(0x40);u.mem_write(NAME,b'txt_sample\0')
def run(kind,num,page,file=None,preload=False,old=False):
    log.clear();made.clear();cfg.update(path='AI_TacticsMod/x_L.zp',file=file,old=old);e=call(0x8AA550,M,kind,num)
    if preload:   # the original's: a record of a ScreenLayout page
        r=al(0x40);g=al(0x40);w(g+0x20,0x77);w(r+8,g);w(q(M+0x178)+8*e,r);u.mem_write(q(ref+0x10)+4*e,struct.pack('<i',1))
    call(0x8A8FA0,M,e)
    rec=q(q(M+0x178)+8*e)
    r=call(0x8AA920,M,C,kind,num,stack=(NAME,1,page))
    print('== kind %X number %d page %d -> entry %d, record %s, texture %s, answer %X'%(kind,num,page,e,'yes' if rec else 'NONE',made,r))
    for l in log:print('  ',l)
bad=0
def want(what,ok):
    global bad
    bad+=not ok;print('OK  ' if ok else 'MISS',what)
def has(t):return any(t in l for l in log)
run(0x15,186,1,preload=True);theirs=[l for l in log if ' puts ' in l];want('the original puts its writing into the layout',len(theirs)==1)
run(0xB,7951,0,sys.argv[1]);want('ours goes into the same place, whole, with a texture',has('puts 1234 in txt_sample') and has('texture yes uv (0.0, 0.0, 1.0, 0.0, 0.0, 1.0, 1.0, 1.0)'))
run(0xB,7990,0,sys.argv[1],old=True);want('a head "0060" leaves the grey sample',not has('puts'))
# the cut-in: all of 932DD0, with what the hooks answer (share::hook_bit) before and after the fix
print('---- cut-in 932DD0')
def obj(own):
    o=al(0x400);v=al(0x400);w(o,v)
    for k in range(0,0x400,8):w(v+k,stub(own[k]) if k in own else zero)
    return o
NM=al(0x40);page=obj({0:lambda *_:ret(NM)});node=obj({0x70:lambda *_:ret(page)});u.mem_write(node+0x112,b'\1');scr=obj({0x128:lambda *_:ret(al(8))});w(scr+0x90,C)
at(0xE0FD70,lambda c,out,i,*_:(w(out,NAME),ret(0)))
at(0x8AAFC0,lambda *_:(log.append('8AAFC0 the empty sprite'),ret(0x99)))
at(0x8ACC40,lambda t,z,i,*_:(log.append('8ACC40 is picture %d there: %d'%(7000+(i&0xffffffff),cfg['bit'])),ret(cfg['bit'])))
at(0x3FB5B0,lambda *_:ret(1));at(0x3F89E0,lambda *_:ret(0));at(0x3F8BE0,lambda *_:ret(0));at(0x3F9C00,lambda *_:ret(0));at(0x3F8F80,lambda *_:ret(0));at(0x8AD790,lambda *_:ret(0))
def cut(num,bit,file):
    log.clear();made.clear();cfg.update(path='AI_TacticsMod/x_L.zp',file=file,bit=bit,old=False)
    e2=call(0x8AA550,M,0xB,2000);call(0x932DD0,node,0xB,num,scr,stack=(1,1,0,0,0))
    print('== cut-in B %d, bit %d (entry of face 2000 = %d)'%(num,bit,e2))
    for l in log:print('  ',l)
at(0x8AA020,zero and (lambda *_:ret(0)));u.hook_add(UC_HOOK_CODE,lambda *_:print('   8ACF20 loads entry',u.reg_read(R[1])),begin=B+0x8ACF20,end=B+0x8ACF20)
cut(7800,1,sys.argv[2]);want('the cut-in goes into the layout',has('puts 1234 in txt_sample'))
scr=obj({0x128:lambda *_:ret(al(8))});w(scr+0x90,C);call_2000[0]=call(0x8AA550,M,0xB,2000);cut(7801,0,sys.argv[2]);want('no file: the face 2000 of the original',has('face 2000') and not has('puts'))
print('failed:',bad);sys.exit(bad!=0)
