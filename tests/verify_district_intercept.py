import sys as _s14sys;_s14sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools'));from san14_paths import GAME,RUNTIME  # layout-sep 2026-12-11
import sys as _s, os as _o; _s.path.insert(0, _o.path.dirname(_o.path.abspath(__file__))); import ga_expand  # user 2026-11-05 patch resilience: sources spell addresses as GA(GA_x)
"""Current-build caller/ABI checks for the existing dispatcher policy gate."""
from pathlib import Path
import hashlib,json,struct
P=Path(__file__).resolve().parents[1];ROOT=GAME
raw=(P/'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe').read_bytes()
sha=lambda b:hashlib.sha256(b).hexdigest()
assert sha(raw)=='1a4a447d14e68c40ad2a5107c29c7341c10eee8fc297a7b35032900c341dbcaa'
assert sha((ROOT/'SAN14CE_KO.exe').read_bytes()) in ('87ed4e46590e0939c9efcaef14fa0f892917604dfda86e0a4be319fccffa2d6a','782cf229a56cdde2b95399e0e7536740b3f5e96bea702679365e4dad061abdce') # Steam EXE: 87ed4e46 = before the 2026-11-05 update, 782cf229 = buildid 25953386 (build table, nothing weakened)
pe=struct.unpack_from('<I',raw,60)[0];at=pe+24+struct.unpack_from('<H',raw,pe+20)[0]
sections=[struct.unpack_from('<IIII',raw,at+i*40+8) for i in range(struct.unpack_from('<H',raw,pe+6)[0])]
def read(r,n):
    vs,va,z,f=next(s for s in sections if s[1]<=r and r+n<=s[1]+s[2])
    return raw[f+r-va:f+r-va+n]
assert read(0x361C2,5)==bytes.fromhex('e8697a1b00')
assert 0x361C7+struct.unpack('<i',read(0x361C3,4))[0]==0x1edc30
assert read(0x361C7,3)==bytes.fromhex('4c8bf8') # command result kept in R15
assert read(0x36204,5)==bytes.fromhex('bb02000000') # invalid result -> BT failure2
assert struct.unpack('<Q',read(0x1349b20,8))[0]==0x140035a70
policy=(P/'src/native_district_intercept.inl').read_text(encoding='utf-8')
link=(P/'src/native_district_intercept_link.inl').read_text(encoding='utf-8')
assert 'policy==kPolicySupport?(action==2 || action==3?Allow:BlockSupport):(military(action)?BlockDomestic:Allow)' in policy
assert 'kPolicyDomestic=4,kPolicySupport=5' in policy and 'district[0x17]' in policy and 'district[0x15]' not in policy
assert '(0x2350F0)(district)' in policy
assert 'valid(direct) && district==direct' in policy.replace('!valid(direct) || district==direct','valid(direct) && district==direct')
assert 'GetModuleHandle' not in link and 'prepare_link(link,0x1EDC30,0xE9,stub)' in link
assert read(0x1EDC30,16)==bytes.fromhex('405556574154415541564157488d6c24'),'dispatcher entry'
# Condition 84 (v12.19): C2610 jump table C38A0[0x54-1] -> stub C2F65 whose CALL at C2F73 is AEE60.
stub=struct.unpack('<I',read(0xC4930+(0x54-1)*4,4))[0]
assert stub==0xC3FF5 and read(0xC4003,1)==bytes([0xE8]) and 0xC4008+struct.unpack('<i',read(0xC4004,4))[0]==0xAFDC0
assert read(0xC4000,16)==bytes.fromhex('498bcae8b8bdfeff0fb6d04883c4205d')
assert 'prepare_link(link,0xC4003,0xE8,relay+3392)' in link and 'args[0]==5 && args[3]==15' in link and 'restricted_corps(corps)' in link
sortie=(P/'src/native_sortie.inl').read_text(encoding='utf-8')
i=sortie.index('static Obj sortie_dispatch_from')
assert sortie.index('district_intercept::blocked(command)',i) < sortie.index('original_sortie_dispatch',sortie.index('district_intercept::blocked(command)',i))
# report1222-1: the two callers that write army+13C with no null check, and the pass for them ahead of every refusal.
for site,after,base,size in ((0x772E75,0x772E7A,0x772CB0,0x335),(0x3C3399,0x3C339E,0x3C2EC0,0x552)):
    assert read(site,1)==b'\xe8' and site+5+struct.unpack('<i',read(site+1,4))[0]==0x1edc30 and base<after<=base+size
    assert '{GA(GA_%X),0x%X}'%(base,size) in policy or '{0x%X,0x%X}'%(base,size) in policy
assert sortie.index('district_intercept::needs_army(back)') < sortie.index('district_intercept::blocked(command)')
assert '!needs_army(back) && blocked(command)' in link
install=(P/'src/native_split_install.inl').read_text(encoding='utf-8')
assert 'district_intercept::prepare(s.intercept,r)' in install and 'publish_link(s.intercept)' in install
assert 'combat_standin::owned_by()==combat_standin::kOurs' in install.split('static void split_intercept_publish() {')[1].split('\n}')[0]   # indep1222-3: one owner of 1EC890
result={'status':'district_intercept_native_verified','native_call_rva':'0x361C2',
        'native_return_rva':'0x361C7','original_dispatch':'0x1EDC30','invalid_result_bt_failure':2,
        'new_hooks':1,'owner':'1EC890 dispatcher: combat sortie_dispatch, else SAN14_Convenience.dll entry hook (never both)',
        'protected_native_departure_slot':'0x1349B20 remains convenience/personnel owner',
        'policy_rules':{'corps+17=5 지원':'transport (2/3) only','corps+17=4 내정':'no 1/4/5/7/14'},'policy_byte_live_measured':True,'ui_policy_label_order_observed':False,
        'gameplay_verified':False,'build_or_install_performed_by_this_check':False}
out=P/'build/development/district_intercept';out.mkdir(parents=True,exist_ok=True)
(out/'native_verification.json').write_text(json.dumps(result,ensure_ascii=False,indent=2),encoding='utf-8')
print(json.dumps(result,ensure_ascii=False))
