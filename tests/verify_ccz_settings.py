import sys as _s, os as _o; _s.path.insert(0, _o.path.dirname(_o.path.abspath(__file__))); import ga_expand  # user 2026-11-05 patch resilience: sources spell addresses as GA(GA_x)
"""Title/native/layout/config evidence, independent of mocked UI calls. No game launch."""
from pathlib import Path
import hashlib,json,re,struct,sys
P=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(P/'research/ui_atlas'));from build_catalog import PE
from build_layouts import parse_layout
sys.path.insert(0,str(P/'tools'));import prepare_ccz_title_layout as layout
source=(P/'src/native_ccz_title.inl').read_text(encoding='utf-8');pe=PE(P/'build/ui_native_analysis/editor83_b25953386/game.exe.unpacked.exe')
split=(P/'src/native_split_install.inl').read_text(encoding='utf-8')
running=(P/'build/ui_native_analysis/fixture/1a4a447d_text.bin').read_bytes();checks=0
def check(value,label):
    global checks
    assert value,label;checks+=1
def fnv(b):
    h=0xcbf29ce484222325
    for c in b:h=(h^c)*0x100000001b3&0xffffffffffffffff
    return h
guards=re.findall(r'\{0x([0-9A-F]+),(0x[0-9A-F]+|64),0x([0-9A-F]+)ull\}',source)
check(len(guards)==14,'all native guards parsed')
for a,n,h in guards:
    a=int(a,16);n=int(n,0);b=pe.read(a,n)
    check(b==running[a-0x1000:a-0x1000+n] and fnv(b)==int(h,16),'guard vs independent executable + running code '+hex(a))
for slot,target in [(8,0x506ED0),(16,0x4FBB70),(40,0x50DEC0)]:check(struct.unpack('<Q',pe.read(0x13E7E98+slot,8))[0]==0x140000000+target,'CTitleState native slot '+str(slot))
calls=(P/'research/ghidra_full/1a4a447d14e68c40/calls.tsv').read_text(encoding='utf-8')
for site in ('004EAB5D	00870470','004EAB81	009309C0','004EABAE	00930640','004EACA1	00869690'):check('004EAA10	'+site+'	direct' in calls,'title builder ABI call (ghidra export) '+site)
# 2026-11-04: the title layout stage (build/development/ccz_title_right_layout) was merged; check the install package itself.
stage=P/'build/input_package';j=json.loads((stage/'traits9_layout.json').read_text(encoding='utf-8-sig'));bank=(stage/'traits9_layout.bin').read_bytes()
check(hashlib.sha256(bank).hexdigest()==j['bank_sha256'],'merged layout bank hash')
original=(P/'research/ui_atlas/layout_bodies/E7A28866.lcsk').read_bytes();check(hashlib.sha256(original).hexdigest()==layout.ORIGINAL,'retained original title layout identity')
body=layout.patch(original);five_rows=layout.patch(original,forms=False);four_rows=layout.patch(original,top=False);three_rows=layout.patch(original,hire=False);editor_only=layout.patch(original,mod=False);ccz_only=layout.patch(original,editor=False,mod=False);record=next(r for r in j['records'] if r['ktid']==layout.K)
staged=layout.g1t.decompress(bank[record['offset']:record['offset']+record['size']])
# 2026-12-02 scenario editor v2: the 41-node title (editor row 39/40) reaches build/input_package with the next layout install
# (local_install -Layout); until then the staged package may still hold the 39-node 조조전-only title. Both are checked.
# compat1210: the 43-node title (「모드」 row 41/42) comes with tools/build_native_panels.py (--layout build/native_panels).
# hire1217: the 45-node title (fourth slot 43/44) comes the same way.
# formrules1228: the 49-node title (sixth slot 47/48) comes the same way.
check(staged in (body,five_rows,ccz_only,*(layout.patch(original,step=100.0,**k) for k in (dict(forms=False),dict(top=False),dict(hire=False),dict(mod=False)))),'staged title matches deterministic patch')
check(layout.STEP==84.5,'title1217-7: our rows stand as far apart as the original menu rows')
_,_,_,original_records,_=layout.split(original)
for title,total in ((body,49),(five_rows,47),(four_rows,45),(three_rows,43),(editor_only,41),(ccz_only,39)):
    parsed,nodes=parse_layout(title,layout.K)
    check(parsed['node_count']==total and parsed['parent_tree_status']=='all_indices_and_child_counts_consistent','all title parent/child links and counts '+str(total))
    check(nodes[37]['parent_id']==12 and nodes[38]['parent_id']==37 and nodes[37]['x']==400 and nodes[37]['y']==-400,'CCZ row independent bottom-right placement')
    _,_,_,new_records,_=layout.split(title)
    check(all(new_records[i]==original_records[i] for i in range(37) if i!=12),'all original title records preserved except parent child count (user 2026-11-03)')
    check(nodes[0]['x']+nodes[12]['x']==0 and nodes[0]['y']+nodes[12]['y']==0 and nodes[37]['x']-nodes[0]['x']==1360 and nodes[0]['y']-nodes[37]['y']==940,'native bottom-right coordinates have 50/44 viewport margins')
    counts=tuple(sum(r['size']==s for r in nodes) for s in (88,144,224,736))
    check(struct.unpack_from('<4H',title,24)==counts,'title header record counts match all actual node types')
    check(struct.unpack_from('<H',title,20)[0]==total and title[22:24]==original[22:24]==b'\x04\x00','16-bit node count preserves adjacent nonzero original header field (user 2026-11-02)')
    check(title[12:20]==original[12:20] and title[32:76]==original[32:76],'unrelated title header and animation declarations preserved')
    if total>=41:check(nodes[39]['parent_id']==12 and nodes[40]['parent_id']==39 and nodes[39]['x']==400 and nodes[39]['y']==-400+1*layout.STEP and nodes[0]['y']-nodes[39]['y']==940-1*layout.STEP and new_records[39][16:]==new_records[37][16:],'editor row directly above the CCZ row, same native row record (user 2026-12-02)')
    if total>=43:check(nodes[41]['parent_id']==12 and nodes[42]['parent_id']==41 and nodes[41]['x']==400 and nodes[41]['y']==-400+2*layout.STEP and nodes[0]['y']-nodes[41]['y']==940-2*layout.STEP and new_records[41][16:]==new_records[37][16:],'모드 row slot above the editor slot, same native row record (compat1210, user 2026-12-10)')
    if total>=45:check(nodes[43]['parent_id']==12 and nodes[44]['parent_id']==43 and nodes[43]['x']==400 and nodes[43]['y']==-400+3*layout.STEP and nodes[0]['y']-nodes[43]['y']==940-3*layout.STEP and new_records[43][16:]==new_records[37][16:],'fourth row slot above the third, same native row record (hire1217, user 2026-12-17)')
    if total>=47:check(nodes[45]['parent_id']==12 and nodes[46]['parent_id']==45 and nodes[45]['x']==400 and nodes[45]['y']==-400+4*layout.STEP and new_records[45][16:]==new_records[37][16:],'fifth row slot above the fourth, same native row record (title1217, user 2026-12-17)')
    if total==49:check(nodes[47]['parent_id']==12 and nodes[48]['parent_id']==47 and nodes[47]['x']==400 and nodes[47]['y']==-400+5*layout.STEP and new_records[47][16:]==new_records[37][16:],'sixth row slot above the fifth, same native row record (formrules1228, user 2026-12-28)')
ranges=sorted((r['offset'],r['offset']+r['size']) for r in j['records'])
check(sum(r['ktid']==layout.K for r in j['records'])==1 and all(x[1]<=y[0] for x,y in zip(ranges,ranges[1:])) and ranges[-1][1]<=len(bank),'title record once and all layout records disjoint inside the bank')
appearance=(P/'src/ccz_appearance.h').read_text(encoding='utf-8')
check('low=70,high=90' in appearance and 'forms.fill(255)' in appearance,'unchanged default leadership and personal masks')
for n in ['installer/InstallerGui.cs','distribution/FeatureSelect.ps1','FeatureSelect.ps1']:check('ccz_appearance.profile' in (P/n).read_text(encoding='utf-8-sig'),'registered raw profile '+n)
asset=(P/'assets/ccz/ccz_units.bin').read_bytes();_,_,count,table=struct.unpack_from('<4s3I',asset)
cells={struct.unpack_from('<H',asset,table+i*16)[0] for i in range(count)}
check(all(c*3 in cells for c in range(190)),'every selectable common class exists in current sprite atlas')
check('ccz_module_abi=10' in (P/'src/ccz_module_api.h').read_text(encoding='utf-8').replace(' ',''),'CCZ API ABI 10 (2026-11-22 band duel entry 2CCC60; 2026-11-20 band capture entry 2801C0 + exchange/fire; band max morale entry + power; 2026-11-19 command-window entry; install_idle_flags; local17 sprite_fallback flag, 2026-11-17 bands, 2026-11-18 band face texture)')
check(source.index('current=pane=button=editor_pane=editor_button=nullptr')<source.index('next_pick(next_leave,0x4FBB70)'),'clear title references (조조전 and editor rows) before native destruction')
check('mod_window::leave(state,arg);' in source and source.index('mod_window::leave(state,arg);')<source.index('next_pick(next_leave,0x4FBB70)'),'mod window pane released before the native title destruction (compat1210)')
check('const unsigned slots[]={kButton,kEditorButton,kModButton,kHireNode,kTopNode,kFormsNode};' in source and source.index('row(L"모드",fp,fb,32)')<source.index('row(have>1?L"설정":L"모드",mp,mb,16)')<source.index('row(L"시나리오 편집",ep,eb,8)')<source.index('row(L"진형 규칙",rp,rb,32)')<source.index('row(L"고용무장 편집기",hp,hb,24)')<source.index('row(L"조조전",p,b,0)'),'모드 at the bottom, above it 설정, 시나리오 편집, 고용무장 편집기, 조조전 (title1217-1, user 2026-12-17)')
check(source.index('t->leave(state,arg);')<source.index('mod_window::leave(state,arg);'),'진형 규칙 window closed before the native title destruction (formrules1228)')
check(source.index('window->leave(state,arg);')<source.index('mod_window::leave(state,arg);'),'고용무장 편집기 window closed before the native title destruction (hire1217)')
check('cover(state,window_open());' in source and 'return mod_window::is_open() || hire_open() || forms_open();' in source and '#include "native_mod_window.inl"' in source,'title menu rows hidden while the mod window is up (compat1210)')
check('ccz_settings::show();' in source and 'GetForegroundWindow' not in source,'native asynchronous title entry without Windows popup')
check('kAttachSite=0x4EAC33' in source and 'layout_client::call(kAttachSite' in source,'last native title-row attach callsite registered with the Layout manager (user 2026-11-05 Layout compatibility design 8: target judged by the manager)')
callsite_bytes=b'\xE8\x88\xD9\x37\x00';check(pe.read(0x4EAC33,5)==callsite_bytes,'plain executable title attach callsite bytes')
check(running[0x4EAC33-0x1000:0x4EAC33-0x1000+5]==callsite_bytes,'retained running code title attach callsite bytes')
check(0x4EAC33+5+struct.unpack('<i',callsite_bytes[1:])[0]==0x8685C0,'independent callsite target calculation')
check('next_pick(next_attach,0x8685C0)(root,id,object,order);' in source,'native row attach executes before mod insertion')
check('if(id!=32 || !initializing || initializing_button_added)return;' in source and 'if(add_button(initializing))initializing_button_added=true;' in source,'only last native row triggers one in-constructor CCZ insertion')
check('initializing=nullptr;return result;' in source and 'next_pick(next_initialize,0x506ED0)(state);add_button(state)' not in source,'late post-constructor insertion removed')
import registry_text as R
check('ccz_title::install()' in R.row('ccz_title') and R.index('ccz_title') < R.index('layout_wait'),'title hook is registered before layout_wait (86E0C0 entry patch removed, user 2026-11-05 Layout compatibility design 8.3)')
editor=(P/'src/native_ccz_editor.inl').read_text(encoding='utf-8')
check('unified_dialogs::choices' in editor and 'unified_dialogs::number' in editor and 'DialogBox' not in editor and 'CreateWindow' not in editor,'game-native list and numeric editors')
check('ccz_preview::picture' in editor and 'session->catalog.entries' not in editor and 's.catalog.entries' in editor,'all source shapes and actual representative images')
adapter=R.adapter_text()   # W5: the adapter plus the generated unity include lists
check('#include "native_ccz_editor.inl"' in adapter and '#include "native_ccz_settings.inl"' not in adapter,'old Windows dialog no longer compiled into the game module')
meta=json.loads((P/'assets/ccz/ccz_catalog.json').read_text(encoding='utf-8'))
catalog=(P/'assets/ccz/ccz_catalog.bin').read_bytes()
check(hashlib.sha256(catalog).hexdigest()==meta['sha256'] and meta['count']==1078,'full catalog hash and nonempty source count')
check(meta['counts']['신조조전']['nonempty']==686 and meta['counts']['조조전']['nonempty']==392,'both source folders included')
check(catalog[16:1040]==asset[16:1040],'existing default-source palette and team mask unchanged')
check('ccz_module_abi=10' in (P/'src/ccz_module_api.h').read_text(encoding='utf-8').replace(' ',''),'new cell settings do not change DLL API')
preview=(P/'src/native_ccz_preview.inl').read_text(encoding='utf-8')
check('release_pending' in preview and 'std::vector<unsigned>().swap(pixels)' in preview,'preview resources released after leaving editor')
print(json.dumps(dict(status='ccz_settings_static_passed',checks=checks,live_game=False)))
