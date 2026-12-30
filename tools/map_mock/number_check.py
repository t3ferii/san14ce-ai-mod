# 함께 오는 확대전장의 새 판이 지난 공개판의 세이브를 어지럽히지 않는가(map1225-27).
# 세이브는 무장·명품·개성·전법을 번호로 안다. 같은 번호가 다른 사람이나 다른 것이 되면 하던 판의 무장 이름과 능력이 바뀐다.
# 쓰는 법: uv run --no-project python -X utf8 tools/map_mock/number_check.py <지난 공개 ZIP, 또는 자료실에 올린 파일을 둔 폴더 dist/library> [폴더 = assets/scenarios/battles]
import collections,os,re,sys,zipfile
OWNED={0,1,2,3,4,5,6}   # 개성·전법·무장의 글. 땅에 묶인 글(주·이점·명승지)은 세이브가 자기 것을 지킨다
GROUND={11,12,14}
def rows(text):
    t={}
    for l in text.splitlines():
        w=l.split(' ',3)
        if w[0]=='text' and len(w)==4 and int(w[2]) not in GROUND:t[('글 '+w[2],int(w[1]))]=w[3]
        elif w[0]=='treasurename' and len(w)==4:t[('명품 이름 '+w[2],int(w[1]))]=w[3]
        elif w[0]=='personnew':t[('새 무장',int(w[1]))]='있음'
    return t
def served(at):
    if not os.path.isdir(at):
        z=zipfile.ZipFile(at);return {os.path.basename(n):z.read(n).decode('utf-8-sig') for n in z.namelist() if 'scenarios/battles/' in n and n.endswith('.s14scn')}
    last={};old={}   # <id>_<n>.zip: the last one of each
    for f in os.listdir(at):
        m=re.fullmatch(r'(\w+)_(\d+)\.zip',f)
        if m:last[m[1]]=max(last.get(m[1],0),int(m[2]))
    for k,n in last.items():
        z=zipfile.ZipFile(os.path.join(at,f'{k}_{n}.zip'));old[z.namelist()[0]]=z.read(z.namelist()[0]).decode('utf-8-sig')
    return old
def main():
    folder=sys.argv[2] if len(sys.argv)>2 else 'assets/scenarios/battles';bad=0
    old=served(sys.argv[1])
    for f in sorted(os.listdir(folder)):
        if not f.endswith('.s14scn'):continue
        if f not in old:print('새 전장',f);continue
        a,b=rows(old[f]),rows(open(os.path.join(folder,f),encoding='utf-8-sig').read());wrong=[(k,a[k],b.get(k,'(없음)')) for k in sorted(a) if a[k]!=b.get(k)];more=[k for k in b if k not in a]
        print(f'{f}: 바뀐 번호 {len(wrong)}, 더한 것 {len(more)}');bad+=len(wrong)
        for k,x,y in wrong[:6]:print('   ',k[0],k[1],x[:30],'->',y[:30])
    print('번호가 모두 지난 판과 같음' if not bad else f'다른 번호 {bad}개');return 1 if bad else 0
sys.exit(main())
