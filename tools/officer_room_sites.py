"""Makes src/officer_room_sites.inl: the places of the original that hold 150 officers of the player's own (new1224-1: 1000 of them).

Which places there are was found by 석군 (seokgoon, 삼국지 도원결의 카페, 「신무장 1000칸 확장 패치」): this tool reads the evidence list that came with
the source of that patch and keeps only the part that makes room. Left out: several spouses for one officer and its rules (its helper code from
0xDEB10 on, record version 5), the wider stack of 61A700 (our own buffer instead) and the sizes given to delete.
    uv run --no-project --with capstone --with pefile python -X utf8 tools/officer_room_sites.py <ported_manifest...json> [--apply]
Each place = one or two whole instructions of the original (at least 5 bytes) and the instructions that run instead, in a relay of the DLL.
"""
import argparse,bisect,collections,json,pathlib,struct,subprocess,sys
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_64
ROOT=pathlib.Path(__file__).resolve().parents[1]
EXE=ROOT/'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe';OUT=ROOT/'src/officer_room_sites.inl'
OLD,NEW=150,1000
TABLE=0x87288+(11+40+256)*8          # behind the longer gate and city tables of native_base_wide.inl (kWorldSize+kWorldMore)
SLOTS=1851+NEW-OLD                   # officer entries of the longer table
OBJECT=0x1F0
# the numbers in his instructions -> ours (our table stands elsewhere; the officers' block had 30h bytes less than the original leaves)
HIS={0x872C0:TABLE,0x8C728:TABLE+SLOTS*8,0x8AC98:TABLE+1851*8,0x147140:SLOTS*OBJECT+0x40}
SPOUSE=0xDEB10                       # his helper code from here on is the other feature
SKIP={0x206039,0x13082D9,0x320A09,0x130C689,0x1311370,0x131132C,   # sizes given to delete, cleaning up after a throwing constructor
      0x335927,                      # the world's size: hook_world_alloc gives it
      0x2178D7,                      # the list manager's size: hook_call on the allocation
      0x13B20D3,0x61A70A,0x61A712,0x61A727,0x61A72F,0x61A737,0x61A749,0x61B410,0x61B41F}   # the frame of 61A700 stays
RECORDS=0x3EA                        # mov ecx,3EAh = the length of a record, grown for the spouses only
# Places src/native_officer_room.inl does itself: the number of entries in a save, the array 61A700 keeps on its stack (a buffer of ours),
# and the list the game's own file is read and written with (it stays 150 long, the others have a file of ours).
OWN_PLACES={0x317647,0x319017,0x61ACC5,0x61B371,0x61B379,0x61B3DD,0x61B3FC};OWN_FUNCTIONS={0x208DE0,0x2091B0}
# Not in his list: emptying the new officers at the start of a new game goes by the number table, 3001..3150 (cmp rbx,63C8h).
MORE=[(0x2063FE,'48 81 FB C8 63 00 00','48 81 FB 58 7E 00 00')]
def main():
    p=argparse.ArgumentParser();p.add_argument('manifest');p.add_argument('--apply',action='store_true');a=p.parse_args()
    d=json.load(open(a.manifest,encoding='utf-8'))
    pe=pefile.PE(str(EXE),fast_load=True);pe.parse_data_directories([pefile.DIRECTORY_ENTRY['IMAGE_DIRECTORY_ENTRY_EXCEPTION']])
    old=pe.get_memory_mapped_image();new=bytearray(old)
    for q in d['patches']:
        if old[q['rva']:q['rva']+len(q['before'])]!=bytes(q['before']):sys.exit('the analysis copy is another build: %X'%q['rva'])
        new[q['rva']:q['rva']+len(q['after'])]=bytes(q['after'])
    new=bytes(new);fn=sorted((e.struct.BeginAddress,e.struct.EndAddress) for e in pe.DIRECTORY_ENTRY_EXCEPTION);bg=[f[0] for f in fn]
    md=Cs(CS_ARCH_X86,CS_MODE_64);func=lambda r:fn[bisect.bisect_right(bg,r)-1]
    def instruction(rva):                                                   # the one that holds the byte, voted by every start before it
        b,_=func(rva);v=collections.Counter()
        for s in range(max(b,rva-60),rva+1):
            for x in md.disasm(old[s:rva+16],s):
                if x.address+x.size>rva:v[(x.address,x.size)]+=1;break
        return v.most_common(1)[0][0]
    def ours(code):
        for k,v in HIS.items():code=code.replace(struct.pack('<I',k),struct.pack('<I',v))
        return code
    fix={f['instruction_rva']:f for f in d['fixups']};pages=[(q['offset'],bytes(q['bytes'])) for q in d['pages']];inner={f['source_offset']:f for f in d['helper_fixups']}
    spans,calls,left=[],[],collections.Counter();seen=set()
    for q in d['patches']:
        at,size=instruction(q['rva'])
        if q['rva']==0x5300E6:at,size=0x5300E3,7
        if at in seen:continue
        seen.add(at);x=next(md.disasm(old[at:at+size],at))
        if bytes(q['before'])==struct.pack('<I',0x73A50)[:3] and x.mnemonic in('mov','sub') and '*' not in x.op_str:left['entry 0 of the table, the same in the old one']+=1;continue
        if at in SKIP:left['sizes and the frame of 61A700']+=1;continue
        if at in fix:
            t=fix[at]['target_offset']
            if t>=SPOUSE:left['spouses']+=1;continue
            off,b=next((o,b) for o,b in pages if o<=t<o+len(b));code=b'';back=None
            for y in md.disasm(b[t-off:],t):
                f=inner.get(y.address)
                if y.mnemonic=='call':
                    reg=code;target=f['target_rva'];site=at+x.size                # lea r,[rax+8]; call 208DD0 -> the call adds the distance itself
                    assert old[site]==0xE8 and target==0x208DD0 and len(reg)==7
                    r=(reg[2]>>3&7)|((reg[0]&4)<<1);calls.append((site,target,bytes([0x49 if r>7 else 0x48,0x81,0xC0|(r&7)])+struct.pack('<I',0xB5180-8)));code=None;break
                if y.mnemonic=='jmp':back=f['target_rva'];break
                code+=bytes(y.bytes)
            if code is None:continue
            if t==0x70:code=code.replace(b'\x81\xf9\xe8\x03\0\0',b'\x81\xf9\x96\0\0\0')   # the old list keeps its own 150
            spans.append((at,back-at,ours(code)));continue
        if x.mnemonic=='mov' and struct.pack('<I',RECORDS) in x.bytes:left['spouses']+=1;continue
        y=next(md.disasm(new[at:at+size],at));assert y.size==size and y.mnemonic==x.mnemonic,(hex(at),x,y)
        spans.append((at,size,ours(bytes(y.bytes))))
    spans=[s for s in spans if s[0] not in OWN_PLACES and func(s[0])[0] not in OWN_FUNCTIONS]
    for at,was,now in MORE:
        was,now=bytes.fromhex(was),bytes.fromhex(now);assert old[at:at+len(was)]==was,hex(at);spans.append((at,len(was),now))
    for at,n,_ in spans:
        if n<5 or n>32:sys.exit('%X: %d bytes'%(at,n))
    order=sorted(spans)
    for (a1,n1,_),(a2,_,_) in zip(order,order[1:]):
        if a1+n1>a2:sys.exit('%X and %X meet'%(a1,a2))
    text=lambda b:'"%s"'%''.join('\\x%02X'%c for c in b);need=sorted({func(s[0])[0] for s in spans}|{func(c[0])[0] for c in calls}|{0x208DD0,0x317630,0x61A700})
    out=['// Made by tools/officer_room_sites.py - do not edit. The places that hold 150 officers of the player\'s own; found by 석군 (seokgoon, 삼국지 도원결의',
         '// 카페), kept here only as far as they make room. function id, offset, length, original bytes, length, instructions of the relay']
    out+=['    {GA_%X,0x%X,%d,%d,%s,%s},'%(func(at)[0],at-func(at)[0],n,len(c),text(old[at:at+n]),text(c)) for at,n,c in order]
    asks=['// Made by tools/officer_room_sites.py - do not edit. The calls of the same list: function id, offset, target, length, instructions that move the pointer']+['    {GA_%X,0x%X,GA_%X,%d,%s},'%(func(s)[0],s-func(s)[0],t,len(c),text(c)) for s,t,c in sorted(calls)]+['']
    ids=(ROOT/'src/game_addresses_data.inl').read_text(encoding='utf-8');miss=['%X'%f for f in need if 'GA_%X='%f not in ids]
    print('spans',len(spans),'calls',len(calls),'functions',len(need),dict(left));print('missing ids',len(miss),' '.join(miss))
    if a.apply:OUT.write_text('\n'.join(out+['']),encoding='utf-8',newline='\n');OUT.with_name('officer_room_asks.inl').write_text('\n'.join(asks),encoding='utf-8',newline='\n');print('written')
main()
