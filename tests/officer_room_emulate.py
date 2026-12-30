"""new1224-1: runs the original's own code with and without the places of src/officer_room_sites.inl (no game, no DLL) and compares.
    uv run --no-project --with unicorn --with pefile python -X utf8 tests/officer_room_emulate.py
World constructor 31C800, list manager 2178C0, filling a new game 206760 with 1000 officers, listing them 20EDE0. The relays are built here as the DLL builds them."""
import pathlib,re,struct,sys,time
import pefile
from unicorn import Uc,UC_ARCH_X86,UC_MODE_64,UC_HOOK_CODE,UC_HOOK_MEM_UNMAPPED,UcError
from unicorn.x86_const import *
ROOT=pathlib.Path(__file__).resolve().parents[1];BASE=0x140000000
pe=pefile.PE(str(ROOT/'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe'),fast_load=True)
IMG=bytes(pe.get_memory_mapped_image());SIZE=(pe.OPTIONAL_HEADER.SizeOfImage+0xFFFF)&~0xFFFF
text=''.join((ROOT/'src'/n).read_text(encoding='utf-8') for n in ('officer_room_sites.inl','officer_room_asks.inl'));raw=lambda s:bytes.fromhex(s.replace('\\x',''))
SPANS=[(int(a,16)+int(b,16),int(n),raw(o),raw(c)) for a,b,n,_,o,c in re.findall(r'\{GA_(\w+),0x(\w+),(\d+),(\d+),"([^"]*)","([^"]*)"\}',text)]
ASKS=[(int(a,16)+int(b,16),int(t,16),raw(c)) for a,b,t,_,c in re.findall(r'\{GA_(\w+),0x(\w+),GA_(\w+),(\d+),"([^"]*)"\}',text)]
TABLE,SLOTS,OLD=0x87C20,2701,1851;HEAP,HEAPSIZE=0x200000000,0x4000000;STACK=0x300000000;STUB=0x310000000;RELAY=0x144000000
checks=fails=0
def check(ok,what):
    global checks,fails
    checks+=1
    if not ok:fails+=1;print('FAIL',what)
class Game:
    def __init__(s,room):
        s.room=room;u=s.u=Uc(UC_ARCH_X86,UC_MODE_64);u.mem_map(BASE,SIZE);u.mem_write(BASE,IMG);u.mem_map(HEAP,HEAPSIZE);u.mem_map(STACK,0x200000);u.mem_map(STUB,0x10000);u.mem_map(RELAY,0x20000)
        u.mem_write(STUB,b'\x31\xC0\xC3'+b'\xCC'*13+b'\xC3'+b'\xCC'*15);s.heap=HEAP+0x10000;s.sizes=[]
        for at in range(0x1343000,0x1344800,8):                                     # every imported function: returns 0
            v=struct.unpack_from('<Q',IMG,at)[0]
            if v and not BASE<=v<BASE+SIZE:u.mem_write(BASE+at,struct.pack('<Q',STUB))
        # thread local block: "already set up" for every guarded static
        u.mem_write(HEAP,struct.pack('<Q',HEAP+0x100)*64);u.mem_write(HEAP+0x100,b'\xFF\xFF\xFF\x7F'*0x400);u.mem_write(HEAP+0x2058,struct.pack('<Q',HEAP));u.reg_write(UC_X86_REG_GS_BASE,HEAP+0x2000)
        s.on={0x3F90E0:s.new,0x1AB70:s.arena,0x3FDDB0:s.arena};zero=lambda:0
        for at in (0xFFAC70,0xFFACA0,0xFFACA8,0x1AC60,0x18AC0,0x21FFD0,0x3F89C0):s.on[at]=zero                 # locks and the lists of who refers to whom
        arena=HEAP+0x3000;s.arena_at=arena
        u.mem_write(arena,struct.pack('<Q',arena+0x800)*0x40);u.mem_write(arena+0x120,struct.pack('<I',1));u.mem_write(arena+0x800,struct.pack('<Q',STUB+0x20)*64);u.mem_write(STUB+0x20,b'\xC3')
        if room:s.hook()
        u.hook_add(UC_HOOK_CODE,s.alloc2,begin=STUB+0x20,end=STUB+0x20)
        for at,f in s.on.items():u.hook_add(UC_HOOK_CODE,s.stub,f,begin=BASE+at,end=BASE+at)
    def take(s,n):
        p=(s.heap+0x1F)&~0xF;s.heap=p+n
        if s.heap>HEAP+HEAPSIZE:raise MemoryError
        return p
    def ret(s,v):
        u=s.u;sp=u.reg_read(UC_X86_REG_RSP);u.reg_write(UC_X86_REG_RAX,v);u.reg_write(UC_X86_REG_RIP,struct.unpack('<Q',u.mem_read(sp,8))[0]);u.reg_write(UC_X86_REG_RSP,sp+8)
    def stub(s,u,at,size,f):s.ret(f())
    def new(s):
        n=s.u.reg_read(UC_X86_REG_RCX);s.sizes.append(n)
        if s.room and n==0x87288:n=TABLE+SLOTS*8
        if s.room and n==0xB5158:n=0xB70C0
        return s.take(n)
    def arena(s):return s.arena_at
    def alloc2(s,u,at,size,_):s.sizes.append(u.reg_read(UC_X86_REG_RDX));u.reg_write(UC_X86_REG_RAX,s.take(u.reg_read(UC_X86_REG_RDX)))
    def hook(s):
        at=RELAY;u=s.u
        def jump(to):return b'\xFF\x25\0\0\0\0'+struct.pack('<Q',BASE+to)
        for rva,n,old,code in SPANS:
            assert IMG[rva:rva+n]==old,hex(rva)
            c=code+jump(rva+n);u.mem_write(at,c);u.mem_write(BASE+rva,b'\xE9'+struct.pack('<i',at-(BASE+rva+5))+b'\x90'*(n-5));at+=(len(c)+15)&~15
        for rva,to,code in ASKS:c=code+jump(to);u.mem_write(at,c);u.mem_write(BASE+rva,b'\xE8'+struct.pack('<i',at-(BASE+rva+5)));at+=(len(c)+15)&~15
        s.relays=at-RELAY
    def call(s,rva,*a,limit=60):
        u=s.u;sp=STACK+0x1F0000;u.mem_write(sp,struct.pack('<Q',STUB+0x1000));u.reg_write(UC_X86_REG_RSP,sp)
        for r,v in zip((UC_X86_REG_RCX,UC_X86_REG_RDX,UC_X86_REG_R8,UC_X86_REG_R9),list(a)+[0]*4):u.reg_write(r,v)
        try:u.emu_start(BASE+rva,STUB+0x1000,timeout=limit*1000000)
        except UcError as e:
            ip=u.reg_read(UC_X86_REG_RIP);sp=u.reg_read(UC_X86_REG_RSP);sp=min(max(sp,STACK),STACK+0x1FFE00);ret=[x-BASE for x in struct.unpack('<64Q',u.mem_read(sp,512)) if BASE<x<BASE+SIZE][:6]
            raise SystemExit('%X stopped at %X: %s; back %s'%(rva,ip-BASE,e,' '.join('%X'%x for x in ret)))
        if u.reg_read(UC_X86_REG_RIP)!=STUB+0x1000:raise SystemExit('%X did not end: at %X'%(rva,u.reg_read(UC_X86_REG_RIP)-BASE))
        return u.reg_read(UC_X86_REG_RAX)
    def q(s,at,n):return struct.unpack('<%dQ'%n,s.u.mem_read(at,8*n))
    def start(s):
        s.call(0x335910);s.world=s.q(BASE+0x2780F60,1)[0];s.call(0x2178C0);s.manager=s.q(BASE+0x2146670,1)[0]
        u=s.u;u.reg_write(UC_X86_REG_RSP,STACK+0x1E0000);u.reg_write(UC_X86_REG_RDI,s.world);u.emu_start(BASE+0x33286B,BASE+0x3328CF)   # 331FE0: the new officers' part of the number table
t=time.time();a,b=Game(False),Game(True);a.start();b.start();print('built %.1fs, relays %d bytes'%(time.time()-t,b.relays))
for g,name in ((a,'original'),(b,'room')):
    old=g.q(g.world+0x73A50,OLD);check(len(set(old))==OLD and all(old),name+': 1851 officers')
    n=g.q(g.world+0x158+3001*8,150);check(n==old[1401:1551],name+': 3001..3150')
    r=g.q(g.manager+8,150);check(len(set(r))==150 and all(r),name+': 150 records')
old,new=b.q(b.world+0x73A50,OLD),b.q(b.world+TABLE,SLOTS)
check(new[:OLD]==old,'the long table begins as the original one');check(len(set(new))==SLOTS and all(new),'2701 officers')
check(b.q(b.world+0x158+3151*8,850)==new[OLD:],'3151..4000');check(all(y-x==0x1F0 for x,y in zip(new,new[1:])),'one block')
check(a.q(a.world+0x158,6001)[1:3001]!=() and all((x==0)==(y==0) for x,y in list(zip(a.q(a.world+0x158,6001),b.q(b.world+0x158,6001)))[:3151]),'the number table before')
check(all((x==0)==(y==0) for x,y in list(zip(a.q(a.world+0x158,6001),b.q(b.world+0x158,6001)))[4001:]),'the number table behind')
def shape(g,p):return [0 if HEAP<=x<HEAP+HEAPSIZE else x for x in g.q(p,0x1F0//8)]          # the addresses of what it owns are its own
check(all(shape(b,p)==shape(a,a.q(a.world+0x73A50+1401*8,1)[0]) for p in new[OLD:]),'the new ones are made like the old ones')
rec=b.q(b.manager+0xB5180,1000);check(rec[:150]==b.q(b.manager+8,150) and len(set(rec))==1000 and all(rec),'1000 records')
check(bytes(b.u.mem_read(rec[999],8))==bytes(b.u.mem_read(rec[0],8)),'the last record')
# the rest of the world and of the manager: the same but for the addresses of what they own
for w,size,skip in (('world',0x87288,range(0x63D0,0x7E60)),('manager',0xB5158,())):
    x,y=a.u.mem_read(getattr(a,w),size),b.u.mem_read(getattr(b,w),size);bad=[]
    for k in range(0,size&~7,8):
        p,q=struct.unpack_from('<Q',x,k)[0],struct.unpack_from('<Q',y,k)[0]
        if p!=q and not(HEAP<=p<HEAP+HEAPSIZE and HEAP<=q<HEAP+HEAPSIZE) and k not in skip:bad.append(k)
    check(not bad,w+' differs at '+' '.join('%X'%k for k in bad[:8]))
# a new game: every record in use, then each officer stands with its number; twice, the second time with only 200
def fill(g,recs,used):
    for i,r in enumerate(recs):
        g.u.mem_write(r+8,struct.pack('<HH',3001+i if i<used else 0,4))
        g.u.mem_write(r+0xC,('김'+chr(0xAC00+i)).encode('utf-16le') if i<used else b'\0'*4)
        g.u.mem_write(r+0x4A,struct.pack('<B',i&1)+b'\0'+struct.pack('<HH',160+i%60,230+i%60))
def numbers(g,slots):return [struct.unpack('<H',g.u.mem_read(p+0x10,2))[0] for p in slots]
fill(a,a.q(a.manager+8,150),150);a.call(0x206760,a.manager);ref=numbers(a,a.q(a.world+0x73A50+1401*8,150));check(ref==list(range(3001,3151)),'the original fills 150')
for used in (1000,200,0):
    fill(b,rec,used);b.call(0x206760,b.manager);got=numbers(b,new[1401:1551]+new[OLD:]);check(got==[3001+i if i<used else 0 for i in range(1000)],'%d officers fill: %d stand'%(used,sum(1 for x in got if x)))
    if used==1000:
        pa,pb=a.q(a.world+0x73A50+1401*8,150),new[1401:1551]
        check(all(bytes(a.u.mem_read(x+0x10,0x188))==bytes(b.u.mem_read(y+0x10,0x188)) for x,y in zip(pa,pb)),'the first 150 come out as in the original')
        check(bytes(b.u.mem_read(new[2700]+0x12,2))=='김'.encode('utf-16le'),'the name of the last')
print('%d checks, %d failures, %.1fs'%(checks,fails,time.time()-t));sys.exit(1 if fails else 0)
