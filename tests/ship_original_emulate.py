# ships1226-13 (user 2026-12-26 「대도서관 의존하는것도 좋은데 헤드리스나 원작기계어 또는 리프트 쪽으로 한번더 검증해야해」): the facts of the original game
# that the ships of the scenario editor (src/scenario_ship_rules.h, src/scenario_editor_ship_hooks.inl) are built on. Runs the original machine
# code (unpacked EXE, current Steam build) on a small world of ours; nothing here is a copy of the code under test.
# Run: uv run --no-project --with unicorn --with pefile --with capstone python -X utf8 tests/ship_original_emulate.py
import pathlib,re,struct,sys,pefile
from unicorn import *
from unicorn.x86_const import *
ROOT=pathlib.Path(__file__).resolve().parents[1];B=0x140000000
pe=pefile.PE(str(ROOT/'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe'),fast_load=True);IMG=bytes(pe.get_memory_mapped_image())
R=[UC_X86_REG_RCX,UC_X86_REG_RDX,UC_X86_REG_R8,UC_X86_REG_R9]
H,ST,END,TEB=0x220000000,0x300000000,0x310000000,0x320000000
class Emu:
    def __init__(s):
        u=s.u=Uc(UC_ARCH_X86,UC_MODE_64);u.mem_map(B,(pe.OPTIONAL_HEADER.SizeOfImage+0xFFFF)&~0xFFFF);u.mem_write(B,IMG)
        for a,n in((H,0x2000000),(ST,0x200000),(END,0x10000),(TEB,0x10000)):u.mem_map(a,n)
        u.mem_write(END+0x40,b'\x31\xc0\xc3');u.mem_write(END+0x50,b'\xb8\1\0\0\0\xc3')   # virtual functions answering 0 and 1
        u.reg_write(UC_X86_REG_GS_BASE,TEB);s.w(TEB+0x58,TEB+0x1000);u.mem_write(TEB+0x1000,struct.pack('<Q',TEB+0x2000)*16)
        s.next=H+0x1000000;s.stub={};s.seen=[]
        u.hook_add(UC_HOOK_CODE,s.code)
    def w(s,a,v):s.u.mem_write(a,struct.pack('<Q',v&(2**64-1)))
    def d(s,a,v):s.u.mem_write(a,struct.pack('<I',v&0xffffffff))
    def h(s,a,v):s.u.mem_write(a,struct.pack('<H',v))
    def b(s,a,v):s.u.mem_write(a,bytes([v]))
    def q(s,a):return struct.unpack('<Q',s.u.mem_read(a,8))[0]
    def i(s,a):return struct.unpack('<i',s.u.mem_read(a,4))[0]
    def c(s,a):return s.u.mem_read(a,1)[0]
    def al(s,n):a=s.next;s.next+=(n+0x1F)&~0xF;return a
    def code(s,_,a,size,__):
        f=s.stub.get(a-B)
        if f is None:return
        v=f(*[s.u.reg_read(r) for r in R]);sp=s.u.reg_read(UC_X86_REG_RSP)
        s.u.reg_write(UC_X86_REG_RAX,(v or 0)&(2**64-1));s.u.reg_write(UC_X86_REG_RIP,s.q(sp));s.u.reg_write(UC_X86_REG_RSP,sp+8)
    def ask(s,rva,*args):
        sp=ST+0x100000;s.w(sp,END);s.u.reg_write(UC_X86_REG_RSP,sp)
        for r,v in zip(R,args):s.u.reg_write(r,v&(2**64-1))
        for k,v in enumerate(args[4:]):s.w(sp+0x28+8*k,v)
        s.u.emu_start(B+rva,END,timeout=20000000)
        if s.u.reg_read(UC_X86_REG_RIP)!=END:raise SystemExit('stopped at %X'%(s.u.reg_read(UC_X86_REG_RIP)-B))
        return s.u.reg_read(UC_X86_REG_RAX)
failed=0
def check(name,got,want):
    global failed
    ok=got==want;failed+=not ok;print('OK  ' if ok else 'FAIL',name,'' if ok else 'got %s want %s'%(got,want))
WATER={11,12,13,15,16,17,18,20}   # with our four rows filled in: the rows whose +7Eh is 2
def world(tier,water=WATER,captive=False):
    e=Emu();W=H;e.w(B+0x2780F60,W);e.force=H+0x100000;e.person=H+0x110000;e.army=H+0x120000;e.cell=H+0x130000;e.land=H+0x140000
    vt=H+0x150000
    for k in range(0,0x200,8):e.w(vt+k,END+0x50)
    for o in(e.force,e.person,e.army,e.cell,e.land):e.w(o,vt)
    for n in range(21):
        f=H+0x160000+0x200*n;e.w(f,vt);e.b(f+0x7E,2 if n in water else 1);e.w(W+0x77428+8*n,f)
    for n in range(0x34):e.w(W+0xDF30+8*n,e.force)
    for n in range(0x20):e.w(W+0x73860+8*n,e.land)
    e.w(W+0x158+8*7,e.person);e.w(W+0x73A50,e.person);e.w(W+0xE270,e.cell);e.w(W+0xE270+8*100,e.cell);e.h(e.cell+0x10,3)
    e.b(e.force+0x15E,tier);e.h(e.army+0x12,7);e.b(e.army+0x10,1);e.h(e.army+0x2A,100);e.b(e.land+0x2C,2);e.h(e.land+0x2A,1)
    # what is around the functions under test: 331780 valid, 22E450 the officer's force, 234AB0 held or away, 22E690 the troop's force number
    e.stub={0x331780:lambda o,*_:1 if o else 0,0x22E450:lambda *_:e.force,0x234AB0:lambda *_:int(captive),0x22E690:lambda *_:5,0x22FB60:lambda *_:e.terrain}
    e.terrain=0x18;return e
# 1. the ship number a troop gets
for tier in(11,12,13):
    e=world(tier);e.ask(0x2436C0,e.army,0xFFFFFFFF);check('2436C0: 일반 부대, 세력 단계 %d'%tier,e.c(e.army+0x1C),tier)
    e=world(tier);e.b(e.army+0x10,2);e.ask(0x2436C0,e.army,0xFFFFFFFF);check('2436C0: 수송 부대, 세력 단계 %d'%tier,e.c(e.army+0x1C),{11:20,12:17,13:18}[tier])
e=world(13,captive=True);check('43660: 붙잡힌 무장은 11',e.ask(0x43660,e.person)&0xFF,11)
for n in range(1,21):
    e=world(13);e.ask(0x2436C0,e.army,n);check('2436C0: 번호 %d를 넘기면 %s'%(n,'그대로' if n in WATER else '세력 단계'),e.c(e.army+0x1C),n if n in WATER else 13)
# 2. rapids
for n in(11,12,13,14,15,16,17,18,19,20):
    e=world(11);e.stub[0x2C8AB0]=lambda *a:e.seen.append((a[0],a[2]&0xffffffff)) or 1;e.b(e.army+0x1C,n)
    check('2C89F0: 격류에서 배 %d'%n,(e.ask(0x2C89F0,100,0,e.army,0)&0xffffffff,e.seen),((1,[(100,5)]) if n in(12,13,17,18) else (0,[])))
    check('2C70B0: 격류에서 배 %d'%n,world(11).ask(0x2C70B0,0x18,n)&0xffffffff,int(n in(12,13,17,18)));check('2C70B0: 다른 지형에서 배 %d'%n,world(11).ask(0x2C70B0,4,n)&0xffffffff,1)
for tier in(11,12,13):
    for asks in(0,1):
        e=world(tier);e.stub.update({0x2C8D00:lambda *_:0,0x2315A0:lambda *_:e.cell,0x234570:lambda *_:0,0xEDF0:lambda *_:0})
        check('2C8AB0: 격류, 세력 단계 %d, 배를 %s'%(tier,'물음' if asks else '묻지 않음'),e.ask(0x2C8AB0,100,0,5,1,asks)&0xffffffff,int(not asks or tier in(12,13)))
# 3. the model a troop on water shows: display +834h
for n,m in((11,8),(20,8),(12,7),(17,7),(13,9),(18,9),(15,None),(16,None)):
    e=world(13);o=H+0x200000;e.w(o+0x40,e.army);e.b(e.army+0x1C,n);e.d(o+0x834,0x77);cleared=[];e.stub[0x1C9210]=lambda a,*_:cleared.append(a-o)
    e.ask(0x1C9F70,o,1);check('1C9F70: 배 %d의 모형'%n,(e.i(o+0x834),0x818 in cleared,(e.i(o+0x830),e.i(o+0x838)) if m else None),((m,False,(1,0)) if m else (0x77,True,None)))
# 4. formation number -> picture number (48x48 and the 24x24 one with an edge)
e=world(13);big=[e.ask(0x8AB6B0,0,n)&0xffff for n in range(1,21)];edge=[e.ask(0x8AB5E0,0,n)&0xffff for n in range(1,21)]
check('8AB6B0: 11 12 13 / 17~20 / 15 16',(big[10:13],big[16:20],big[14:16]),([0x1A4,0x1A5,0x1A6],[0x1A7]*4,[0x1A2]*2))
check('8AB5E0: 11 12 13 / 17~20 / 15 16',(edge[10:13],edge[16:20],edge[14:16]),([0x1B2,0x1B3,0x1B4],[0x1B5]*4,[0x1B0]*2))
# 5. a piece of a texture: AC5650(heap, name, pointer to the texture object, corners); the piece points at the object itself (+38h, mark +50h = 1)
e=Emu();heap=e.al(0x10);hv=e.al(0x100);e.w(heap,hv)
for k in range(0,0x100,8):e.w(hv+k,END+0x40)
asked=[];room=e.al(0x200);e.w(hv+0x30,END+0x80);e.stub[END+0x80-B]=lambda a,n,*_:asked.append(n) or room
e.stub[0x101D6E0]=lambda to,frm,n,*_:e.u.mem_write(to,bytes(e.u.mem_read(frm,n&0xffff)))
tex=e.al(0x40);uv=e.al(0x20);e.u.mem_write(uv,struct.pack('<8f',0,0,.25,0,0,.5,.25,.5));name=e.al(16);e.u.mem_write(name,b'ship\0')
held=e.al(8);e.w(held,tex);r=e.ask(0xAC5650,heap,name,held,uv)
check('AC5650: 조각',(r==room,asked[0]&0xffffffff,e.q(r)-B,e.i(r+8),e.q(r+0x10)-r,bytes(e.u.mem_read(r+0x18,0x20))==bytes(e.u.mem_read(uv,0x20)),e.q(r+0x38)-tex,e.q(r+0x40),e.q(r+0x48)==heap,e.c(r+0x50)),
    (True,0x65,0x1687C88,1,0x60,True,0,0,True,1))
# 6. the pool of model instances: 1C7390 takes the LAST ready one and 1CB0D0 puts one back as the last (a loop of take and put
# back would meet the same one for ever: what does not fit is kept aside until the right one is found)
e=Emu();e.stub.update({0xFFACA0:lambda *_:0});iat=END+0x40
mgr=e.al(0x4800);e.d(mgr+0x14,1);N=6;LS=B+0x1B5F9E0
heads,tails,counts=e.al(64),e.al(64),e.al(64);e.w(LS+8,1);e.w(LS+0x10,heads);e.w(LS+0x18,tails);e.w(LS+0x28,counts);e.d(LS+0x40,8)
hid=e.al(8);e.d(hid,3);e.w(mgr+14000+9*16,hid);inst=[e.al(0x40) for _ in range(N)];arr=e.al(8*N)
for k,o in enumerate(inst):e.d(o+8,9);e.d(o+0xC,k);e.w(arr+8*k,o)
e.w(mgr+0x40+9*0x90,arr);e.w(mgr+0x48+9*0x90,N);e.w(mgr+0x50+9*0x90,N)
nodes=[e.al(0x18) for _ in range(N)]
for k,o in enumerate(nodes):e.w(o,k);e.w(o+8,nodes[k+1] if k+1<N else 0);e.w(o+0x10,nodes[k-1] if k else 0)
e.w(heads+8*3,nodes[0]);e.w(tails+8*3,nodes[-1]);e.w(counts+8*3,N);e.w(LS+0x30,N)
pe.parse_data_directories([pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_IMPORT']])
for dll in getattr(pe,'DIRECTORY_ENTRY_IMPORT',[]):
    for im in dll.imports:e.w(im.address,END+0x40)
take=lambda:inst.index(x) if (x:=e.ask(0x1C7390,mgr,9,0)) in inst else None
back=lambda k:e.ask(0x1CB0D0,mgr,inst[k])
got=[take(),take()];back(got[0]);got+=[take() for _ in range(5)];none=e.ask(0x1C7390,mgr,9,0)
check('1C7390·1CB0D0: 맨 뒤에서 꺼내고 맨 뒤로 돌려줌, 비면 0',(got,none&0xffffffff),([5,4,5,3,2,1,0],0))
check('1C7390: 번호 0x61부터는 0',e.ask(0x1C7390,mgr,0x61,1)&0xffffffff,0)
# 7. a new ruler: 28F910(old ruler, new ruler) writes his number into the SAME force record; the record and its number stay
e=world(13);new=H+0x310000;e.w(new,H+0x150000);e.h(new+0x10,1234);e.h(e.person+0x10,7);e.h(e.force+0x10,7);e.b(e.force+0x15E,13)
nothing=H+0x320000;e.w(nothing,H+0x328000)
for k in range(0,0x400,8):e.w(H+0x328000+k,END+0x40)
for o in(0x85DB8,0x85DC8):e.w(H+o,nothing)
writes=set();e.u.hook_add(UC_HOOK_MEM_WRITE,lambda _,t,a,n,v,__:writes.add((a-e.force,n)),begin=e.force,end=e.force+0x267)
def step(u,a,n,__):   # the calls that have nothing to do with the record answer with an empty object
    if 0x28F910<=a-B<=0x28FD34 and u.mem_read(a,1)[0]==0xE8:
        t=a+5+struct.unpack('<i',u.mem_read(a+1,4))[0]-B
        if t not in(0x331780,0x22E450):u.reg_write(UC_X86_REG_RAX,nothing if t not in(0x26A270,0x22CA70,0x22CA90) else 0);u.reg_write(UC_X86_REG_RIP,a+n)
e.stub[0x331780]=lambda o,*_:int(o in(e.person,new,e.force))
e.u.hook_add(UC_HOOK_CODE,step)
e.ask(0x28F910,e.person,new,0,0)
check('28F910: 세력 기록에서 바뀌는 칸은 군주 번호',(sorted(writes),struct.unpack('<H',e.u.mem_read(e.force+0x10,2))[0],e.c(e.force+0x15E)),([(0x10,2)],1234,13))
# 8. a formation row: every reader takes the encoded copy (+0A8h..+0B0h, eight words, decoded by vt+48h) and, once the copy is closed (end = begin), the plain bytes
GET={0x2B24D0:(0x7F,0,5,30),0x2B4AA0:(0x83,3,1,45),0x2B4A10:(0x84,4,3,70),0x2B4B30:(0x85,5,5,60),0x2AC010:(0x86,6,7,40)}
def row(closed):
    e=world(13);f=e.q(H+0x77428+8*13);c=e.al(0x20);vt=e.al(0x200);e.w(f,vt);e.w(vt+0x48,END+0x90);e.asked=[]
    for k in range(8):e.d(c+4*k,0x40+k)
    e.w(f+0xA8,c);e.w(f+0xB0,c if closed else c+0x20)
    for k in range(0x7F,0x87):e.b(f+k,k-0x70)
    e.stub[0x22F7A0]=lambda *_:77;e.stub[END+0x90-B]=lambda o,code,key,seed:e.asked.append((code&0xff,key&0xff,seed&0xffffffff)) or 9
    e.f=f;return e
for a,(at,word,key,cap) in GET.items():
    e=row(False);check('%X: 암호화된 사본 %d번 칸'%(a,word),(e.ask(a,e.f)&0xff,e.asked),(9,[(0x40+word,key,77)]))
    e=row(True);check('%X: 사본을 닫으면 평문 +%Xh'%(a,at),(e.ask(a,e.f)&0xff,e.asked),(at-0x70,[]))
    e=row(True);e.b(e.f+at,200);check('%X: 평문에는 상한이 없음'%a,e.ask(a,e.f)&0xff,200)
for n in(0,1):
    e=row(False);check('2B3860(%d): 암호화된 사본'%n,(e.ask(0x2B3860,e.f,n)&0xff,e.asked),(9,[(0x41+n,7,77)]))
    e=row(True);check('2B3860(%d): 닫으면 평문'%n,(e.ask(0x2B3860,e.f,n)&0xff,e.asked),(0x10+n,[]))
# 원거리 (user 2026-12-26 「원거리라는게 누선 안행처럼 인접한 2헥스까지 공격하는기능이야?」): 2C9080(force, row) = bit 0 of +0A6h once the copy is closed, and the reach
# of an attack is (its answer != 0) + 1 cells at every place that makes one: setne; inc behind the calls 16DCE8, 16DD0F (who joins a fight), 170331 (전법), 88CFF4 (screen)
for flag,far in((0,0),(1,1),(2,0),(3,1)):
    e=row(True);e.b(e.f+0xA6,flag);who=e.al(0x200);check('2C9080: 닫은 사본, 표시 %d'%flag,e.ask(0x2C9080,who,e.f)&0xffffffff,far)
for call in(0x16DCE8,0x16DD0F,0x170331,0x88CFF4):
    e=Emu();got=[]
    for answer in(0,1):
        for r in(UC_X86_REG_RBX,UC_X86_REG_RCX):e.u.reg_write(r,0)
        e.u.reg_write(UC_X86_REG_RAX,answer);at=call+5;end=next(at+k for k in range(20) if IMG[at+k:at+k+2] in(b'\xff\xc3',b'\xff\xc1'))+2
        e.u.emu_start(B+at,B+end);got.append(e.u.reg_read(UC_X86_REG_RBX if IMG[end-1]==0xC3 else UC_X86_REG_RCX)&0xffffffff)
    check('%X: 공격 반경(칸)'%call,got,[1,2])
# 8b. what the record of a picture says of it (ships1226-14): 9318A0 -> 931B20 -> 8AAFC0 -> 8AAD30 -> E13650 -> AD51B0(table, name, piece, again) on a table of
# one record: +0 = the kind our hook_picture has to wait for, +8 = the piece, +10h = the table; the name of the record stays when another piece comes into it.
# Without 'again' a record that holds something is left alone and the answer is 0
kind=int(re.search(r'PieceKind=(\d+);',(ROOT/'src/scenario_editor_ship_marks.inl').read_text(encoding='utf-8')).group(1))
e=Emu();table,named,record=e.al(0x400),e.al(0x80),e.al(0x40);vt=e.al(0x100);e.w(table+0xB8,vt);e.w(table+0x28,table+0x48)   # nobody listens
e.w(vt+8,END+0x90);e.w(vt+0x18,END+0xA0);e.w(vt+0x20,END+0xA0);e.stub[END+0x90-B]=lambda *_:named;e.stub[END+0xA0-B]=lambda *_:1
e.stub[0xFFACA0]=lambda *_:0;name=e.al(0x40);e.u.mem_write(name,b'flag_icon\0');e.u.mem_write(named+0x30,b'flag_icon\0');e.w(named,record);e.d(record,0xffffffff);e.h(record+0x18,5);e.d(table+0x2F4,1)
one,two=e.al(0x60),e.al(0x60)
for piece,again,holds in((one,1,one),(two,0,one),(two,1,two)):
    r=e.ask(0xAD51B0,table,name,piece,again)
    check('AD51B0: 그림 기록(다시 %d)'%again,(r==(record if again else 0),e.i(record),e.q(record+8)==holds,e.q(record+0x10)==table,struct.unpack('<H',e.u.mem_read(record+0x18,2))[0],bytes(e.u.mem_read(named+0x30,9))),(True,kind,True,True,5,b'flag_icon'))
# 9. what the hooks keep of an entry (its first bytes, then a jump behind them) answers as the entry does
def relay(e,a,n):
    r=END+0x1000;e.u.mem_write(r,bytes(IMG[a:a+n])+b'\xff\x25\0\0\0\0'+struct.pack('<Q',B+a+n));return r-B
check('2C70B0: 18B410의 부르는 자리',(IMG[0x18B4D1],0x18B4D6+struct.unpack('<i',IMG[0x18B4D2:0x18B4D6])[0]),(0xE8,0x2C70B0))
for tier in(11,12,13):   # 18B410(no troop, cell, force, ...) asks 2C70B0(18h, the stage of the force) with the force's number in rbx
    e=world(tier);e.stub.update({0x233310:lambda *_:e.land,0x22F830:lambda *_:100,0x2C8AB0:lambda *_:1})
    e.stub[0x2C70B0]=lambda t,n,*_:e.seen.append((t&0xffffffff,n&0xff,e.u.reg_read(UC_X86_REG_RBX),e.q(e.u.reg_read(UC_X86_REG_RSP))-B)) or 0
    check('18B410: 부대 없는 길찾기의 격류, 단계 %d'%tier,(e.ask(0x18B410,0,e.cell,5,0,0,0,0)&0xffffffff,e.seen),(0,[(0x18,tier,5,0x18B4D6)]))
for a in(0x8AB6B0,0x8AB5E0):
    e=Emu();check('%X: 이어 부르기 1..24'%a,[e.ask(relay(e,a,5),0,n)&0xffffffff for n in range(1,25)],[e.ask(a,0,n)&0xffffffff for n in range(1,25)])
# 10. a trait whose one work is its ship (light_ship_trait). 331780 and 235C10 are the original's own here (a stub that always said yes hid the point): a new trait
# (256..355) without an effect 1 is not there at all; with one, an officer has it while bit 4 of its flags is on, which 206860 sets
def traits(ident,flags,effect,value=0,second=0):
    e=world(11);t=H+0x400000;vt=H+0x3F0000;del e.stub[0x331780]
    for k in range(0,0x200,8):e.w(vt+k,END+0x50)
    e.w(vt+0x18,B+0x235C10)
    for n in range(356):e.w(H+0x7DD18+8*n,t+0xE8*n);e.w(t+0xE8*n,vt)
    x=e.trait=t+0xE8*ident;e.b(x+0xBF,flags);e.b(x+0xB6,effect);e.h(x+0xB8,value);e.b(x+0xBA,second);e.h(x+0xBC,4 if second else 0);e.h(x+0xB4,0xFFFF);e.h(e.person+0x118,ident);return e
rules=(ROOT/'src/scenario_ship_rules.h').read_text(encoding='utf-8');ONLY=int(re.search(r'ShipOnlyEffect=(\d+)[,;]',rules).group(1))
for ident,flags,effect,alive,has in((5,0x10,0,1,1),(5,0,0,1,0),(5,0x0F,0,1,0),(256,0,0,0,1),(355,0x10,0,0,1),(355,0,ONLY,1,0),(355,0x10,ONLY,1,1),(256,0x10,ONLY,1,1),(355,0x10,5,1,1)):
    e=traits(ident,flags,effect);name='개성 %d, 표시 %02X, 효과1 %d'%(ident,flags,effect)
    check('331780: '+name,e.ask(0x331780,e.trait)&0xffffffff,alive)
    check('2346A0·232030: '+name,(e.ask(0x2346A0,e.person,ident)&0xffffffff,e.ask(0x232030,e.person,0)&0xffff),(1,ident) if has else (0,0))
for effect in(0,ONLY,5):
    e=traits(355,0,effect);e.ask(0x206860);x=e.trait;check('206860: 새 개성, 효과1 %d'%effect,(e.c(x+0xBF)&0x10,e.c(x+0xBE)),(0x10,5) if effect else (0,0))
# bits 1 and 3 of the flags: the trait shows with a fighting troop / a supply troop (234560 = formation 19 or 20 picks which one 1707A0 is asked for). 206860 gives an
# effect that is for fighting only (55DC70 leaves out 4..8 ...) bits 4 and 1: what light_ship_trait gives a trait with a ship
model=(ROOT/'src/scenario_ship_model.h').read_text(encoding='utf-8');bits=[int(v,16) for v in re.search(r'TraitOn=(0x\w+),TraitOnTroop=(0x\w+),TraitOnSupply=(0x\w+);',model).groups()]
for effect,flags in((4,bits[0]|bits[1]),(ONLY,sum(bits))):e=traits(355,0,effect);e.ask(0x206860);check('206860: 효과1 %d의 표시'%effect,e.c(e.trait+0xBF),flags)
e=traits(355,bits[0]|bits[1],ONLY);check('1707A0: 배만 정한 개성은 전투 부대(1)에서 보이고 수송 부대(3)에서 안 보임',[e.ask(0x1707A0,e.trait,n)&0xffffffff for n in(1,3)],[1,0])
for land,supply in((3,0),(19,1),(20,1)):e=world(11);e.b(e.army+0x1B,land);check('234560: 육상 진형 %d'%land,e.ask(0x234560,e.army)&0xff,supply)
# the windows that list traits ask 89D800(column, trait): 0 = 부대 창, 1 = the window of a troop about to leave (7F9170), 2 and 4 = the lists. A trait whose one work is its ship shows in
# each as an ordinary one does (조타 51, 수전 19); the number used before (40) did not in column 1 (gamecheck1227-5, 「편집기 신개성이 출진화면에선 안보이네?」)
shown=lambda effect:[c for c in range(22) if traits(355,bits[0]|bits[1],effect).ask(0x89D800,c,355)&0xffffffff]
check('89D800: 배만 정한 개성이 보이는 창 = 수전·조타와 같음',(shown(ONLY),shown(40)),(shown(19),[0,2,4,12]));check('89D800: 조타(51)도 같음',shown(51),shown(19))
def sums(*a):
    e=traits(*a);buf=e.al(0x200);e.u.mem_write(buf,b'\xff'*0x1FC);e.ask(0x26BBE0,e.army,0,buf,0,0);return list(struct.unpack('<127i',e.u.mem_read(buf,0x1FC)))
none=sums(355,0x10,0);check('26BBE0: 배만 정한 개성(효과1 %d, 값 0)은 효과가 없는 개성과 같은 합'%ONLY,(sums(355,0x10,ONLY),sum(none)),(none,0))
check('26BBE0: 견줄 것(효과1 5, 값 7)은 합이 다름',[(i,v) for i,v in enumerate(sums(355,0x10,5,7)) if v],[(5,7)])
# 10a. 「출진 화면에 보이기」 (edui1227 8-4, src/scenario_editor_rules_hooks.inl sortie): the one question of 7F9170 that is answered there, what the original says to it for every pair of
# effects, and the original's own loop run with the three answers: only the names change, the trait that is not alive and the two rules of the siege formations stay
hooks=(ROOT/'src/scenario_editor_rules_hooks.inl').read_text(encoding='utf-8');shut={int(v) for v in re.search(r'off\[56\]=\{([\d,]+)\}',(ROOT/'src/scenario_editor_model.h').read_text(encoding='utf-8')).group(1).split(',')}
site=0x7F9170+int(re.search(r'GA\(GA_7F9170\)\+(0x[0-9A-F]+),GA\(GA_89D800\)',hooks).group(1),16)
check('7F9306: mov edx,r14d; mov ecx,edi; call 89D800; test eax,eax; je',(IMG[site-5:site+1],site+5+struct.unpack_from('<i',IMG,site+1)[0],IMG[site+5:site+9]),(bytes.fromhex('418BD68BCFE8'),0x89D800,bytes.fromhex('85C00F84')))
e=traits(5,0x10,5);said={}
for one in range(127):
    for two in(0,5,40):e.b(e.trait+0xB6,one);e.b(e.trait+0xBA,two);said[one,two]=int((e.ask(0x89D800,1,5)&0xffffffff)!=0)
names=lambda n:int(1<=n<=126 and n not in shut);check('89D800(1): 효과 두 칸의 답 = sortie_effect',{k:v for k,v in said.items() if v!=(names(k[0]) or names(k[1]))},{})
def window(siege,modes,gone=()):   # five traits of the leader: 5 named by the original, 6 not, 7 only with a siege formation (12), 8 only without (37), 9 not named and not alive
    e=traits(5,0x10,5);t=e.trait-0xE8*5;o=e.al(0x400);chips={};own=e.al(0x600);named=[];at=[];asked=[]
    for ident,effect,cond in((5,5,1),(6,40,1),(7,5,12),(8,5,37),(9,40,1)):x=t+0xE8*ident;e.b(x+0xBF,0x10);e.b(x+0xB6,effect);e.b(x+0xBA,0);e.b(x+0xA4,cond)
    for k in range(9):e.h(e.person+0x118+2*k,5+k if k<5 else 0);x=e.al(0x100);chips[x]=k;e.w(x,H+0x3F0000);e.w(o+0x220+8*k,x)
    e.w(o+0x210,own);e.d(o+0x178,7);e.d(o+0x184,1);e.w(o+0x218,own);e.b(H+0x160000+0x200+0xA6,2 if siege else 0)
    e.stub.update({a:lambda *_:0 for a in(0x7C71E0,0x932D40,0x85E750,0x859660)});e.stub[0x85ED10]=lambda c,s,*_:named.append((chips[c],(s-0x10-t)//0xE8)) or 0
    if gone:e.stub[0x331780]=lambda x,*_:int((x-t)//0xE8 not in gone) if t<=x<t+0xE8*356 else 1
    def ask(col,ident,*_):
        ident&=0xffffffff;asked.append((col,ident,e.q(e.u.reg_read(UC_X86_REG_RSP))-B));was=names(e.c(t+0xE8*ident+0xB6)) or names(e.c(t+0xE8*ident+0xBA))
        return {1:1,2:0}.get(modes.get(ident,0),was) if ident else 0
    if modes is not None:e.stub[0x89D800]=ask
    e.w(ST+0x100000,END);e.u.reg_write(UC_X86_REG_RSP,ST+0x100000);e.u.reg_write(UC_X86_REG_RCX,o);e.u.emu_start(B+0x7F9170,B+0x7F9408,timeout=20000000);assert e.u.reg_read(UC_X86_REG_RIP)==B+0x7F9408
    return named,asked
row=lambda *v:list(enumerate(v))
check('7F9170: 원작 그대로, 보통 진형과 병기 진형',(window(0,None)[0],window(1,None)[0]),(row(5,8),row(5,7)))
check('7F9170: 줄이 없으면 원작과 같음',(window(0,{})[0],window(1,{})[0]),(row(5,8),row(5,7)))
check('7F9170: 6을 항상 보이기',(window(0,{6:1})[0],window(1,{6:1})[0]),(row(5,6,8),row(5,6,7)))
check('7F9170: 5를 숨기기, 6을 항상 보이기',window(0,{5:2,6:1})[0],row(6,8))
check('7F9170: 병기 진형 규칙은 「항상」에도 그대로',(window(0,{7:1,8:1})[0],window(1,{7:1,8:1})[0]),(row(5,8),row(5,7)))
check('7F9170: 살아 있지 않은 개성은 「항상」에도 안 나옴',(window(0,{9:1})[0],window(0,{9:1},(9,))[0]),(row(5,8,9),row(5,8)))
check('7F9170: 묻는 것은 열 1, 그 자리뿐',{(c,r) for c,_,r in window(0,{})[1]},{(1,site+5)})
# 10b. the card of an officer: 8FD470(holder) asks 2B51D0 for his policy and hands nothing but its +3Ch and his level on, so another policy there = its words
def card(other):
    e=world(11);o=e.al(0x200);w=e.al(0x100);t=e.al(0x100);pol=e.al(0x100);mine=e.al(0x100);said=[];lit=[]
    e.w(o+0x1A8,w);e.w(o+0x1B0,e.person);e.w(w,t);e.w(t+0xC8,END+0x40);e.b(e.person+0x182,2)
    e.stub.update({0x331780:lambda*a:1,0x234520:lambda*a:0,0x234AB0:lambda*a:0,0x2B51D0:lambda p,*a:mine if other and p==e.person else pol,0x2ABF60:lambda*a:5,0x755940:lambda *a:said.append(a[:3]) or 0})
    e.ask(0x8FD470,o);return said==[(w,(mine if other else pol)+0x3C,7)]
check('8FD470: 정책을 묻는 답의 +3Ch와 단계만 넘김',(card(False),card(True)),(True,True))
# 10c. the places of the hooks: the bytes each entry of ours expects (whole instructions that mean the same anywhere), a call of the named function at each call site, the
# named function in each slot of a list's columns, and the calls that hook_total and hook_reach know by their return address
import capstone
dis=capstone.Cs(capstone.CS_ARCH_X86,capstone.CS_MODE_64);dis.detail=True
text=(ROOT/'src/scenario_editor_ship_hooks.inl').read_text(encoding='utf-8');forms=(ROOT/'src/scenario_editor_form_hooks.inl').read_text(encoding='utf-8')
REG=dict(Rax=0,Rbx=3,Rbp=5,Rsi=6,Rdi=7,R12=12,R14=14,R15=15);leads=lambda a:(IMG[a],a+5+struct.unpack_from('<i',IMG,a+1)[0])
entries=re.findall(r'\{GA_([0-9A-F]+),\{((?:0x[0-9A-F]{2},?)+)\},(\d+),to\((&\w+)\),(\w+)',text);sites=re.findall(r'\{GA_([0-9A-F]+),GA_([0-9A-F]+),(NoReg|R\w+),',text);slots=re.findall(r'\{GA_([0-9A-F]+),GA_([0-9A-F]+),to\(',text)
check('훅 자리 수',(len(entries),len(sites),len(slots)),(10,58,7))
for at,b,n,_,then in entries:
    a,n=int(at,16),int(n);want=bytes(int(x,16) for x in b.strip(',').split(','));check('입구 '+at,(IMG[a:a+n].hex(),n),(want.hex(),len(want)))
    kept=list(dis.disasm(bytes(IMG[a:a+n]),a));check('입구 %s: 옮긴 명령'%at,(sum(i.size for i in kept),[i.mnemonic for i in kept if then!='nullptr' and ('rip' in i.op_str or i.group(capstone.CS_GRP_CALL) or i.group(capstone.CS_GRP_JUMP))]),(n,[]))
for at,to,_ in sites:check('부르는 곳 %s -> %s'%(at,to),leads(int(at,16)),(0xE8,int(to,16)))
for at,to in slots:check('목록 열 %s -> %s'%(at,to),struct.unpack_from('<Q',IMG,int(at,16))[0]-B,int(to,16))
known=[re.findall(r'GA_([0-9A-F]+)',x) for x in re.findall(r'from_list\(from,\{([^}]*)\}',forms)];check('돌아갈 자리로 아는 곳',[len(x) for x in known],[5,2])
for group,to in zip(known,(0x2AAE20,0x2C9080)):
    for at in group:check('부르는 곳 %s -> %X'%(at,to),leads(int(at,16)),(0xE8,to))
# 22E2A0(troop) comes right before 2C9080 at the twelve places where the reach of a troop is asked, and its answer is the force handed on
owners=[int(a,16) for a,t,_ in sites if t=='22E2A0'];check('부대를 먼저 묻는 곳',len(owners),12)
for a in owners:
    seen=[]
    for i in dis.disasm(bytes(IMG[a+5:a+5+80]),a+5):
        if i.group(capstone.CS_GRP_CALL) or i.group(capstone.CS_GRP_RET):seen.append(i.op_str);break
        if i.group(capstone.CS_GRP_JUMP):seen.append('jump')
        if i.mnemonic=='mov' and i.op_str=='rcx, rax':seen.append('force')
        elif any(i.reg_name(r) in('rcx','ecx') for r in i.regs_access()[1]):seen.append('other')
    check('%X: 부대의 세력 → 2C9080'%a,seen,['force','0x2c9080'])
# 11. 사거리 3칸 (ships1226-16, user 2026-12-26 「판옥선은 누선보다 사거리가 1 길었으면 좋겠네」): the seven places of native_expert_links.inl range_sites, with the stub
# that file writes there (its bytes are read from the source, not copied here). What the stub calls is a stand-in: tests/host_consumers_fixture.cpp has its rule.
SRC=(ROOT/'src/native_expert_links.inl').read_text(encoding='utf-8');hexes=lambda t:bytes(int(x,16) for x in re.findall(r'0x([0-9A-Fa-f]{2})\b',t))
SITES=[(int(a,16),hexes(g),int(n),hexes(o),int(m),int(k)) for a,g,n,o,m,k in re.findall(r'\{GA\(GA_([0-9A-F]+)\),\{([^}]*)\},(\d+),\s*\{([^}]*)\},(\d+),(\d+)\}',SRC)]
part=lambda n:hexes(re.search(r'const unsigned char %s\[\]=\{([^}]*)\}'%n,SRC[SRC.index('range_emit_stub(Obj at'):]).group(1))
check('일곱 자리',[hex(x[0]) for x in SITES],[hex(x) for x in(0x16DCE8,0x16DD0F,0x170331,0x1F8B7,0x2CB971,0x2CCACC,0x88CFF4)])
OURS,NEAR=END+0xC0,0x13FF00000
def put_stubs(e):
    e.u.mem_map(NEAR,0x10000)
    for i,(a,_,_,ops,_,skip) in enumerate(SITES):
        at=NEAR+i*64;e.u.mem_write(at,part('head')+struct.pack('<Q',OURS)+part('call')+ops+part('tail')[:4]+bytes([skip,0xC3]));e.u.mem_write(B+a,b'\xE8'+struct.pack('<i',at-(B+a+5)))
def spoil(e):   # what a called function may leave behind in the registers it does not have to keep
    for k,r in enumerate((UC_X86_REG_RCX,UC_X86_REG_RDX,UC_X86_REG_R8,UC_X86_REG_R9,UC_X86_REG_R10,UC_X86_REG_R11)):e.u.reg_write(r,0x5A5A000000000000+k)
KEPT=(UC_X86_REG_RBX,UC_X86_REG_RBP,UC_X86_REG_RSI,UC_X86_REG_RDI,UC_X86_REG_R12,UC_X86_REG_R13,UC_X86_REG_R14,UC_X86_REG_R15,UC_X86_REG_RSP)
VOLATILE={'rax','rcx','rdx','r8','r9','r10','r11'};whole=lambda r:{'eax':'rax','ax':'rax','al':'rax','ecx':'rcx','cx':'rcx','cl':'rcx','edx':'rdx','dx':'rdx','dl':'rdx'}.get(r,re.sub(r'^(r\d+)[dwb]$',r'\1',r))
for a,guard,n,ops,m,skip in SITES:
    check('%X: 원작 바이트, 부르는 함수, 건너뛰는 길이'%a,(bytes(IMG[a:a+n])==guard[:n],a+5+struct.unpack('<i',IMG[a+1:a+5])[0],5+skip,len(ops)),(True,0x2C9080,n,m))
    def leave(mine,answer):   # every register the code behind may rely on, after the arithmetic of the original or our stub
        e=Emu()
        if mine:put_stubs(e)
        def said(*_):spoil(e);return answer
        e.stub={OURS-B if mine else 0x2C9080:said}
        for k,r in enumerate(KEPT[:-1]):e.u.reg_write(r,0x1000*k)   # rbx is 0 there: 16DC50 comes with the answer it has so far (setne bl; inc ebx)
        e.u.reg_write(UC_X86_REG_RSP,ST+0x100000);e.u.emu_start(B+a,B+a+n,timeout=5000000)
        return [e.u.reg_read(r) for r in KEPT]+[e.u.reg_read(UC_X86_REG_RIP)-B-a],e.u.reg_read(UC_X86_REG_RCX)&0xffffffff
    x1,x2=leave(False,0),leave(False,1);y1,y2,y3=(leave(True,k) for k in(1,2,3));sets_rcx=a in(0x1F8B7,0x2CCACC,0x88CFF4)
    same=lambda x,y:x[0]==y[0] and (not sets_rcx or x[1]==y[1]);check('%X: 1칸과 2칸은 원작과 같은 레지스터'%a,(same(x1,y1),same(x2,y2)),(True,True))
    moved=[k for k in range(len(KEPT)) if x1[0][k]!=x2[0][k]];three=[(x2[0][k]-x1[0][k],y3[0][k]-x1[0][k]) for k in moved] or [(x2[1]-x1[1],y3[1]-x1[1])]
    check('%X: 3칸은 한 칸 더'%a,three,[(1,2)])
    left,known=set(),{'rcx'} if sets_rcx else set()   # nothing behind it reads a register that the original's own small function happened to keep
    for i in dis.disasm(bytes(IMG[a+n:a+n+80]),a+n):
        r,w=i.regs_access();name=lambda q:whole(i.reg_name(q));left|={name(q) for q in r if name(q) in VOLATILE}-known
        if 'rflags' not in known and any(i.reg_name(q)=='rflags' for q in r):left.add('rflags')
        known|={name(q) for q in w}
        if i.group(capstone.CS_GRP_CALL) or i.group(capstone.CS_GRP_JUMP) or i.group(capstone.CS_GRP_RET):break
    check('%X: 뒤 코드가 읽는, 남아 있을 수 없는 레지스터'%a,left,set())
def sea(reach,mine):   # two troops of hostile forces on the water, formation rows as the game has them (200 bytes each, copies closed); reach: cells of a formation
    e=world(13);rows=e.al(200*21)
    for n in range(21):
        f=rows+200*n;e.w(H+0x77428+8*n,f);e.b(f+0x7E,2);e.b(f+0xA6,reach.get(n,1)>1)
    e.cells={100+220*100:1,0:2};e.armies={k:e.al(0x80) for k in(1,2)}
    for k,o in e.armies.items():e.w(H+0x7E838+8*k,o);e.h(o+0x16,5000);e.h(o+0x10,1)
    where={};e.where=where
    e.stub.update({0x232F60:lambda c,*_:where.get(c,0),0x22E2A0:lambda *_:e.force,0x22E690:lambda o,*_:1 if o==e.armies[1] else 2,0x2CC630:lambda *_:1,0x2B7450:lambda *_:e.target,0x22F830:lambda c,*_:e.at[c]})
    if mine:
        put_stubs(e)
        def ours(force,row,*_):n=(row-rows)//200;spoil(e);return reach.get(n,1)
        e.stub[OURS-B]=ours
    e.rows=rows;return e
def stand(e,ship,here,there):
    e.at={}
    for k,h in((1,here),(2,there)):
        c=e.al(0x40);e.w(c,e.q(e.cell));e.b(c+0x10,3);e.w(H+0xE270+8*h,c);e.where[c]=k;e.at[c]=h;o=e.armies[k];e.h(o+0x2A,h);e.b(o+0x1C,ship if k==1 else 13);e.b(o+0x1B,1)
    e.target=there;return e
FAR={1:1,2:2,3:3,11:1,13:2,15:3}
for mine in(False,True):
    for ship,cells in((11,1),(13,2),(15,3)):
        want=cells if mine else min(cells,2);hit,arrived=[],[]
        for there in(100+220*101,100+220*102,100+220*103,100+220*104,103+220*100,97+220*101):
            here=100+220*100;d=Emu().ask(0x2ACB80,here,there)&0xffffffff
            e=stand(sea(FAR,mine),ship,here,there);hit.append((d,e.ask(0x2CC790,here,there)&0xffffffff==1))
            e=stand(sea(FAR,mine),ship,here,there);o=e.armies[1];e.b(o+0x37,5);e.h(o+0x3A,there);e.b(o+0x24,0);arrived.append((d,e.ask(0x2CB810,e.force,o)&0xffffffff==1))
        who='%s, 배 %d'%('모드의 연결' if mine else '원작',ship)
        check('2CC790: 물 위의 두 부대, 칠 수 있는 거리 (%s)'%who,hit,[(d,d<=want) for d,_ in hit]);check('2CB810: 명령의 공격 거리 (%s)'%who,arrived,[(d,d<=want) for d,_ in arrived])
for land,arg in((1,3),(3,4)):   # 16DC50(cell, 27, the land formation, the ship, troop): the reach of who joins a fight, on land and on water
    for n,cells in((3,3),(13,2),(15,3),(11,1)):
        e=stand(sea(FAR,True),15,100+220*100,100+220*101);e.b(e.land+0x2C,2 if arg==4 else 1);e.stub[0x233310]=lambda *_:e.land;row=e.rows+200*n
        check('16DC50: 싸움에 끼는 거리, 진형 %d (%s)'%(n,'물' if arg==4 else '땅'),e.ask(0x16DC50,100+220*100,0x1B,row if arg==3 else 0,row if arg==4 else 0,e.armies[1])&0xffffffff,cells)
# 12. the five values of a troop (ships1226-24). Each function runs to its end twice: with the row's own value, and with our relay on its CALL (mov r8,<the register of the
# table>; jmp): r8 is the troop, the row is the troop's, the answer is the same for the same value, and 2AC5A0 shows that another value makes another answer.
SITE={int(a,16):(int(t,16),REG.get(r)) for a,t,r in sites}
def troop(e,place):
    e.rows=e.al(200*21);empty=e.al(0x100)
    for n in range(21):e.w(e.rows+200*n,H+0x150000);e.w(H+0x77428+8*n,e.rows+200*n)
    e.h(e.army+0x16,5000);e.b(e.army+0x1B,place);e.b(e.army+0x1C,13)
    e.stub.update({a:(lambda v:lambda *_:v)(v) for a,v in {0x22E2A0:e.force,0x41E4B0:100,0x571630:empty,0x3EC1A0:empty,0x7AB6A0:empty,0x22CB80:place}.items()})
    for a in(0x26BBE0,0x2A8160,0x4C7DD0,0x2B6F80,0xBF1B0,0x3ED7C0,0x3EC910,0x3ED810,0x3EC920,0x368F20,0x22DB30,0x22D170,0x711B0,0x70C50):e.stub[a]=lambda *_:0
    e.stub[0xFFC6A0]=lambda *_:e.u.reg_read(UC_X86_REG_RAX);return e
for site,start,late in((0x2B268F,0x2B2550,0),(0x2B451A,0x2B4460,1),(0x2B481A,0x2B4750,1),(0x2AC68F,0x2AC5A0,0),(0x2AC186,0x2AC0A0,1)):
    get,reg=SITE[site]
    def run(value,ours):
        e=troop(world(13),3);seen=[]
        def said(row,_,r8,*__):seen.append((row==e.rows+600,r8==e.army));spoil(e);return value
        e.stub[get]=said
        if ours:e.u.mem_map(NEAR,0x10000);e.u.mem_write(NEAR,bytes([0x4D if reg>7 else 0x4C,0x8B,0xC0|(reg&7)])+b'\xff\x25\0\0\0\0'+struct.pack('<Q',B+get));e.u.mem_write(B+site,b'\xE8'+struct.pack('<i',NEAR-(B+site+5)))
        v=e.ask(start,*((0,e.army,0,e.rows+600,0,0,0,0) if late else (e.army,e.rows+600)))&0xffffffff;return (v,e.u.reg_read(UC_X86_REG_XMM0)&0xffffffff),[x[0] for x in seen],[x[1] for x in seen]
    a,b,c=run(40,False),run(40,True),run(90,True)
    check('%X: 부르는 자리의 부대와 진형 줄'%start,(b[1:],c[1:],a[1]),(([True],[True]),([True],[True]),[True]));check('%X: 이어 부르기'%start,b[0],a[0])
    if start==0x2AC5A0:check('2AC5A0: 값이 다르면 답이 다름',c[0]!=b[0],True)
# 13. 88D07C, in the middle of a function: the relay of write_relay puts the words into rdx and keeps what the code behind it still reads
def words(mine):
    e=world(13);o,row=e.al(0x500),e.al(0x100);e.w(o+0x478,row);e.w(o+0x470,e.army);asked=[]
    for k,r in enumerate(KEPT[:-1]):e.u.reg_write(r,0x1000*k)
    for k,r in enumerate((UC_X86_REG_RAX,UC_X86_REG_RCX,UC_X86_REG_R8,UC_X86_REG_R9)):e.u.reg_write(r,0x77000+k)
    e.u.reg_write(UC_X86_REG_R14,o);e.u.reg_write(UC_X86_REG_RSP,ST+0x100000)
    if mine:
        made=[hexes(x) for x in re.search(r'(0x49,0x8B,0x8E,[^}]*)\}\);[^\n]*\n\s*memcpy\(p,&e.hook,8\);p\+=8;put\(\{([^}]*)\}',text).groups()]
        head=bytes(int(x,0) for x in re.search(r'put\(\{(0x49,0x8B,0x8E,[^}]*)\}',text).group(1).split(','));e.u.mem_map(NEAR,0x10000)
        e.u.mem_write(NEAR,head+struct.pack('<Q',OURS)+made[1]+b'\xff\x25\0\0\0\0'+struct.pack('<Q',B+0x88D087));e.u.mem_write(B+0x88D07C,b'\xE9'+struct.pack('<i',NEAR-(B+0x88D07C+5)))
        def ours(a,b,*_):asked.append((a==row,b==e.army,e.u.reg_read(UC_X86_REG_RSP)&15));spoil(e);return row+0x10
        e.stub[OURS-B]=ours
    e.u.emu_start(B+0x88D07C,B+0x88D087,timeout=5000000)
    return [e.u.reg_read(r) for r in KEPT if r!=UC_X86_REG_R14],e.u.reg_read(UC_X86_REG_RDX)-row,e.u.reg_read(UC_X86_REG_R8),e.u.reg_read(UC_X86_REG_RIP)-B,asked
x,y=words(False),words(True);check('88D07C: 이어 부르기',(x[1:4],y[:4]),((0x10,0x77002,0x88D087),x[:4]));check('88D07C: 묻는 것(진형 줄, 부대, 줄 맞춤)',y[4],[(True,True,8)])
left,known=set(),{'rdx','r8'}
for i in dis.disasm(bytes(IMG[0x88D087:0x88D087+80]),0x88D087):
    r,w=i.regs_access();name=lambda q:whole(i.reg_name(q));left|={name(q) for q in r if name(q) in VOLATILE}-known;known|={name(q) for q in w}
    if i.group(capstone.CS_GRP_CALL) or i.group(capstone.CS_GRP_JUMP) or i.group(capstone.CS_GRP_RET):break
check('88D07C: 뒤 코드가 읽는, 남아 있을 수 없는 레지스터',left,set())
print('failed:',failed);sys.exit(failed!=0)
