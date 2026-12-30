"""Makes src/extra_trait_branches.inl, _numbers.inl and _limits.inl: the places of the original where a trait number above 355 must find an object of ours, or an object of ours
its number (traits1227-5, docs/TRAIT_TACTIC_FORMATION_RESEARCH.md 1.6).

    uv run --no-project --with capstone --with pefile python -X utf8 tools/extra_trait_sites.py [--apply]

The original's own table (world+7DD18h, 356 entries) stays as it is. Three kinds of places, found by their shape, not from a list by hand:
 branch  every indexed read of the table is behind `cmp number,163h / jg|ja`; the branch reads entry 0. Only a number above 355 comes there, so a
         number of the original never runs our code. Some of them load the world anew first (the number's register is gone after that).
 number  object to number: sub object,[world+7DD18h], then the division by E8h.
 limit   `cmp number-1,162h` in front of a read, and the clamp of 282B60: the limit itself grows (a number above 355 is ours or nobody's).
The tool stops when a read of the table has another shape, so a new build of the game cannot lose a place without a word.
"""
import argparse,bisect,collections,pathlib,re,struct,sys
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_64
ROOT=pathlib.Path(__file__).resolve().parents[1]
EXE=ROOT/'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe';OUT=ROOT/'src'
TABLE,LAST,WORLD,LAST_NEW=0x7DD18,355,0x2780F60,1355
REG64='rax rcx rdx rbx rsp rbp rsi rdi r8 r9 r10 r11 r12 r13 r14 r15'.split()
REG32='eax ecx edx ebx esp ebp esi edi r8d r9d r10d r11d r12d r13d r14d r15d'.split()
# `cmp x,163h` in functions that know traits, whose branch does not read the table: what they decide, and why they stay
STAY={**{a:'text of the new traits 256..355 from their condition and effect; the others show the text they carry' for a in(0x35B07D,0x35B0ED,0x365A6D,0x367C4D,
          0x348977,0x348A17,0x352267,0x35B23D,0x35B32D,0x34DA77,0x3592CD,0x35B95D,0x36006D,0x348CAD,0x348F4D,0x4C940F)},
      **{a:'206860: the original settles its own new traits, ours are settled in the package' for a in(0x2068C0,0x2068E6,0x21A244)},
      0x2188A4:'sentence of a new trait',0x218BCF:'sentence of a new trait',0x499DC7:'whole-table list',0x4C88DA:'whole-table list',0x4EF7AC:'the screen that makes new traits',
      0x280524:'2801C0: the capture notice names a new trait of condition 9',0x2B4EFD:'2B4CA0: one of our own places',0x7D8DE3:'a list that hides the new traits'}
BARE=[0x2ED3E2,0x2F4EC4]   # 2ECFAC, 2F4B1D: the best of the kinds they look for
OWN=[(0x2320AF,8),(0x234746,9),(0x22DE57,5),(0x235C49,5),(0x2ED3A7,5),(0x2F4E89,5),(0x2B4EFD,7)]   # native_extra_traits.inl's own places (extra_traits.h)
# `cmp number-1,162h` that stays: the records of the officers a player makes (211BA0 and 21C7D0 read and write them, 210A60 asks them: 494ED0, 515560), whose list
# holds the original's only, and 21C410, which copies the contents of 256..355; 12D6B05 is a table of sound formats
MADE={0x211F58,0x21C429,0x494FBD,0x5157D1,0x12D6B05}
CLAMP=0x283154       # 282B60 writes the number into a neighbour's slot: mov edx,163h; cmp eax,edx; cmovg ecx,edx
LEFT={0x219F23:'219C50: the traits a player gives an officer he makes; the list he picks from holds the original\'s only'}
def main():
    p=argparse.ArgumentParser();p.add_argument('--apply',action='store_true');a=p.parse_args()
    pe=pefile.PE(str(EXE),fast_load=True);pe.parse_data_directories([pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_EXCEPTION']])
    img=pe.get_memory_mapped_image();fn=sorted((e.struct.BeginAddress,e.struct.EndAddress) for e in pe.DIRECTORY_ENTRY_EXCEPTION);bg=[f[0] for f in fn]
    code=next(s for s in pe.sections if s.Name.startswith(b'.text'));lo,hi=code.VirtualAddress,code.VirtualAddress+code.Misc_VirtualSize
    md=Cs(CS_ARCH_X86,CS_MODE_64);cache={}
    def func(r):
        i=bisect.bisect_right(bg,r)-1;return fn[i] if i>=0 and fn[i][0]<=r<fn[i][1] else None
    def ins(f):
        if f not in cache:cache[f]=list(md.disasm(img[f[0]:f[1]],f[0]))
        return cache[f]
    H=hex(TABLE);D=struct.pack('<I',TABLE);mentions=[m.start() for m in re.finditer(re.escape(D),img[lo:hi])];mentions=[m+lo for m in mentions]
    fs,leaf=set(),0
    for m in mentions:
        f=func(m)
        if not f:                                                           # a leaf function without unwind data (22F980, 22DDF0, 235C10, 30E1B0): between the int3
            b,e=img.rindex(b'\xCC\xCC',0,m)+2,img.index(b'\xCC\xCC',m);f=(b,e);i=bisect.bisect(fn,f);fn.insert(i,f);bg.insert(i,b);leaf+=1
            if e-b>0x120 or b&15:sys.exit('%X: which function?'%m)
        fs.add(f)
    branch,indexed,number,whole=[],[],[],[]
    def world_load(x):
        m=re.match(r'(\w+), qword ptr \[rip ([+-]) (0x[0-9a-f]+)\]$',x.op_str)
        return m.group(1) if x.mnemonic=='mov' and m and x.address+x.size+(1 if m.group(2)=='+' else -1)*int(m.group(3),16)==WORLD else None
    for f in sorted(fs):
        L=ins(f);src=collections.defaultdict(list)
        for i,x in enumerate(L):
            if x.mnemonic[0]=='j' and re.match(r'0x[0-9a-f]+$',x.op_str):src[int(x.op_str,16)].append(i)
        for i,x in enumerate(L):
            if H not in x.op_str:continue
            if x.mnemonic=='sub':number.append(x);continue
            if x.mnemonic!='mov' or x.op_str.endswith(', '+H):whole.append((f[0],x.address,x.mnemonic));continue   # the whole table: its 356 entries only
            m=re.match(r'(\w+), qword ptr \[(.+) \+ '+H+r'\]$',x.op_str)
            if not m:sys.exit('%X: another use of the table: %s %s'%(x.address,x.mnemonic,x.op_str))
            if '*8' in m.group(2):indexed.append(x.address);continue
            s=i
            while s>i-2 and L[s].address not in src and world_load(L[s-1]):s-=1    # the world loaded anew in front of it
            js=src.get(L[s].address,[]);regs=set()
            for j in js:
                k=j-1
                while k>j-6 and L[k].mnemonic not in('cmp','test'):k-=1
                c=L[k].op_str.split(', ')
                regs.add(c[0] if L[k].mnemonic=='cmp' and c[-1]==hex(LAST) and L[j].mnemonic in('ja','jg') else None)
            if not js or L[s-1].mnemonic not in('jmp','ret'):
                sys.exit('%X in %X: a read of entry 0 that no limit leads to'%(x.address,f[0]))
            regs={REG32[REG64.index(r)] if r in REG64 else r for r in regs}
            if len(regs)!=1 or None in regs or not regs<=set(REG32):sys.exit('%X: the branch has another shape %s'%(x.address,regs))
            branch.append((f[0],L[s].address,x.address+x.size,REG32.index(regs.pop()),REG64.index(m.group(1)),REG64.index(m.group(2)),s!=i))
    limits=[]
    calls=collections.defaultdict(set)
    for m in re.finditer(b'\xE8',img[lo:hi]):
        at=m.start()+lo
        if at+5>hi:break
        t=at+5+struct.unpack('<i',img[at+1:at+5])[0]
        if t in(0x232030,0x22F980,0x2346A0) and func(at):calls[t].add(func(at))
    seen=set()
    for f in fs|calls[0x232030]|calls[0x22F980]|calls[0x2346A0]|{func(0x2346A0),func(CLAMP),func(0x311B85)}:
        for i,x in enumerate(ins(f)):
            tail=x.op_str.split(', ')[-1]
            if tail in(hex(LAST),hex(LAST+1)) and '[' not in tail and x.mnemonic in('cmp','mov'):seen.add(x.address)
    # the limits, in the whole of the code: a function lies in pieces, and one may ask the number and leave the table to another (3338F0 after a load, traits1227-6)
    for m in re.finditer(re.escape(struct.pack('<I',LAST-1)),img[lo:hi]):
        at=m.start()+lo;f=func(at)
        if not f:
            if img[at-1]==0x3D or (img[at-2]==0x81 and img[at-1]>=0xF8):sys.exit('%X: a limit in no function'%at)
            continue
        k=next((k for k,x in enumerate(ins(f)) if x.address<=at<x.address+x.size),None)
        if k is None:sys.exit('%X: not read'%at)
        x=ins(f)[k]
        if x.mnemonic!='cmp' or x.op_str.split(', ')[-1]!=hex(LAST-1) or '[' in x.op_str.split(', ')[-1]:continue
        if ins(f)[k+1].mnemonic!='ja':sys.exit('%X: limit 162h with %s'%(x.address,ins(f)[k+1].mnemonic))
        if x.address not in MADE:limits.append((f[0],x))
    if MADE-{y.address for at in MADE for y in ins(func(at))}:sys.exit('MADE names no instruction')
    inside={b[1] for b in branch};known=set(STAY)|set(LEFT)|{CLAMP}
    led=set()
    for f in sorted(fs):
        L=ins(f)
        for i,x in enumerate(L):
            if x.mnemonic=='cmp' and x.op_str.endswith(', '+hex(LAST)):
                for y in L[i+1:i+5]:
                    if y.mnemonic[0]=='j' and y.op_str.startswith('0x') and int(y.op_str,16) in inside:led.add(x.address)
    odd=sorted(a for a in seen-known-led if next(x for x in ins(func(a)) if x.address==a).op_str.split(', ')[-1]==hex(LAST))
    if odd:sys.exit('compares with 163h nobody looked at: '+' '.join('%X'%o for o in odd))
    # every indexed read needs its own limit in front of it, falling through to it
    bare=[]
    for at in indexed:
        L=ins(func(at));i=next(k for k,x in enumerate(L) if x.address==at);k=i-1
        while k>i-7 and not(L[k].mnemonic in('ja','jg') and int(L[k].op_str,16) in inside):
            if L[k].mnemonic in('jmp','ret','call'):k=-1;break
            k-=1
        if k<=i-7 or k<0:bare.append((func(at)[0],at))
    if [b[1] for b in bare]!=BARE:sys.exit('reads without a limit: '+' '.join('%X in %X'%(a,f) for f,a in bare))
    for f,at in bare:                                                       # the number is an answer of 232030 there, 1..355 or ours
        x=next(y for y in ins(func(at)) if y.address==at);m=re.match(r'(\w+), qword ptr \[(\w+) \+ (\w+)\*8 \+ ',x.op_str)
        branch.append((f,at,at+x.size,REG64.index(m.group(3)),REG64.index(m.group(1)),REG64.index(m.group(2)),2))
    # nobody jumps into the middle of a place
    for f,at,end in[(b[0],b[1],b[2]) for b in branch]+[(func(x.address)[0],x.address,x.address+x.size) for x in number]+[(func(o)[0],o,o+n) for o,n in OWN]:
        for y in ins(func(at)):
            if y.mnemonic[0]=='j' and re.match(r'0x[0-9a-f]+$',y.op_str) and at<int(y.op_str,16)<end:sys.exit('%X: a jump into the middle from %X'%(at,y.address))
    clamp=next(x for x in ins(func(CLAMP)) if x.address==CLAMP);assert clamp.bytes==bytes.fromhex('ba63010000')
    text=lambda b:'"%s"'%''.join('\\x%02X'%c for c in b);idx=[]
    base=lambda f,at:'GA_%X,0x%X'%(f,at-f)
    made='// Made by tools/extra_trait_sites.py - do not edit. ';files={}
    rows=files['extra_trait_branches.inl']=[made+'Where a trait number above 355 must find our object (extra_traits.h): function id, offset, length, original bytes, register of the number, of the answer, of the world, 1 = the world is loaded anew first, 2 = no limit in front of it']
    for f,at,end,num,dst,world,anew in sorted(branch,key=lambda b:b[1]):
        n=end-at
        if n<7 or n>16:sys.exit('%X: %d bytes'%(at,n))
        rows.append('    {%s,%d,%s,%d,%d,%d,%d},'%(base(f,at),n,text(img[at:end]),num,dst,world,anew));idx.append(f)
    rows=files['extra_trait_numbers.inl']=[made+'Object to number: function id, offset, length, original bytes, register of the object, of the world']
    for x in sorted(number,key=lambda x:x.address):
        m=re.match(r'(\w+), qword ptr \[(\w+) \+ ',x.op_str);f=func(x.address)[0]
        rows.append('    {%s,%d,%s,%d,%d},'%(base(f,x.address),x.size,text(bytes(x.bytes)),REG64.index(m.group(1)),REG64.index(m.group(2))));idx.append(f)
    rows=files['extra_trait_limits.inl']=[made+'The limit grows from 355 to %d: function id, offset, length, original bytes, new bytes'%LAST_NEW]
    for f,x in sorted(limits,key=lambda l:l[1].address)+[(func(CLAMP)[0],clamp)]:
        old=bytes(x.bytes);v=LAST-1 if x.mnemonic=='cmp' else LAST;new=old[:-4]+struct.pack('<I',LAST_NEW-(LAST-v));assert old[-4:]==struct.pack('<I',v)
        rows.append('    {%s,%d,%s,%s},'%(base(f,x.address),x.size,text(old),text(new)));idx.append(f)
    ids=(ROOT/'src/game_addresses_data.inl').read_text(encoding='utf-8');miss=sorted({f for f in idx if 'GA_%X='%f not in ids})
    print('branch',len(branch),'(world anew',sum(b[6]==1 for b in branch),'without a limit',len(bare),') number',len(number),'limit',len(limits)+1,'indexed reads',len(indexed),'functions',len(set(idx)),'whole-table uses',len(whole),'leaf functions',leaf)
    print('ids that are missing',len(miss),' '.join('%X'%m for m in miss))
    if a.apply:
        for name,rows in files.items():(OUT/name).write_text('\n'.join(rows+['']),encoding='utf-8',newline='\n');print('written',name,len(rows)-1)
main()
