"""Per-release feature catalogue for the installer's changed-feature colours (user 2026-11-01).

  python -B -X utf8 tools/release_features.py <current version> <output json>

Reads the FeatureSelect.ps1 catalogue inside each published dist ZIP (v13.3 and later) plus the
working catalogue as <current version>. Each feature id maps to a short digest of its label, default,
parent and note, so the installer can tell new / changed / removed features between any two versions.
"""
from pathlib import Path
import hashlib,json,re,sys,zipfile

P=Path(__file__).resolve().parents[1]
ROW=re.compile(r"@\{Group='[\w]*'; Section='(\w+)'; Key='(\w+)'; Default=(\d); Requires='([\w.]*)'; Inherit='[\w.]*'; Tab='[^']+'; (?:Retired=\$true; )?"
               r"Label='((?:[^']|'')*)'; Note='((?:[^']|'')*)'")
PUBLISHED=('v13.3','v14','v14.1','v14.2','v15','v15.1','v15.2','v15.3','v15.4','v15.5','v15.6','v15.7','v15.7.1','v15.8','v15.9','v15.10','v15.11','v15.12','v15.13','v15.14','v15.15','v15.16','v15.17','v15.18','v16','v16.1','v16.2','v16.3','v16.3.1','v16.4','v16.5','v16.6','v16.7','v16.8','v16.8.1','v17','v17.1','v17.2','v18','v18.1','v18.2','v18.2.1','v18.3','v18.3.1','v18.3.2','v18.3.3','v18.3.4','v18.3.5','v18.4','v18.4.1','v18.5','v18.5.1','v18.6','v18.7','v18.7.1','v18.8','v18.8.1','v18.8.2','v18.8.3','v18.8.5','v18.9','v18.10','v18.11','v19','v19.1','v19.1.1','v19.2','v19.3','v20','v20.1')

def catalogue(text):
    # Rows hidden from the menu (Retired) are not features of that release: without this the update page listed every one of them
    # as "[없어짐] <id>" above the patch notes (118 lines before v18.4).
    text='\n'.join(line for line in text.splitlines() if 'Retired=$true;' not in line)
    rows={}
    for section,key,default,requires,label,note in ROW.findall(text):
        digest=hashlib.sha1('\x1f'.join((label,default,requires,note)).encode('utf-8')).hexdigest()[:12]
        rows[section+'.'+key]=digest
    assert rows,'no catalogue rows'
    return rows

def main():
    current,output=sys.argv[1],Path(sys.argv[2])
    versions={}
    for v in PUBLISHED:
        with zipfile.ZipFile(P/'dist'/('SAN14_AI_'+v+'_integrated.zip')) as z:
            versions[v]=catalogue(z.read('AI_TacticsMod/FeatureSelect.ps1').decode('utf-8-sig'))
    menu=(P/'distribution/FeatureSelect.ps1').read_text(encoding='utf-8-sig')
    versions[current]=catalogue(menu)
    assert len(versions[current])==menu.count('@{Group=')-menu.count('Retired=$true;'),'unparsed catalogue rows'
    output.write_text(json.dumps({'format':1,'versions':versions},ensure_ascii=False,indent=1)+'\n',encoding='utf-8')
    print(json.dumps({v:len(r) for v,r in versions.items()}))

if __name__=='__main__':main()
