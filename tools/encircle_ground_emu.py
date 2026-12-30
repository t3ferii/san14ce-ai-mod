"""uiview1226-13: the calls of GroundGame (src/native_encircle.inl) on the original machine code (unpacked EXE, build 1a4a447d) in Unicorn.
Store, handles and map object are made up with the layout of 936F40 / 187530; locks and the card buffer are stand-ins."""
import struct,sys,re,time
from unicorn import *
from unicorn.x86_const import *
t0=time.time();d=open(sys.argv[1],'rb').read();IMG=0x140000000
pe=struct.unpack_from('<I',d,0x3c)[0];n=struct.unpack_from('<H',d,pe+6)[0];o=pe+24+struct.unpack_from('<H',d,pe+20)[0];size=struct.unpack_from('<I',d,pe+24+56)[0]
u=Uc(UC_ARCH_X86,UC_MODE_64);u.mem_map(IMG,(size+0xFFF)&~0xFFF)
for i in range(n):
    vs,va,rs,rp=struct.unpack_from('<IIII',d,o+40*i+8);u.mem_write(IMG+va,d[rp:rp+min(rs,vs)])
HEAP=0x200000000;u.mem_map(HEAP,0x1000000);STK=0x300000000;u.mem_map(STK,0x100000);RET=0x400000000;u.mem_map(RET,0x1000)
top=[HEAP]
def new(k):
    a=top[0];top[0]+=(k+15)&~15;assert top[0]<HEAP+0x1000000;return a
w8=lambda a,v:u.mem_write(a,struct.pack('<Q',v&(2**64-1)));w4=lambda a,v:u.mem_write(a,struct.pack('<I',v&0xFFFFFFFF))
q=lambda a:struct.unpack('<Q',u.mem_read(a,8))[0];r4=lambda a:struct.unpack('<I',u.mem_read(a,4))[0];f4=lambda a,k=4:list(struct.unpack('<%df'%k,u.mem_read(a,4*k)))
def ret(rva,code):u.mem_write(IMG+rva,code)
const=lambda v:b'\x48\xb8'+struct.pack('<Q',v)+b'\xc3'
APP,M,SC,BUF=new(0x400),new(0x31000),new(0x2000),new(0x60000)
ret(0x14DAE0,const(APP));ret(0xFFACA0,const(0))
code=bytes(u.mem_read(IMG+0x18610,0xB5));at=[m.start() for m in re.finditer(b'\xe8',code)]
unlock={0x18610+k+5+struct.unpack_from('<i',code,k+1)[0] for k in at}-{0xFFACA0,0xFFADCC};print('unlock',[hex(x) for x in unlock]);un=[x for x in unlock if 0<x<size];assert len(un)==1
ret(un[0],const(0));ret(0xCE94B0,const(BUF));ret(0x95E3E0,b'\x48\xb8'+struct.pack('<Q',BUF)+b'\x48\x89\x02\xb8\x01\x00\x00\x00\xc3');ret(0x95E760,const(0))
w4(APP+8,0);w8(APP+0x210,1);SCR=new(0x40);w8(M+0x2F8A0,SCR);w8(SCR+0x20,SC)
def store(at,nodes,lists):
    mem=new(nodes*0x18);u.mem_write(mem,b''.join(struct.pack('<QQQ',0,mem+0x18*(i+1) if i+1<nodes else 0,0) for i in range(nodes)))
    for k,v in ((8,mem),(0x20,mem),(0x30,0),(0x38,nodes)):w8(at+k,v)
    w4(at+0x40,lists)
    for k in (0x10,0x18,0x28):w8(at+k,new(lists*8))
S=IMG+0x1B5F9E0;H=S+0x48;store(S,0x8000,0x400)
hm=new(0x400*0x18);u.mem_write(hm,b''.join(struct.pack('<QQQ',i,hm+0x18*(i+1) if i+1<0x400 else 0,0) for i in range(0x400)))
for k,v in ((8,hm),(0x10,0),(0x18,0),(0x20,hm),(0x28,new(0x400*8)),(0x30,0),(0x38,0x400)):w8(H+k,v)
w8(IMG+0x1BB6D50,M);w4(M+0x2F8AC,1);w4(M+0x2F8B0,0);w4(M+0x2F8A8,1)
def call(rva,*a,xmm1=None):
    sp=STK+0xF0000-8;w8(sp,RET);u.reg_write(UC_X86_REG_RSP,sp)
    for r,v in zip((UC_X86_REG_RCX,UC_X86_REG_RDX,UC_X86_REG_R8,UC_X86_REG_R9),a):u.reg_write(r,v&(2**64-1))
    if xmm1 is not None:u.reg_write(UC_X86_REG_XMM1,struct.unpack('<I',struct.pack('<f',xmm1))[0])
    try:u.emu_start(IMG+rva,RET)
    except UcError as e:sys.exit('stopped in %X at %X: %s'%(rva,u.reg_read(UC_X86_REG_RIP)-IMG,e))
    return u.reg_read(UC_X86_REG_RAX)
bad=0
def ck(name,ok,more=''):
    global bad;bad+=not ok;print('ok  ' if ok else 'FAIL',name,more)
def cnt(i):
    h=q(M+0x2F908+16*i);return q(q(S+0x28)+8*r4(h)) if h else 0
tab=lambda b,i:f4(M+b+16*(0x10+i));by=lambda f:[int(x*255+.5) for x in f]
def put(i,cells,fill):
    l=LST;h=call(0x18AC0,H,0,0);w8(l,0);w8(l+8,h);w8(l+16,0);k=r4(h);call(0x18610,S,k)
    for c in cells:
        x=call(0x18C30,S,k,1);assert x;w4(x,c)
    call(0x18D2F0,M,i,l,fill);call(0x18610,S,k);call(0x18790,H,h)
LST=new(32)
def step():call(0x18D9A0,M);return r4(SC+0x107C)
def paint():
    fl=[r4(M+0x30B20+4*i) for i in range(7)]
    for i in range(7):w4(M+0x30B20+4*i,fl[3] if i==3 else 0)
    u.mem_write(BUF+3*48400,b'\xEE'*48400);call(0x18EB00,M);return fl[3],bytes(u.mem_read(BUF+3*48400,48400))
first=step();ck('mask of map mode 0',first==0x5E1F,hex(first))
gain=[r*220+c for r in range(100,130) for c in range(80,110)];take=[r*220+c for r in range(100,120) for c in range(110,125)]
put(0,gain[:1],1);put(1,take[:1],1);[call(0x18C8F0,M,i) for i in (0,1)];step()   # the map takes its two handles for good at the first use (184A00)
for turn in range(2):
    used,hand=q(S+0x30),q(H+0x30);put(0,gain,0x600244FF);put(1,take,0x60AA5511)
    for i,c in ((0,0xFF0244FF),(1,0xFFAA5511)):call(0x18D460,M,0x10+i,c,1)
    ck('nodes and counts: ours only',q(S+0x30)-used==len(gain)+len(take) and (cnt(0),cnt(1))==(len(gain),len(take)),(q(S+0x30)-used,cnt(0),cnt(1)))
    ck('colours: red lowest, alpha top; what holds() compares',by(tab(0x2FB20,0))==[255,0x44,2,0x60] and by(tab(0x30320,1))==[0x11,0x55,0xAA,255],(by(tab(0x2FB20,0)),by(tab(0x30320,1))))
    ck('line colour reaches the screen constants',by(f4(SC+(0x10+0x82)*16))==[255,0x44,2,255])
    m=step();ck('the game shows the cells (0x80), not the lines (0x100)',m==first|0x80,hex(m));call(0xCE9A30,SC,m|0x100);m=step();ck('our line bit stays',m==first|0x180,hex(m))
    call(0xCE9A90,SC,0,3,xmm1=280.0);ck('width goes to layer 3',f4(SC+0x1050,8)==[0,0,0,0,280,0,0,0],f4(SC+0x1050,8))
    asked,b=paint();want=bytearray(48400)
    for c in gain:want[c]=0x10
    for c in take:want[c]=0x11
    ck('the game repaints layer 3: 0x10 / 0x11 on our cells only',asked and b==bytes(want),(asked,b.count(0x10),b.count(0x11)))
    for i in (0,1):call(0x18C8F0,M,i);call(0x18D460,M,0x10+i,0,1)
    m=step();ck('taken back: mask, lists, colours as before',m==first and cnt(0)==cnt(1)==0 and all(tab(t,i)==[0]*4 for t in (0x2FB20,0x30320) for i in (0,1)),hex(m))
    asked,b=paint();ck('layer 3 empty again',asked and b==bytes(48400));ck('no node or handle lost',(q(S+0x30),q(H+0x30))==(used,hand),(q(S+0x30)-used,q(H+0x30)-hand))
print('%s %d failures %.0f s'%('PASS' if not bad else 'FAILED',bad,time.time()-t0));sys.exit(bad!=0)
