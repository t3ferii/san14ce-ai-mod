"""map1224-62·69: what the original hands to 8AA620 when it is about to read an own picture (the call at 8AA860 that scenario_editor_share.inl hook_entry sits on; no game, no DLL).
42C0 (the original's own start code) builds the table of picture ranges 27D73F0, 8AA550 gives the index of (kind, number) and 8AA700 makes the name.
    uv run --no-project --with unicorn --with pefile python -X utf8 tests/scenario_picture_name_emulate.py"""
import pathlib,struct,sys
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_64,UC_HOOK_CODE
from unicorn.x86_const import *
ROOT=pathlib.Path(__file__).resolve().parents[1];BASE=0x140000000
pe=pefile.PE(str(ROOT/'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe'),fast_load=True)
IMG=bytes(pe.get_memory_mapped_image());u=Uc(UC_ARCH_X86,UC_MODE_64);u.mem_map(BASE,(pe.OPTIONAL_HEADER.SizeOfImage+0xFFFF)&~0xFFFF);u.mem_write(BASE,IMG)
MAN,HEAP,STACK,END,TEB,TEXT=0x200000000,0x220000000,0x300000000,0x310000000,0x320000000,0x330000000
for a,n in((MAN,0x10000),(HEAP,0x1000000),(STACK,0x200000),(END,0x1000),(TEB,0x10000),(TEXT,0x10000)):u.mem_map(a,n)
u.reg_write(UC_X86_REG_GS_BASE,TEB);u.mem_write(TEB+0x58,struct.pack('<Q',TEB+0x1000));u.mem_write(TEB+0x1000,struct.pack('<Q',TEB+0x2000)*16)
top=[HEAP]
def ret(v):
    sp=u.reg_read(UC_X86_REG_RSP);u.reg_write(UC_X86_REG_RAX,v);u.reg_write(UC_X86_REG_RIP,struct.unpack('<Q',u.mem_read(sp,8))[0]);u.reg_write(UC_X86_REG_RSP,sp+8)
def alloc(*_):
    n=u.reg_read(UC_X86_REG_RCX);a=top[0];top[0]+=(n+0x4F)&~0x3F;ret(a)
u.hook_add(UC_HOOK_CODE,alloc,begin=BASE+0x1029714,end=BASE+0x1029714)
u.hook_add(UC_HOOK_CODE,lambda *_:ret(0),begin=BASE+0x102970C,end=BASE+0x102970C)
last=[0]*24
def step(uc,a,s,d):last.append(a);del last[0]
u.hook_add(UC_HOOK_CODE,step)
seen=[]
def at(uc,a,s,d):
    seen.append((struct.unpack('<I',u.mem_read(u.reg_read(UC_X86_REG_RBX),4))[0],u.reg_read(UC_X86_REG_R8)&0xFFFFFFFF,u.reg_read(UC_X86_REG_RDX)))
u.hook_add(UC_HOOK_CODE,at,begin=BASE+0x8AA85D,end=BASE+0x8AA85D)
def call(at,*args,until=None):
    sp=STACK+0x180000;u.mem_write(sp,struct.pack('<Q',END));u.reg_write(UC_X86_REG_RSP,sp)
    for r,v in zip((UC_X86_REG_RCX,UC_X86_REG_RDX,UC_X86_REG_R8,UC_X86_REG_R9),args):u.reg_write(r,v)
    try:u.emu_start(BASE+at,until or END,timeout=60000000)
    except Exception as e:
        if at!=0x42C0:print('stopped',[hex(x-BASE) for x in last[-8:]],e)
        raise
    return u.reg_read(UC_X86_REG_RAX)
try:call(0x42C0)
except Exception:assert 0x1037356 in[x-BASE for x in last],'stopped somewhere else'   # the last thing it does: atexit, which needs the import table
ROW=BASE+0x27D73F0;rows=[]
start=0
for i in range(0x56):   # 8AC360: every row starts where the one before ends
    r=ROW+0x140*i;kind,=struct.unpack('<I',u.mem_read(r,4));lo,hi=struct.unpack('<2i',u.mem_read(r+0x18,8));group,=struct.unpack('<i',u.mem_read(r+0x130,4));rows.append((kind,lo,hi,group))
    u.mem_write(r+0x134,struct.pack('<i',start));start+=hi-lo+1 if group else 1
print('rows',len(rows),'pictures',start,'own faces',[r for r in rows if r[1]==7000])
u.mem_write(MAN+0x198,struct.pack('<i',0x56));bad=0
for kind in(9,10,11):
    for number in(7000,7512,7999):
        index=call(0x8AA550,MAN,kind,number)&0xFFFFFFFF;del seen[:];call(0x8AA700,MAN+0x198,TEXT,index,until=BASE+0x8AA860)   # past this call the name asks Windows for the Documents folder
        ok=seen==[(kind,number,TEXT)];bad+=not ok
        print('OK' if ok else 'FAIL',kind,number,'index',index,'at the call (kind, number, text)',[(a,b,c==TEXT) for a,b,c in seen])
sys.exit(bad)
