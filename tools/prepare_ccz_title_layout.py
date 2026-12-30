"""Append a native title-menu row to the current merged layout bank; never install it.

Only E7A28866 changes. Existing records/bank bytes remain byte-for-byte intact.
Native CTitleState 4E81D0 binds 13,20,22,24,26,28,30,32; their IDs stay fixed.
2026-12-02 (scenario editor v2): 37 -> 41 nodes. 37/38 = 조조전 row + art (1360,940), 39/40 = 「시나리오 편집」 row + art directly above
(1360,840). The 39-node payload of the 조조전-only install is a known previous version and is replaced.
compat1210 (user 2026-12-10 「모드 버튼도 그 위에 표시되는걸 원하는데」): 41 -> 43 nodes, 41/42 = 「모드」 row + art above 「시나리오 편집」
(1360,740). The runtime packs the present rows bottom-up into the slots 37, 39, 41 (조조전, 시나리오 편집, 모드), so 「모드」 alone sits at
1360,940. The 41-node payload is the previous version and is replaced.
hire1217 (user 2026-12-17 「고용무장 편집기」): 43 -> 45 nodes, 43/44 = the fourth slot (1360,640), so four rows fit. The 43-node payload is the
previous version and is replaced.
title1217-1 (user 2026-12-17 「우측하단에 모드 버튼하나만 남기고 … 드롭다운식으로」): 45 -> 47 nodes, 45/46 = the fifth slot (1360,540): 「모드」 at the
bottom folds and unfolds up to four rows above it. The 45-node payload is the previous version and is replaced.
title1217-7 (user 2026-12-17 「칸사이의 공간이 원작의 메뉴 간격보다 넓은거같아 조금 줄여줘」): the slots stand 84.5 apart as the original rows
(196, 111.5, 27, ... -395.5) instead of 100; the lowest stays at -400.
formrules1228 (user 2026-12-28 「진형 규칙」): 47 -> 49 nodes, 47/48 = the sixth slot. The 47-node payload is the previous version and is replaced.
"""
from pathlib import Path
import argparse,base64,hashlib,json,struct,sys,zlib
P=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(P/'research/speed_buttons'))
import g1t
K=0xE7A28866
ORIGINAL='b2f595e26ad052cd1882319da72f6846a1ae1ddaf068a1cd4860f13df095e216'
sha=lambda b:hashlib.sha256(b).hexdigest()
def split(d):
    assert d[:8]==b'LCSK9500';sections=[];at=76
    while at<len(d):
        kind,size=struct.unpack_from('<II',d,at);assert size>=8 and at+size<=len(d)
        sections.append((kind,at,size));at+=size
    assert at==len(d)
    _,sec,total=next(s for s in sections if s[0]==1)
    nsize,xsize=struct.unpack_from('<II',d,sec+8);count=struct.unpack_from('<H',d,sec+18)[0]
    hsize=struct.unpack_from('<I',d,sec+20)[0];assert hsize+nsize+xsize==total
    start=sec+hsize;end=start+nsize;pos=[];at=start
    for i in range(count):
        at=d.find(struct.pack('<HHH',i,i,1),at,end);assert at>=0;pos.append(at);at+=1
    pos.append(end);recs=[d[a:b] for a,b in zip(pos,pos[1:])]
    return sections,sec,hsize,recs,d[end:sec+total]
def append_names(tabs,names):
    out=b'';at=0
    while at<len(tabs):
        kind,count,size=struct.unpack_from('<III',tabs,at);raw=tabs[at:at+size];at+=size
        if kind!=1:out+=raw;continue
        offsets=list(struct.unpack_from('<%dI'%count,raw,12));body=raw[12+4*count:]
        for name in names:offsets.append(len(body));body+=struct.pack('<I',len(name))+name
        out+=struct.pack('<III',kind,len(offsets),12+4*len(offsets)+len(body))+struct.pack('<%dI'%len(offsets),*offsets)+body
    assert at==len(tabs);return out
STEP=84.5   # the original menu rows' distance
def patch(d,*,bottom_right=True,editor=True,mod=True,hire=True,top=True,forms=True,step=STEP):
    assert sha(d)==ORIGINAL,'Unexpected title layout: preserve it instead of overwriting'
    sections,sec,hsize,recs,tabs=split(d);assert len(recs)==37
    assert editor or not mod,'the 모드 slot follows the editor slot'
    hire=hire and mod;top=top and hire;forms=forms and top   # the fourth slot follows the third, the fifth the fourth
    added=((12 if forms else 10 if top else 8 if hire else 6) if mod else 4) if editor else 2;count=37+added
    original=list(recs);recs=list(map(bytearray,recs))
    assert len(recs[32])==88 and len(recs[33])==736
    assert struct.unpack_from('<HHH',recs[32],50)==(12,0,1)
    # Retain the former variant only to recognize the known installed payload.
    # New payloads preserve all eight original rows byte-for-byte.
    if not bottom_right:
        for i in (13,20,22,24,26,28,30,32):
            y=struct.unpack_from('<f',recs[i],12)[0];struct.pack_into('<f',recs[i],12,y+84.5)
    parent_children=struct.unpack_from('<H',recs[12],54)[0];struct.pack_into('<H',recs[12],54,parent_children+added//2)
    row=bytearray(original[32]);art=bytearray(original[33]);struct.pack_into('<HH',row,0,37,37);struct.pack_into('<HH',art,0,38,38);struct.pack_into('<H',art,50,37)
    if bottom_right:struct.pack_into('<ff',row,8,400.0,-400.0) # Native position 1360,940; size510x96, margins50/44.
    recs+=[row,art];names=[b'02_01_menu_btn_ccz',b'base_ccz']
    if editor:   # parent-local y is up: 540-840 = -300 puts the row centre at screen 1360,840, 100 px above 조조전 (row height 96)
        erow=bytearray(original[32]);eart=bytearray(original[33]);struct.pack_into('<HH',erow,0,39,39);struct.pack_into('<HH',eart,0,40,40);struct.pack_into('<H',eart,50,39)
        struct.pack_into('<ff',erow,8,400.0,-400.0+1*step)
        recs+=[erow,eart];names+=[b'02_01_menu_btn_editor',b'base_editor']
    if mod:      # 540-740 = -200: the third slot, 100 px above the editor slot
        mrow=bytearray(original[32]);mart=bytearray(original[33]);struct.pack_into('<HH',mrow,0,41,41);struct.pack_into('<HH',mart,0,42,42);struct.pack_into('<H',mart,50,41)
        struct.pack_into('<ff',mrow,8,400.0,-400.0+2*step)
        recs+=[mrow,mart];names+=[b'02_01_menu_btn_mod',b'base_mod']
    if hire:     # 540-640 = -100: the fourth slot
        hrow=bytearray(original[32]);hart=bytearray(original[33]);struct.pack_into('<HH',hrow,0,43,43);struct.pack_into('<HH',hart,0,44,44);struct.pack_into('<H',hart,50,43)
        struct.pack_into('<ff',hrow,8,400.0,-400.0+3*step)
        recs+=[hrow,hart];names+=[b'02_01_menu_btn_hire',b'base_hire']
    if top:      # 540-540 = 0: the fifth slot
        trow=bytearray(original[32]);tart=bytearray(original[33]);struct.pack_into('<HH',trow,0,45,45);struct.pack_into('<HH',tart,0,46,46);struct.pack_into('<H',tart,50,45)
        struct.pack_into('<ff',trow,8,400.0,-400.0+4*step)
        recs+=[trow,tart];names+=[b'02_01_menu_btn_top',b'base_top']
    if forms:    # the sixth slot
        frow=bytearray(original[32]);fart=bytearray(original[33]);struct.pack_into('<HH',frow,0,47,47);struct.pack_into('<HH',fart,0,48,48);struct.pack_into('<H',fart,50,47)
        struct.pack_into('<ff',frow,8,400.0,-400.0+5*step)
        recs+=[frow,fart];names+=[b'02_01_menu_btn_forms',b'base_forms']
    nrec=b''.join(recs);xtab=append_names(tabs,names)
    head=bytearray(d[sec:sec+hsize]);struct.pack_into('<III',head,4,hsize+len(nrec)+len(xtab),len(nrec),len(xtab));struct.pack_into('<H',head,18,count);struct.pack_into('<I',head,24,hsize+len(nrec))
    _,_,oldtotal=next(s for s in sections if s[0]==1)
    out=bytearray(d[:sec])+head+nrec+xtab+d[sec+oldtotal:]
    # +20 is a uint16 node count. +22 is a separate original field (4 here).
    # A uint32 write erased it; the footer layout happened to have zero there.
    struct.pack_into('<I',out,8,len(out));struct.pack_into('<H',out,20,count)
    # Count declarations for the appended 0x58 and 0x2E0 records.
    for offset in (24,30):struct.pack_into('<H',out,offset,struct.unpack_from('<H',d,offset)[0]+added//2)
    _,_,_,after,_=split(out);assert len(after)==count
    allowed={12} if bottom_right else {12,13,20,22,24,26,28,30,32}
    assert all(after[i]==original[i] for i in range(37) if i not in allowed)
    assert after[37][4:8]==original[32][4:8] and after[37][16:]==original[32][16:]
    assert after[38][4:50]==original[33][4:50] and after[38][52:]==original[33][52:]
    if editor:
        assert after[39][4:8]==original[32][4:8] and after[39][16:]==original[32][16:] and struct.unpack_from('<ff',after[39],8)==(400.0,-400.0+1*step)
        assert after[40][4:50]==original[33][4:50] and after[40][52:]==original[33][52:] and struct.unpack_from('<H',after[40],50)[0]==39
    if mod:
        assert after[41][4:8]==original[32][4:8] and after[41][16:]==original[32][16:] and struct.unpack_from('<ff',after[41],8)==(400.0,-400.0+2*step)
        assert after[42][4:50]==original[33][4:50] and after[42][52:]==original[33][52:] and struct.unpack_from('<H',after[42],50)[0]==41
    if hire:
        assert after[43][4:8]==original[32][4:8] and after[43][16:]==original[32][16:] and struct.unpack_from('<ff',after[43],8)==(400.0,-400.0+3*step)
        assert after[44][4:50]==original[33][4:50] and after[44][52:]==original[33][52:] and struct.unpack_from('<H',after[44],50)[0]==43
    if top:
        assert after[45][4:8]==original[32][4:8] and after[45][16:]==original[32][16:] and struct.unpack_from('<ff',after[45],8)==(400.0,-400.0+4*step)
        assert after[46][4:50]==original[33][4:50] and after[46][52:]==original[33][52:] and struct.unpack_from('<H',after[46],50)[0]==45
    if forms:
        assert after[47][4:8]==original[32][4:8] and after[47][16:]==original[32][16:] and struct.unpack_from('<ff',after[47],8)==(400.0,-400.0+5*step)
        assert after[48][4:50]==original[33][4:50] and after[48][52:]==original[33][52:] and struct.unpack_from('<H',after[48],50)[0]==47
    assert out[22:24]==d[22:24] and out[32:76]==d[32:76]
    return bytes(out)
def entry(raw,body):
    csz=struct.unpack_from('<Q',raw,16)[0];head=bytearray(raw[:len(raw)-csz]);compressed=b''
    for at in range(0,len(body),16384):
        chunk=zlib.compress(body[at:at+16384],6);compressed+=struct.pack('<I',len(chunk))+chunk
    compressed+=struct.pack('<I',0);struct.pack_into('<QQQ',head,8,len(head)+len(compressed),len(compressed),len(body));struct.pack_into('<I',head,48,zlib.crc32(compressed)&0xffffffff)
    out=bytes(head)+compressed;assert g1t.decompress(out)==body;return out
def main():
    ap=argparse.ArgumentParser();ap.add_argument('--output',default='build/development/ccz_title_layout');args=ap.parse_args()
    source=P/'build/input_package';out=P/args.output
    j=json.loads((source/'traits9_layout.json').read_text(encoding='utf-8-sig'));before=(source/'traits9_layout.bin').read_bytes();assert sha(before)==j['bank_sha256']
    existing=[r for r in j['records'] if r['ktid']==K];assert len(existing)<=1
    base=(P/'research/ui_atlas/layout_bodies/E7A28866.lcsk').read_bytes();body=patch(base)
    if existing:
        old=existing[0];raw=before[old['offset']:old['offset']+old['size']]
        ccz_only=patch(base,editor=False,mod=False,step=100.0);previous=patch(base,bottom_right=False,editor=False,mod=False);former=bytearray(previous);struct.pack_into('<I',former,20,39)
        editor_only=patch(base,mod=False,step=100.0)   # the 41-node title before compat1210
        four_rows=patch(base,top=False,step=100.0)   # the 45-node title before title1217
        three_rows=patch(base,hire=False,step=100.0)   # the 43-node title before hire1217
        five_rows=patch(base,forms=False,step=100.0)   # the 47-node title of local631
        folded=patch(base,forms=False)   # the 47-node title before formrules1228
        assert g1t.decompress(raw) in (body,folded,five_rows,four_rows,three_rows,editor_only,ccz_only,previous,bytes(former)),'Unknown local title layout; do not overwrite'
        index=base64.b64decode(old['original_entry'])
    else:
        raw=g1t.raw_entry(K);assert sha(g1t.decompress(raw))==ORIGINAL
        r=g1t.rows()[K];index=g1t.RDB.read_bytes()[r['index_offset']:r['index_offset']+r['index_size']]
    new=entry(raw,body)
    assert struct.unpack_from('<I',index,36)[0]==K
    record=dict(ktid=K,offset=len(before),size=len(new),dsz=len(body),original_entry=base64.b64encode(index).decode())
    kept=[r for r in j['records'] if r['ktid']!=K]
    bank=before+new;result=dict(j);result.update(bank_sha256=sha(bank),bank_size=len(bank),records=kept+[record],ccz_title=dict(layout=K,node=37,art=38,nodes=49,original_sha256=ORIGINAL,native_position=[1360,940],original_menu_preserved=True,editor_node=39,editor_art=40,editor_position=[1360,855.5],mod_node=41,mod_art=42,mod_position=[1360,771],hire_node=43,hire_art=44,hire_position=[1360,686.5],top_node=45,top_art=46,top_position=[1360,602],forms_node=47,forms_art=48,forms_position=[1360,517.5]))
    if existing:result['replaces_ktids']=[K]
    out.mkdir(parents=True,exist_ok=False)
    (out/'traits9_layout.bin').write_bytes(bank);(out/'traits9_layout.json').write_text(json.dumps(result,ensure_ascii=False,indent=1)+'\n',encoding='utf-8')
    assert bank[:len(before)]==before and result['records'][:-1]==kept
    print(json.dumps(dict(status='ccz_title_layout_prepared',records=len(result['records']),original_records_preserved=True,sha256=sha(bank))))
if __name__=='__main__':main()
