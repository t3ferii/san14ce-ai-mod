"""Makes src/extra_tactic_*.inl: the places of the original where a tactic number above 200 must find an object of ours, or an object of ours its number (traits1227-6,
docs/TRAIT_TACTIC_FORMATION_RESEARCH.md 2; the sister of extra_trait_sites.py).

    uv run --no-project --with capstone --with pefile python -X utf8 tools/extra_tactic_sites.py [--apply]

The original's own table (world+774D0h, 201 entries) stays as it is. Found by their shape:
 branch  every indexed read of the table is behind `cmp number,0C8h / jg|ja`; the branch reads entry 0. Only a number above 200 comes there.
 number  object to number: sub object,[world+774D0h], then the division by 90h. BASE names the two that must see the base's number.
By hand, because each was read (the flow of the number from every caller of 22FB30 and 22BD60 is closed, 943 function parts): BYTES the branches whose number is a
byte of a record (a book, a player's officer), LIMITS, CALLS (22FB30 asked for a number that is compared with one of the original's or picks its artwork: the base's
number is the answer) and LOOPS (the ends of the loops over the numbers 1..200 that pick an officer's tactics).
The tool stops when a read of the table has another shape, so a new build of the game cannot lose a place without a word.
"""
import argparse,bisect,collections,pathlib,re,struct,sys
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_64
ROOT=pathlib.Path(__file__).resolve().parents[1]
EXE=ROOT/'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe';OUT=ROOT/'src'
TABLE,LAST,WORLD,FIRST_NEW,LAST_NEW=0x774D0,200,0x2780F60,256,1255
REG64='rax rcx rdx rbx rsp rbp rsi rdi r8 r9 r10 r11 r12 r13 r14 r15'.split()
REG32='eax ecx edx ebx esp ebp esi edi r8d r9d r10d r11d r12d r13d r14d r15d'.split()
BYTES={0x1F1956:'a book',0x20B8F7:"a player's officer",0x20C137:"a player's officer",0x21C9F8:"a player's officer",0x645307:'the copy 645040 makes, which gets the base',0x35309B:'a book',
       0x653A11:'a book',0x923346:'the tactic of a place'}
BASE={0x22BE7C:'has a book of the original this tactic',0x235097:'31..130 and from 140 on have a picture and a writing of their own'}
CALLS=[0x16F65C,0x16F696,0x16F6CD,0x1700B3,0x170B1D,0x1B628D,0x1B62B3,0x36BFEE,0x36C7DD,0x36C80C,0x51C404,0x7C6FF7,0x8C640C,0x8EB2AB]
# 1777DF is not one of them: 2EE790 only writes the tactic's name into the report with it, and reads the table through a branch of ours
ASKS=[0x645155]                    # 22BD60 asked for what is kept in a byte: the copy of an officer a window works on
LIMITS={0x3E8CDD:(LAST-1,LAST_NEW-1),0x48780A:(LAST+1,LAST_NEW+1),0x48BCDA:(LAST+1,LAST_NEW+1),0x48E19A:(LAST+1,LAST_NEW+1),0x4C6E9A:(LAST+1,LAST_NEW+1),0x565E8A:(LAST+1,LAST_NEW+1),0x56602C:(LAST+1,LAST_NEW+1)}
# end of the loop: address, the officer (a register, or an offset from rsp / rbp), the number's register, a second register with it
LOOPS=[(0xD12AC,'r12',0,'edi',None),(0xD14F0,'rsp',0xA0,'r12d',None),(0xD15FC,'rsp',0xA0,'r13d',None),(0xD3D0F,'r15',0,'esi',None),(0xD3DF0,'r15',0,'edi',None),
       (0x85D6B,'rsp',0x78,'ebx',None),(0x85E7A,'rsp',0x78,'r14d','r12d'),(0x8FBA2,'rbp',0x20,'ebx',None)]
GETTER,OBJECT=0x22BD60,0x22FB30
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
    def one(at):
        f=func(at);x=next((x for x in ins(f) if x.address==at),None) if f else None
        if x is None:sys.exit('%X: no instruction starts there'%at)
        return f[0],x
    def world_load(x):
        m=re.match(r'(\w+), qword ptr \[rip ([+-]) (0x[0-9a-f]+)\]$',x.op_str)
        return m.group(1) if x.mnemonic=='mov' and m and x.address+x.size+(1 if m.group(2)=='+' else -1)*int(m.group(3),16)==WORLD else None
    H=hex(TABLE);fs=set()
    for m in re.finditer(re.escape(struct.pack('<I',TABLE)),img[lo:hi]):
        at=m.start()+lo;f=func(at)
        if not f:                                                           # a leaf function without unwind data (C0D70, 22FB30, 235010, 235EA0, 353060): between the int3
            b,e=img.rindex(b'\xCC\xCC',0,at)+2,img.index(b'\xCC\xCC',at);f=(b,e);i=bisect.bisect(fn,f);fn.insert(i,f);bg.insert(i,b)
            if e-b>0x120 or b&15:sys.exit('%X: which function?'%at)
        fs.add(f)
    branch,indexed,number,whole,bytes_=[],[],[],[],set()
    for f in sorted(fs):
        L=ins(f);src=collections.defaultdict(list)
        for i,x in enumerate(L):
            if x.mnemonic[0]=='j' and re.match(r'0x[0-9a-f]+$',x.op_str):src[int(x.op_str,16)].append(i)
        for i,x in enumerate(L):
            if H not in x.op_str:continue
            if x.address in BYTES:bytes_.add(x.address);continue
            if x.mnemonic=='sub':number.append(x);continue
            if x.mnemonic!='mov' or x.op_str.endswith(', '+H):whole.append(x.address);continue   # the whole table: its 201 entries only
            m=re.match(r'(\w+), qword ptr \[(.+) \+ '+H+r'\]$',x.op_str)
            if not m:sys.exit('%X: another use of the table: %s %s'%(x.address,x.mnemonic,x.op_str))
            if '*8' in m.group(2):indexed.append(x.address);continue
            s=i
            while s>i-2 and L[s].address not in src and world_load(L[s-1]):s-=1    # the world loaded anew in front of it
            js=src.get(L[s].address,[]);regs=set()
            for j in js:
                k=j-1
                while k>j-6 and L[k].mnemonic not in('cmp','test'):k-=1
                c=L[k].op_str.split(', ');top=c[-1]==hex(LAST)
                if L[k].mnemonic=='cmp' and not top and c[-1] in REG32:         # 1F1A12: the limit in a register
                    top=any(y.mnemonic=='mov' and y.op_str=='%s, %s'%(c[-1],hex(LAST)) for y in L[:k])
                regs.add(c[0] if L[k].mnemonic=='cmp' and top and L[j].mnemonic in('ja','jg') else None)
            if not js or L[s-1].mnemonic not in('jmp','ret'):sys.exit('%X in %X: a read of entry 0 that no limit leads to'%(x.address,f[0]))
            regs={REG32[REG64.index(r)] if r in REG64 else r for r in regs}
            if len(regs)!=1 or None in regs or not regs<=set(REG32):sys.exit('%X: the branch has another shape %s'%(x.address,regs))
            branch.append((f[0],L[s].address,x.address+x.size,REG32.index(regs.pop()),REG64.index(m.group(1)),REG64.index(m.group(2)),s!=i))
    if bytes_!=set(BYTES):sys.exit('BYTES: '+' '.join('%X'%b for b in set(BYTES)-bytes_))
    if not set(BASE)<={x.address for x in number}:sys.exit('BASE names no place')
    inside={b[1] for b in branch}
    limits=[]
    for at,(old,new) in sorted(LIMITS.items()):
        f,x=one(at);raw=bytes(x.bytes)
        if x.mnemonic!='cmp' or raw[-4:]!=struct.pack('<I',old):sys.exit('%X: not the limit %X'%(at,old))
        limits.append((f,x,raw[:-4]+struct.pack('<I',new)))
    calls=[]
    for at in sorted(CALLS+ASKS):
        f,x=one(at)
        if x.mnemonic!='call' or int(x.op_str,16)!=(GETTER if at in ASKS else OBJECT):sys.exit('%X: calls something else'%at)
        calls.append((f,at,at in ASKS))
    loops=[]
    for at,who,off,reg,also in LOOPS:
        f,x=one(at);L=[y for y in ins(func(at)) if at<=y.address<at+18];k=next((k for k,y in enumerate(L) if y.mnemonic[0]=='j'),0);L=L[:k+1];n=L[-1].address+L[-1].size-at
        if L[0].mnemonic!='cmp' or L[-1].mnemonic not in('jl','jle'):sys.exit('%X: another end of the loop'%at)
        top=LAST+(L[-1].mnemonic=='jle')
        if not(L[0].op_str=='%s, %s'%(reg,hex(LAST)) or L[0].op_str=='r15, 0x77b10'):sys.exit('%X: %s'%(at,L[0].op_str))
        mid=b''.join(bytes(y.bytes) for y in L[1:-1])
        if len(mid)>8:sys.exit('%X: what is between'%at)
        loops.append((f,at,n,int(L[-1].op_str,16)-f,top,who,off,REG32.index(reg),REG32.index(also) if also else 255,mid))
    # every compare with 200 in a function that knows tactics and leads to no place of ours is one of the above
    named=set(LIMITS)|{l[0] for l in LOOPS}
    callers=set()
    for m in re.finditer(b'\xE8',img[lo:hi]):
        at=m.start()+lo
        if at+5>hi:break
        if at+5+struct.unpack('<i',img[at+1:at+5])[0] in(GETTER,OBJECT) and func(at):callers.add(func(at))
    for f in sorted(fs|callers):
        L=ins(f)
        for i,x in enumerate(L):
            if x.mnemonic!='cmp' or x.op_str.split(', ')[-1] not in(hex(LAST-1),hex(LAST),hex(LAST+1)) or x.address in named:continue
            if any(y.mnemonic[0]=='j' and y.op_str.startswith('0x') and int(y.op_str,16) in inside for y in L[i+1:i+5]):continue
            to=[int(y.op_str,16) for y in L[i+1:i+3] if y.mnemonic[0]=='j' and y.op_str.startswith('0x')]
            if x.address in KNOWN or any(b-8<=t<=b for t in to for b in BYTES):continue
            sys.exit('%X in %X: a compare with 200 nobody looked at: %s'%(x.address,f[0],x.op_str))
    spans=[(b[1],b[2]) for b in branch]+[(x.address,x.address+x.size) for x in number]+[(l[1],l[1]+l[2]) for l in loops]+[(o,o+n) for o,n in OWN]
    for at,end in spans:                                                    # nobody jumps into the middle of a place
        for y in ins(func(at)):
            if y.mnemonic[0]=='j' and re.match(r'0x[0-9a-f]+$',y.op_str) and at<int(y.op_str,16)<end:sys.exit('%X: a jump into the middle from %X'%(at,y.address))
    text=lambda b:'"%s"'%''.join('\\x%02X'%c for c in b);idx=[OBJECT]
    base=lambda f,at:'GA_%X,0x%X'%(f,at-f)
    made='// Made by tools/extra_tactic_sites.py - do not edit. ';files={}
    rows=files['extra_tactic_branches.inl']=[made+'Where a tactic number above 200 must find our object (extra_tactics.h): function id, offset, length, original bytes, register of the number, of the answer, of the world, 1 = the world is loaded anew']
    for f,at,end,num,dst,world,anew in sorted(branch,key=lambda b:b[1]):
        n=end-at
        if n<7 or n>16:sys.exit('%X: %d bytes'%(at,n))
        rows.append('    {%s,%d,%s,%d,%d,%d,%d},'%(base(f,at),n,text(img[at:end]),num,dst,world,anew));idx.append(f)
    rows=files['extra_tactic_numbers.inl']=[made+'Object to number: function id, offset, length, original bytes, register of the object, of the world, 1 = the number of the base']
    for x in sorted(number,key=lambda x:x.address):
        m=re.match(r'(\w+), qword ptr \[(\w+) \+ ',x.op_str);f=func(x.address)[0]
        rows.append('    {%s,%d,%s,%d,%d,%d},'%(base(f,x.address),x.size,text(bytes(x.bytes)),REG64.index(m.group(1)),REG64.index(m.group(2)),x.address in BASE));idx.append(f)
    rows=files['extra_tactic_limits.inl']=[made+'Limits that grow: function id, offset, length, original bytes, new bytes']
    for f,x,new in limits:rows.append('    {%s,%d,%s,%s},'%(base(f,x.address),x.size,text(bytes(x.bytes)),text(new)));idx.append(f)
    rows=files['extra_tactic_calls.inl']=[made+'CALL 22FB30(tactic) or 22BD60(officer, slot) whose answer has to be the number of the base: function id, offset, which']
    for f,at,ask in calls:rows.append('    {%s,%s},'%(base(f,at),'GA_22BD60' if ask else 'GA_22FB30'));idx.append(f)
    rows=files['extra_tactic_loops.inl']=[made+'Ends of loops over the numbers: function id, offset, length, original bytes, where the loop starts, first number behind it, where the officer is (0 register, 1 rsp+, 2 rbp+), register or offset, register of the number, a second one (255 none), bytes between, how many']
    for f,at,n,start,top,who,off,reg,also,mid in loops:
        kind={'rsp':1,'rbp':2}.get(who,0);rows.append('    {%s,%d,%s,0x%X,%d,%d,0x%X,%d,%d,%s,%d},'%(base(f,at),n,text(img[at:at+n]),start,top,kind,off if kind else REG64.index(who),reg,also,text(mid),len(mid)));idx.append(f)
    for o,n in OWN:idx.append(func(o)[0])
    ids=(ROOT/'src/game_addresses_data.inl').read_text(encoding='utf-8');miss=sorted({f for f in idx if 'GA_%X='%f not in ids})
    print('branch',len(branch),'(world anew',sum(b[6] for b in branch),') number',len(number),'limit',len(limits),'call',len(calls),'loop',len(loops),'own',len(OWN),'indexed reads',len(indexed),'whole-table uses',len(whole),'functions',len(set(idx)))
    for o,n in OWN:print('  own %X +0x%X %s'%(func(o)[0],o-func(o)[0],bytes(img[o:o+n]).hex()))
    print('ids that are missing',len(miss),' '.join('%X'%m for m in miss))
    if a.apply:
        for name,rows in files.items():(OUT/name).write_text('\n'.join(rows+['']),encoding='utf-8',newline='\n');print('written',name,len(rows)-1)
# compares with 199..201 that stay: what they decide, and why
KNOWN={0x2350D5:'235090: behind the number place, where the base comes',0x32E957:'another table (32E6D0, case 11h)',0x353064:'a book has the number as a byte',
       0x923320:'the byte of a place',0x8EA16B:'22F870 is the number in another table (world+77B18h)',0xD3D47:'D3C70 picks a tactic by its place in a list'}
# native_extra_tactics.inl's own places (extra_tactics.h): 22BD60 reads the slot (twice), 1F18E0 writes it (limit, byte), 2D4C80 writes the army's (limit, byte), 232DC0 and 8FD800 read them
OWN=[(0x22BDA3,9),(0x22BEB0,9),(0x1F1B9D,5),(0x1F1BA2,7),(0x2D4F62,5),(0x2D4F67,5),(0x232DF0,6),(0x8FD856,5)]
main()
