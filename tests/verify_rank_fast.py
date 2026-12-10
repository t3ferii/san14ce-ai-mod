"""Independent check of rank_fast against the DRM-free analysis EXE and the captured running .text (2026-12-03 user
「160만번 … 해결해줘」): the 97700 body fingerprint the module guards, the two CALL 97700 sites in 50570 and the caller's
TEST EAX,EAX, the pow base load (MOVSD XMM7,[141357770] = 2.0), the key / ability calls (232C00, 231770 with 1/0, 0xFFF),
the direction and block conditions and the SETG result the fast comparator reproduces (src/rank_fast.h)."""
from pathlib import Path
import json,re,struct,sys
P=Path(__file__).resolve().parents[1]
exe=(P/'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe').read_bytes()
text=(P/'build/ui_native_analysis/fixture/1a4a447d_text.bin').read_bytes()
pe=struct.unpack_from('<I',exe,0x3c)[0];n=struct.unpack_from('<H',exe,pe+6)[0];so=struct.unpack_from('<H',exe,pe+20)[0]
S=[struct.unpack_from('<IIII',exe,pe+24+so+i*40+8) for i in range(n)]
def rd(rva,size):
    for vs,va,rs,ro in S:
        if va<=rva<va+max(vs,rs):return exe[ro+rva-va:ro+rva-va+size]
    raise KeyError(hex(rva))
def run(rva,size):return text[rva-0x1000:rva-0x1000+size]
def fnv(b):
    h=0xcbf29ce484222325
    for c in b:h=((h^c)*0x100000001b3)&0xffffffffffffffff
    return h
def call_target(rva):
    b=rd(rva,5);return b[0]==0xE8 and rva+5+struct.unpack_from('<i',b,1)[0]
src=(P/'src/native_rank_fast.inl').read_text(encoding='utf-8')
num=lambda name:int(re.search(name+r'=(?:GA\(GA_|GH\(0x|0x)([0-9A-Fa-f]+)',src).group(1),16)   # GA(GA_x) ids name the RVA
checks=0;fail=[]
def ok(cond,what):
    global checks;checks+=1
    if not cond:fail.append(what)
CMP,SIZE,HASH=num('kCompare'),num('kCompareSize'),num('kCompareHash')
ok(CMP==0x97700 and SIZE==0x424,'97700 and its 0x424-byte body')
ok(fnv(rd(CMP,SIZE))==HASH,'97700 exe fingerprint');ok(fnv(run(CMP,SIZE))==HASH,'97700 running fingerprint')
for site,after in ((num('kSiteA'),'85c0'),(num('kSiteB'),'85c0')):
    ok(call_target(site)==CMP,'site %X calls 97700'%site)
    ok(run(site,5)==rd(site,5),'site %X running bytes'%site)
    ok(rd(site+5,2).hex()==after,'site %X caller tests EAX (full 32-bit result)'%site)
# Direction and block conditions on context +8 / +0xC (fields read at the function start).
ok(rd(0x9773A,3).hex()=='8b4108','context +8 read');ok(rd(0x97743,3).hex()=='39710c','context +0xC compared')
# Keys: 232C00(A) then 232C00(B), / 1000 by the 0x10624dd3 multiply (signed truncation).
ok(call_target(0x9777D)==num('kKey') and call_target(0x977A1)==num('kKey'),'keys through 232C00')
ok(rd(0x97784,5).hex()=='b8d34d6210' and rd(0x977A8,5).hex()=='b8d34d6210','divide by 1000 magic')
# The pow base load the module decodes, and its value.
load=num('kPowLoad');ok(load==0xC4 and rd(CMP+load,4).hex()=='f20f103d','MOVSD XMM7,[rip+disp] at +0xC4')
base=CMP+load+8+struct.unpack_from('<i',rd(CMP+load+4,4))[0];ok(base==0x1357770,'pow base address 141357770')
ok(struct.unpack('<d',rd(base,8))[0]==2.0,'pow base value 2.0')
# The four pow sites (CALL 1410217E0), each followed by MULSD XMM0,XMM6 (x direction flag) and UCOMISD against zero.
for site in (0x978CB,0x978FC,0x97A2A,0x97A59):
    ok(call_target(site)==0x10217E0 and rd(site+5,4).hex()=='f20f59c6' and rd(site+9,5).hex()=='66410f2ec0','pow site %X'%site)
# Relation grade calls the fast path skips (2A8C90 with grade mode 1), two per loop.
for site in (0x9783B,0x9784E,0x9799B,0x979AE):ok(call_target(site)==0x2A8C90,'relation grade call %X'%site)
# Tie break 231770(x,1,0xFFF)+231770(x,0,0xFFF) for A then B, result SETG.
for site in (0x97A9F,0x97AB1,0x97ACB,0x97AE2):ok(call_target(site)==num('kAbility'),'ability call %X'%site)
ok(rd(0x97A91,5).hex()=='ba01000000' and rd(0x97AA6,2).hex()=='33d2','ability index 1 then 0')
ok(rd(0x97AF4,4).hex()=='400f9fc6','result SETG SIL')
print(json.dumps({'status':'rank_fast_static_verified' if not fail else 'failed','checks':checks,'failures':fail,'gameplay_verified':False}))
sys.exit(1 if fail else 0)
