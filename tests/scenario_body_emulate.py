"""map1224-42: the original's own unpacker (935630, called by 9363F0) reads the scenario copies scenario_body.h writes (no game, no DLL).
    uv run --no-project --with unicorn --with pefile python -X utf8 tests/scenario_body_emulate.py <copy.s14> <a file with the same body> [...]"""
import pathlib,struct,sys
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_64
from unicorn.x86_const import *
ROOT=pathlib.Path(__file__).resolve().parents[1];BASE=0x140000000
pe=pefile.PE(str(ROOT/'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe'),fast_load=True)
IMG=bytes(pe.get_memory_mapped_image());u=Uc(UC_ARCH_X86,UC_MODE_64);u.mem_map(BASE,(pe.OPTIONAL_HEADER.SizeOfImage+0xFFFF)&~0xFFFF);u.mem_write(BASE,IMG)
IN,OUT,STACK,END=0x200000000,0x210000000,0x300000000,0x310000000;u.mem_map(IN,0x400000);u.mem_map(OUT,0x400000);u.mem_map(STACK,0x100000);u.mem_map(END,0x1000)
def unpack(path):
    raw=pathlib.Path(path).read_bytes();block=raw[raw.index(b'LWC\x1a'):];size,packed=struct.unpack_from('<II',block,4)
    assert packed+0x10C==len(block),'9363F0 asks for the exact length'
    u.mem_write(IN,b'\0'*0x400000);u.mem_write(IN,block);u.mem_write(OUT,b'\xEE'*0x400000);sp=STACK+0x80000;u.mem_write(sp,struct.pack('<Q',END));u.reg_write(UC_X86_REG_RSP,sp)
    for r,v in((UC_X86_REG_RCX,IN),(UC_X86_REG_RDX,STACK+0x100),(UC_X86_REG_R8,STACK+0x200),(UC_X86_REG_R9,OUT)):u.reg_write(r,v)
    u.emu_start(BASE+0x935630,END,timeout=60000000);assert u.reg_read(UC_X86_REG_RIP)==END,'did not end'
    told=struct.unpack('<I',u.mem_read(STACK+0x200,4))[0];rest=bytes(u.mem_read(OUT+size,64));return u.reg_read(UC_X86_REG_RAX)&0xFFFFFFFF,told,bytes(u.mem_read(OUT,size)),rest==b'\xEE'*64
bad=0
for a,b in zip(sys.argv[1::2],sys.argv[2::2]):
    x,y=unpack(a),unpack(b);ok=x==y and x[0]==0 and x[1]==len(x[2]) and x[3];bad+=not ok;print('OK' if ok else 'FAIL',pathlib.Path(a).name,'returns',x[0],y[0],'size',x[1],y[1],'same body',x[2]==y[2],'nothing written past the end',x[3])
sys.exit(bad)
