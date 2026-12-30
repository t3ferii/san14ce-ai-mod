# sworn1225 (user 2026-12-25 「의형제 맺고 한명 죽었을때 새로의형제 맺기 가능해?」): what the original leaves of a sworn group when officers die.
# Runs the machine code of 2979B0 (an officer dies) and of 331780 -> 235B90 (validity) on a small world of ours. Calls that have nothing to
# do with the group are answered with an empty object. tests/sworn_union_fixture.cpp die() copies what is checked here.
# Run: uv run --no-project --with unicorn --with pefile --with capstone python -X utf8 tests/sworn_death_emulate.py
import pathlib,struct,sys,pefile
from unicorn import *
from unicorn.x86_const import *
ROOT=pathlib.Path(__file__).resolve().parents[1];B=0x140000000
pe=pefile.PE(str(ROOT/'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe'),fast_load=True);IMG=bytes(pe.get_memory_mapped_image())
R=[UC_X86_REG_RCX,UC_X86_REG_RDX,UC_X86_REG_R8,UC_X86_REG_R9]
KEEP={0x331780,0x235B90,0x2435D0,0x234880,0x2343A0,0x22FDA0,0x22D280,0x234FF0}
def die(groups,dead):
    u=Uc(UC_ARCH_X86,UC_MODE_64);u.mem_map(B,(pe.OPTIONAL_HEADER.SizeOfImage+0xFFFF)&~0xFFFF);u.mem_write(B,IMG)
    H,ST,END,TEB=0x220000000,0x300000000,0x310000000,0x320000000
    for a,n in((H,0x2000000),(ST,0x200000),(END,0x10000),(TEB,0x10000)):u.mem_map(a,n)
    u.mem_write(END+0x40,b'\x31\xc0\xc3')   # an empty virtual function: answer 0
    u.reg_write(UC_X86_REG_GS_BASE,TEB);u.mem_write(TEB+0x58,struct.pack('<Q',TEB+0x1000));u.mem_write(TEB+0x1000,struct.pack('<Q',TEB+0x2000)*16)
    q=lambda a:struct.unpack('<Q',u.mem_read(a,8))[0];w=lambda a,v:u.mem_write(a,struct.pack('<Q',v));h2=lambda a:struct.unpack('<H',u.mem_read(a,2))[0]
    W,T,VT=H,H+0x100000,H+0x800000;w(B+0x2780F60,W);w(W+0x73A48,T)
    # entry k of the table = officer number k (0 = the empty one)
    N=(0x77428-0x73A50)//8
    for k in range(N):
        p=T+0x1F0*k;w(p,VT);u.mem_write(p+0x10,struct.pack('<H',k));w(W+0x73A50+8*k,p);w(W+0x158+8*k,p)
        if 0<k<=8:u.mem_write(p+0xE6,b'\4')
    for k,g in groups.items():u.mem_write(T+0x1F0*k+0xBC,struct.pack('<H',g))
    for k in range(0,0x100,8):w(VT+k,B+0x235B90 if k==0x18 else END+0x40)
    obj=H+0x900000;w(obj,VT+0x400)
    for k in range(0,0x400,8):w(VT+0x400+k,END+0x40)
    pool={};nxt=[H+0xA00000]
    def al(n):
        a=nxt[0];nxt[0]+=(n+0xF)&~0xF;return a
    # the pool of lists: ids by handle; heads at 27D4140, counts at 27D4158
    heads,counts=al(8*64),al(8*64);w(B+0x27D4140,heads);w(B+0x27D4158,counts);u.mem_write(B+0x27D4170,struct.pack('<I',64));w(B+0x27D4138,1);w(B+0x27D41A8,1);w(B+0x27D41B0,2)
    ids=[1]
    def ret(v):
        sp=u.reg_read(UC_X86_REG_RSP);u.reg_write(UC_X86_REG_RAX,v&(2**64-1));u.reg_write(UC_X86_REG_RIP,q(sp));u.reg_write(UC_X86_REG_RSP,sp+8)
    def new(*_):
        a=al(16);u.mem_write(a,struct.pack('<I',ids[0]));ids[0]+=1;return a
    def push(_,i,n,__):
        i&=0xffffffff;a=al(16);w(counts+8*i,q(counts+8*i)+1);x=heads+8*i
        while q(x):x=q(x)+8
        w(x,a);return a
    def sort(_,i,*__):   # 2517B0: older first; here by number, as every one is of the same age
        i&=0xffffffff;v=[];x=q(heads+8*i)
        while x:v.append(q(x));x=q(x+8)
        v.sort(key=lambda p:h2(p+0x10));x=q(heads+8*i)
        for p in v:w(x,p);x=q(x+8)
        return 0
    own={0x18AC0:new,0x18D50:push,0x2517B0:sort};skipped=set()
    def code(_,a,size,__):
        if not(0x2979B0<=a-B<0x299081):return
        b=bytes(u.mem_read(a,size))
        if b[0]==0xE8:
            t=a+5+struct.unpack('<i',b[1:5])[0]-B
            if t in own:u.reg_write(UC_X86_REG_RAX,own[t](*[u.reg_read(r) for r in R]));u.reg_write(UC_X86_REG_RIP,a+size)
            elif t not in KEEP:skipped.add(t);u.reg_write(UC_X86_REG_RAX,obj);u.reg_write(UC_X86_REG_RIP,a+size)
        elif (b[0]==0xFF and b[1]>>3&7==2) or (b[0] in(0x41,0x48) and b[1]==0xFF and b[2]>>3&7==2):u.reg_write(UC_X86_REG_RAX,0);u.reg_write(UC_X86_REG_RIP,a+size)
    u.hook_add(UC_HOOK_CODE,code)
    def ask(rva,*args):
        sp=ST+0x100000;w(sp,END);u.reg_write(UC_X86_REG_RSP,sp)
        for r,v in zip(R,args):u.reg_write(r,v)
        u.emu_start(B+rva,END,timeout=20000000)
        if u.reg_read(UC_X86_REG_RIP)!=END:raise SystemExit('stopped at %X'%(u.reg_read(UC_X86_REG_RIP)-B))
        return u.reg_read(UC_X86_REG_RAX)&0xffffffff
    for k in dead:ask(0x2979B0,T+0x1F0*k,0,0,0)
    return tuple(h2(T+0x1F0*k+0xBC) for k in range(1,5)),[(u.mem_read(T+0x1F0*k+0xE6,1)[0],ask(0x331780,T+0x1F0*k)) for k in dead]
failed=0
# (what happens, the numbers +0xBC of officers 1-4 before, who dies in turn, the numbers after); a smaller number is the elder
for name,groups,dead,after in (
    ('셋 가운데 맏이가 아닌 사람이 죽음',(1,1,1,0),(2,),(1,1,1,0)),
    ('셋 가운데 맏이가 죽음',(1,1,1,0),(1,),(1,2,2,0)),
    ('맏이 번호가 3번인 셋에서 3번이 죽음',(0,3,3,3),(3,),(0,2,3,2)),
    ('둘 가운데 한 명이 죽음',(1,1,0,0),(2,),(0,1,0,0)),
    ('둘 가운데 맏이가 죽음',(1,1,0,0),(1,),(1,0,0,0)),
    ('셋 가운데 맏이가 아닌 둘이 차례로 죽음',(1,1,1,0),(2,3),(1,1,1,0)),
    ('셋 가운데 2번, 맏이 차례로 죽음',(1,1,1,0),(2,1),(1,2,2,0)),
    ('셋 가운데 맏이, 다음 맏이 차례로 죽음',(1,1,1,0),(1,2),(1,2,0,0))):
    got,gone=die(dict(enumerate(groups,1)),dead)
    ok=got==after and all(g==(9,1) for g in gone);failed+=not ok
    print('OK  ' if ok else 'FAIL',name,'의형제 번호',groups,'->',got,'죽은 사람의 (신분, 331780 답)',gone)
print('failed:',failed);sys.exit(failed!=0)
