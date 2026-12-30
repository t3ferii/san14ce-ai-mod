"""map1224-62: the original's own unpacker of picture files (30B840 the size, 30AB30 the unpacking; called by 8AD530) reads what scenario_editor_art.h writes (no game, no DLL).
    uv run --no-project --with unicorn --with pefile python -X utf8 tests/scenario_picture_emulate.py <file.zp> [...]"""
import pathlib,struct,sys,zlib
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_64,UC_HOOK_CODE
from unicorn.x86_const import *
ROOT=pathlib.Path(__file__).resolve().parents[1];BASE=0x140000000
pe=pefile.PE(str(ROOT/'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe'),fast_load=True)
IMG=bytes(pe.get_memory_mapped_image());u=Uc(UC_ARCH_X86,UC_MODE_64);u.mem_map(BASE,(pe.OPTIONAL_HEADER.SizeOfImage+0xFFFF)&~0xFFFF);u.mem_write(BASE,IMG)
IN,OUT,HEAP,STACK,END,TEB=0x200000000,0x210000000,0x220000000,0x300000000,0x310000000,0x320000000
for a,n in((IN,0x400000),(OUT,0x400000),(HEAP,0x1000000),(STACK,0x200000),(END,0x1000),(TEB,0x10000)):u.mem_map(a,n)
u.reg_write(UC_X86_REG_GS_BASE,TEB);u.mem_write(TEB+0x58,struct.pack('<Q',TEB+0x1000));u.mem_write(TEB+0x1000,struct.pack('<Q',TEB+0x2000)*16)
top=[HEAP]
def ret(v):
    sp=u.reg_read(UC_X86_REG_RSP);u.reg_write(UC_X86_REG_RAX,v);u.reg_write(UC_X86_REG_RIP,struct.unpack('<Q',u.mem_read(sp,8))[0]);u.reg_write(UC_X86_REG_RSP,sp+8)
def alloc(*_):
    n=u.reg_read(UC_X86_REG_RCX);a=top[0];top[0]+=(n+0x4F)&~0x3F;assert top[0]<HEAP+0x1000000;ret(a)
u.hook_add(UC_HOOK_CODE,alloc,begin=BASE+0x1029714,end=BASE+0x1029714)   # _malloc_base
u.hook_add(UC_HOOK_CODE,lambda *_:ret(0),begin=BASE+0x102970C,end=BASE+0x102970C)   # _free_base
u.mem_write(BASE+0x27DF6F0,struct.pack('<Q',TEB+0x4000))   # the resource heap: none, so 30AB30 asks _malloc_base
def call(at,*args):
    sp=STACK+0x180000;u.mem_write(sp,struct.pack('<Q',END));u.reg_write(UC_X86_REG_RSP,sp)
    for r,v in zip((UC_X86_REG_RCX,UC_X86_REG_RDX,UC_X86_REG_R8,UC_X86_REG_R9),args):u.reg_write(r,v)
    try:u.emu_start(BASE+at,END,timeout=120000000)
    except Exception as e:print('stopped at %X'%(u.reg_read(UC_X86_REG_RIP)-BASE),e);raise
    assert u.reg_read(UC_X86_REG_RIP)==END,'did not end: %X'%(u.reg_read(UC_X86_REG_RIP)-BASE)
    return u.reg_read(UC_X86_REG_RAX)
def mine(d):
    n,c=struct.unpack_from('<I',d,4)[0],struct.unpack_from('<I',d,12)[0];p=0x800;o=b''
    for i in range(c):
        s=struct.unpack_from('<I',d,16+4*i)[0];size=struct.unpack_from('<I',d,8)[0];o+=d[p:p+size] if i+1<c and s>=size else zlib.decompress(d[p+4:p+s]);p=(p+s+127)&~127
    assert len(o)==n;return o
# s14scn1225-8·10: does the original make a texture of it? All of 953AC0 (the head 9570E0, the record 952DA0, the pixels 952760) with a stream, an allocator and a D3D device of ours;
# the pixels the device gets have to be those of the file.
DEV,HEAP2=0x330000000,0x340000000
for a,n in((DEV,0x10000),(HEAP2,0x4000000)):u.mem_map(a,n)
ARGS=(UC_X86_REG_RCX,UC_X86_REG_RDX,UC_X86_REG_R8,UC_X86_REG_R9);st={};stubs=[0]
def put(a,v):u.mem_write(a,struct.pack('<Q',v))
def get(a):return struct.unpack('<Q',u.mem_read(a,8))[0]
def stub(f):
    a=END+0x100+0x10*stubs[0];stubs[0]+=1;u.hook_add(UC_HOOK_CODE,lambda *_:f(*[u.reg_read(r) for r in ARGS]),begin=a,end=a);return a
def st_read(o,d,_,n):b=st['g'][st['p']:st['p']+n];u.mem_write(d,b);st['p']+=len(b);ret(len(b))
def st_skip(o,n,*_):st['p']+=n;ret(n)
def st_alloc(o,n,*_):a=st['top'];st['top']+=(n+0x4F)&~0x3F;ret(a)
def st_format(out,want,*_):u.mem_write(out,bytes(u.mem_read(want,4)));ret(0)
def st_make(out,desc,*_):st['pix']=get(get(desc+0x38));put(out,TEX);ret(0)
def st_view(o,t,desc,out):put(out,TEX);ret(0)
zero=stub(lambda *_:ret(0));STREAM,ALLOC,TEX,CTX=DEV+0x8000,DEV+0x9000,DEV+0xA000,DEV+0xB000
for o,own in((STREAM,{0x10:st_skip,0x20:st_read}),(ALLOC,{0x28:st_alloc,0x30:st_alloc}),(TEX,{}),(CTX,{0x38:st_view})):
    put(o,o+0x100)
    for k in range(0,0x200,8):put(o+0x100+k,stub(own[k]) if k in own else zero)
put(DEV+0x2EC0,ALLOC);put(DEV+0x3078,CTX);put(DEV+0x3350,stub(st_format));put(DEV+0x3360,stub(st_make))
def takes(g):
    st.clear();st.update(g=g,p=0,top=HEAP2);page=call(0x953AC0,DEV,STREAM,0,0x7fffffff)
    if not page or 'pix' not in st:return False
    t=struct.unpack_from('<I',g,0xC)[0];h=t+struct.unpack_from('<I',g,t)[0];at=h+8+struct.unpack_from('<I',g,h+8)[0];n=(1<<(g[h+2]&15))*(1<<(g[h+2]>>4))//(2 if g[h+1] in(0x06,0x59) else 1)
    return bytes(u.mem_read(st['pix'],n))==g[at:at+n]
bad=0
for f in sys.argv[1:]:
    top[0]=HEAP;d=pathlib.Path(f).read_bytes();want=mine(d);u.mem_write(IN,b'\0'*0x400000);u.mem_write(IN,d);u.mem_write(OUT,b'\xEE'*0x400000)
    size=call(0x30B840,IN)&0xFFFFFFFF;call(0x30AB30,STACK+0x100,OUT,IN);got=bytes(u.mem_read(OUT,len(want)));rest=bytes(u.mem_read(OUT+len(want),64))==b'\xEE'*64
    taken=takes(got);ok=size==len(want) and got==want and rest and taken;bad+=not ok;print('OK' if ok else 'FAIL',pathlib.Path(f).name,'size',size,len(want),'same',got==want,'nothing past the end',rest,'a texture is made',taken)
sys.exit(bad)
