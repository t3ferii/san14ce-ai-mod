// 이웃 성끼리의 방향이 실제와 대략 맞는지 본다(preset1227-0, 사용자 2026-12-27 「너무 고증대로 위치를 고집할 필요는 없어 하지만 성 사이의 대략적인 방향은 맞아야해」)
//   node tools/map_mock/direction_check.js <world.json> <전장 id …>
// 경위도는 real_places.json(새 땅의 중국·요동 전장), places.txt, europe.txt, gazetteer.txt에서 읽는다. 성마다 가까운 세 성을 골라 실제 방향과 칸의 방향이 60도 넘게 다르면 알린다.
// 실제로 0.12도(약 12km) 안에 붙은 두 성은 방향을 따지지 않는다. 자리가 전하지 않는 부족 이름은 LOOSE. 어긋난 쌍이 성 수의 1/12을 넘거나 90도 넘게 틀린 쌍이 있으면 실패
const fs=require('fs'),path=require('path'),a=require('./algo.js'),S=220,H=__dirname,[,,file,...ids]=process.argv,b=s=>new Uint8Array(Buffer.from(s,'base64')),J=JSON.parse(fs.readFileSync(file,'utf8')),open=J=>({...J,t:b(J.t),rim:b(J.rim),e:b(J.e),a0:J.a0?new Uint16Array(b(J.a0).buffer):new Uint16Array(48400),nw:J.new,jp:b(J.jp||'')}),W=open(J);
for(const k of['fl','eu',...a.LANDS])if(J[k])W[k]=open(J[k]);
const LOOSE=new Set('마가부 우가부 구가부 저가부 소리부 미가부 궐기부 자몽 요락 송막 갈사 개마 해라 빈도 서개마 상은태 무차 탁리 오주 적산 임황 경주 평강 숙신 읍루 동부여'.split(' ')),read=f=>fs.readFileSync(path.join(H,f),'utf8').split(/\r?\n/),real=JSON.parse(fs.readFileSync(path.join(H,'real_places.json'),'utf8'));
const GAZ=new Map(),put=(k,n,x,y)=>{n=n.replace('!','');if(!GAZ.has(k+n)&&x>-30&&y>0)GAZ.set(k+n,[+x,+y])};
for(const l of read('europe.txt')){const v=l.split(',');if(v.length>4&&!/강|산/.test(v[3]))put('europe:',v[0],v[1],v[2])}
for(const l of read('gazetteer.txt'))if(l[0]!=='#'&&l.includes(':')){const i=l.indexOf(':');for(const p of l.slice(i+1).split('/')){const v=p.trim().split(' ');if(v.length>2)put(l.slice(0,i+1),v[0],v[1],v[2])}}
for(const l of read('places.txt')){const v=l.split(',');if(l[0]!=='#'&&v.length>3)put(v[0]+':',v[1].split('=')[0],v[2],v[3])}
put('samguk:','탐라',126.55,33.4);put('imjin2:','수암',123.28,40.28);   // 이름을 바꾼 성(mapfix1229-3)
const FROM={chuhan:['chuhan','han','hanv'],america:['america'],hannibal:['hannibal'],europe:['europe'],imjin:['imjin','samguk'],imjin2:['imjin','imjin2','samguk'],goguryeo:['goguryeo','liao','samguk','han'],samguk:['samguk','3','0','7','liao','han'],liao238:['liao','han','3','7','0'],liao246:['liao','han','3','7','0','samguk']};let wrong=0;
// real_tables.py에서 고친 자리(at)가 real_places.json보다 먼저다
const TAB=fs.readFileSync(path.join(H,'real_tables.py'),'utf8'),cut=[...TAB.matchAll(/^ '([a-z0-9]+)': dict\(|^T\['([a-z0-9]+)'\] *=/gm)].map(m=>[m[1]||m[2],m.index]),fixed=id=>{const m=new Map();if(id==='qishan'||id==='wuzhang'){cut.unshift([id,TAB.indexOf('SHU = ')]);}cut.forEach(([k,i],z)=>{if(k!==id)return;const t=TAB.slice(i,cut[z+1]&&cut[z+1][1]>i?cut[z+1][1]:undefined),j=t.indexOf('at={');if(j<0)return;for(const v of t.slice(j,t.indexOf('}',j)).matchAll(/'([^']+)': \(([\d.]+), ([\d.]+)\)/g))m.set(v[1],[+v[2],+v[3]])});return m};
for(const id of ids.length?ids:a.BATTLES.map(b=>b.id).filter(i=>i!=='free')){const B=a.BATTLES.find(b=>b.id===id),P=a.enlarge(W,B,B.k).places.filter(p=>p.k===16),R=new Map((real[id]||[]).filter(r=>r[8]).map(r=>[r[0],[r[7],r[8]]])),AT=fixed(id),none=[];
  const L=P.map(p=>{let g=AT.get(p.n)||R.get(p.n);for(const k of FROM[id]||['han','3','0'])g=g||GAZ.get(k+':'+p.n);if(!g)none.push(p.n);return{n:p.n,x:(p.c%S)*.866,y:(p.c/S|0)-(p.c%S&1?.5:0),g}}).filter(p=>p.g&&!LOOSE.has(p.n)),bad=[];let pair=0;
  for(const p of L)for(const q of L.filter(q=>q!==p).map(q=>[Math.hypot(q.x-p.x,q.y-p.y),q]).sort((u,v)=>u[0]-v[0]).slice(0,3).map(v=>v[1])){if(L.indexOf(q)<L.indexOf(p)&&L.filter(r=>r!==q).map(r=>[Math.hypot(q.x-r.x,q.y-r.y),r]).sort((u,v)=>u[0]-v[0]).slice(0,3).some(v=>v[1]===p))continue;
    const c=Math.cos(p.g[1]*Math.PI/180),dx=(q.g[0]-p.g[0])*c,dy=p.g[1]-q.g[1];if(Math.hypot(dx,dy)<.12)continue;pair++;let d=Math.abs(Math.atan2(dy,dx)-Math.atan2(q.y-p.y,q.x-p.x))*180/Math.PI;d=Math.min(d,360-d);if(d>60)bad.push([Math.round(d),p.n+'-'+q.n])}
  bad.sort((u,v)=>v[0]-u[0]);const ng=bad.length>P.length/12||bad.some(b=>b[0]>90);if(ng)wrong++;
  console.log(`${ng?'✘':'·'} ${id} 이웃 ${pair}쌍 가운데 60도 넘게 틀린 쌍 ${bad.length}: ${bad.slice(0,14).map(b=>b[1]+' '+b[0]+'도').join(' | ')||'없음'}${none.length?' | 경위도 모름 '+none.join(' '):''}`)}
process.exitCode=wrong?1:0;
