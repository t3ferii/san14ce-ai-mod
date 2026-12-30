"""Read the UI record of a diagnostic build ([diagnostics] layout_wait=1 -> data/diagnostics/layout_wait.csv, uiview1225).
  python -X utf8 tools/ui_record.py                 last game session: every click and the windows it opened
  python -X utf8 tools/ui_record.py --coverage      all sessions: layouts seen, screen states whose code opened one, states still unseen
Rows: session_seconds,thread,wait_ms,async,layout,object,parent,callers  (callers = original return addresses, innermost first)
      session_seconds,thread,0,0,click,button L/R/D,x,y,control,vtable rva,control id,x|y|w|h,parents (inner>outer),click handler
      (handler = functor class > its next four words; r... = address inside the game; control 0 = nothing of the UI under the mouse)
Read-only. A state counts as seen when an address inside its own entry function (vtable slot 1) is among the callers."""
import argparse,bisect,collections,json,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
HEAD='session_seconds,'
def sessions(text):
    out=[]
    for line in text.splitlines():
        if line.startswith(HEAD): out.append([]); continue
        c=line.split(',')
        if not out or len(c)<8: continue      # rows of builds before uiview1225 have five columns
        try: t=float(c[0])
        except ValueError: continue
        if c[4]=='click' and len(c)==14: out[-1].append(dict(t=t,kind='click',button=c[5],at=(int(c[6]),int(c[7])),control=c[8],vtable=int(c[9],16),id=int(c[10],16),box=tuple(map(int,c[11].split('|'))),parents=[x for x in c[12].split('>') if x],handler=c[13]))
        elif c[4]!='click' and len(c)==8: out[-1].append(dict(t=t,kind='load',name=c[4],ms=float(c[2]),object=c[5],parent=c[6],callers=[int(x,16) for x in c[7].split('>') if x]))
    return [s for s in out if s]
def groups(rows):
    """[(click or None, loads until the next click)]"""
    out=[(None,[])]
    for r in rows:
        if r['kind']=='click': out.append((r,[]))
        else: out[-1][1].append(r)
    return [g for g in out if g[0] or g[1]]
def windows(rows,click):
    """layout names of the control and its parents, inner first; a freed object's address is reused, so the latest load before the click counts"""
    names={}
    for x in rows:
        if x is click: break
        if x['kind']=='load': names[x['object']]=x['name']
    return [names[o] for o in [click['control']]+click['parents'] if o in names]
def states(lib,read):
    import struct
    out=[]
    for line in (lib/'docs/orig/cycle/screen_graph.tsv').read_text(encoding='utf-8').splitlines()[1:]:
        c=line.split('\t')
        try: vt=int(c[1],16)
        except (ValueError,IndexError): continue
        out.append((c[0],struct.unpack('<Q',read(vt+8,8))[0]-0x140000000))
    return out
def selftest():
    text='\r\n'.join(['session_seconds,thread,wait_ms,async,layout','1.0,5,3.0,0,old_row',
        'session_seconds,thread,wait_ms,async,layout,object,parent,callers','0.5,5,1.0,0,title,00A,000,4E966E>4EAA9C','2.0,5,0,0,click,L,640,-3,00B,13E7278,D,1|2|3|4,00F>00A,r13F8578>0>r52F8B0','2.05,5,0,0,click,R,5,6,000,0,0,0|0|0|0,,',
        '2.1,5,9.0,0,save_list,00C,000,4A60A0','2.2,5,0.1,1,save_row,00D,00C,','torn,row'])
    s=sessions(text); assert len(s)==1 and len(s[0])==5,s
    g=groups(s[0]); assert [len(x[1]) for x in g]==[1,0,2] and g[1][0]['id']==0xD and g[1][0]['at']==(640,-3) and windows(s[0],g[1][0])==['title'] and windows(s[0],g[2][0])==[] and g[0][1][0]['callers']==[0x4E966E,0x4EAA9C] and g[2][1][1]['callers']==[]
    x=__import__('pathlib').Path(__file__).resolve().parent/'ui_explorer'/'check.py'   # not in the public source
    if x.exists(): __import__('subprocess').run([__import__('sys').executable,'-X','utf8',str(x),'--selftest'],check=True)
    print('ui_record selftest ok')
def main():
    p=argparse.ArgumentParser(); p.add_argument('--file'); p.add_argument('--coverage',action='store_true'); p.add_argument('--selftest',action='store_true'); a=p.parse_args()
    sys.stdout.reconfigure(encoding='utf-8')
    if a.selftest: return selftest()
    if a.file: f=Path(a.file)
    else:
        import san14_paths
        f=Path(san14_paths.GAME)/'AI_TacticsMod/data/diagnostics/layout_wait.csv'
    if not f.exists(): print('no record yet:',f.name); return
    S=sessions(f.read_text(encoding='utf-8',errors='replace'))
    if not S: print('no rows from a uiview1225 build yet'); return
    if not a.coverage:
        for click,loads in groups(S[-1]):
            if not click: print('  (start)')
            else:
                what=f"class {click['vtable']:X} id {click['id']:X} box {click['box']} in {' < '.join(windows(S[-1],click)) or '?'} handler {click['handler'] or '-'}" if int(click['control'],16) else 'nothing of the UI (map)'
                print(f"{click['t']:9.2f} {click['button']} {click['at']} {what}")
            for l in loads: print(f"{l['t']:9.2f}    {l['name']:<44} {'>'.join('%X'%x for x in l['callers'][:6])}")
        return
    import current_image as ci
    lib=Path(__file__).resolve().parents[2]/'San14Library'; known={x['name'] for x in json.loads((lib/'docs/orig/ui_layouts.json').read_text(encoding='utf-8'))['layouts']}
    loads=[r for s in S for r in s if r['kind']=='load']; seen={r['name'] for r in loads}&known
    import struct
    d=ci.data; pe=struct.unpack_from('<I',d,60)[0]; rva,size=struct.unpack_from('<II',d,pe+24+112+8*3)
    rt=sorted(struct.iter_unpack('<III',ci.read(rva,size//12*12))); starts=[x[0] for x in rt]
    def owner(x): i=bisect.bisect_right(starts,x)-1; return starts[i] if i>=0 and x<=rt[i][1] else 0
    owners={owner(x) for r in loads for x in r['callers']}
    st=states(lib,ci.read); hit=[n for n,e in st if owner(e) in owners]
    print(f"sessions {len(S)}, clicks {sum(r['kind']=='click' for s in S for r in s)}, loads {len(loads)}, layouts {len(seen)}/{len(known)}, states {len(hit)}/{len(st)}")
    print('states not opened yet:',', '.join(n for n,e in st if n not in set(hit)))
if __name__=='__main__': main()
