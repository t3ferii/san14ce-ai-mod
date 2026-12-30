// 확대전장의 진군로를 뽑는다(imjin1226-14, 사용자 2026-12-26 「몇퍼센트 확률로 어디로 가는지 … 지형무시하고 마구잡이로 퍼져나간다거나 하면 곤란하니까」).
// node tools/map_mock/march_ways.js <전장 id> [결과.json]   preset.py가 끝난 뒤 저장소 맨 위에서 돌린다. 셈은 march_page.cpp(= src/march_relay.h).
const fs=require('fs'),path=require('path'),{spawnSync}=require('child_process');
// 시안만 있을 때(엔진 전): PLAN=<places·A·T·adj·force가 든 시안 json>. 그때는 이웃 성을 맞닿은 땅으로 정한다
const id=process.argv[2],dir=path.join('build/development/presets',id),out=process.argv[3]||path.join(dir,'ways.json'),PLAN=process.env.PLAN&&JSON.parse(fs.readFileSync(process.env.PLAN,'utf8'));
let P,area=[],base=new Map(),T,A;
if(PLAN){T=typeof PLAN.T==='string'?Buffer.from(PLAN.T,'base64'):PLAN.T;A=PLAN.A;const F=JSON.parse(fs.readFileSync(path.join(dir,id+'.s14scn.json'),'utf8')).forces,no=n=>+(Object.keys(F).find(k=>F[k]===n)||TRIBES()[n]||0);
  P=PLAN.places.map((p,i)=>({n:p.n,k:p.k,c:p.c,area:i+1,num:i+1,home:PLAN.base[i]+1,force:no(PLAN.force[i])}));
  P.forEach((p,i)=>area.push([i+1,p.c,Object.assign(Array(8).fill(0),PLAN.adj[i].map(n=>n+1))]));
  const at=new Map(),put=(a,b)=>{if(a!==b){at.set(a,(at.get(a)||new Set()).add(b));at.set(b,(at.get(b)||new Set()).add(a))}};
  PLAN.adj.forEach((l,i)=>l.forEach(j=>{const a=P[i],b=P[j],x=a.k===17?a.num:a.home,y=b.k===17?b.num:b.home;put(x,y);if(a.k===17)put(a.num,b.home);if(b.k===17)put(b.num,a.home);put(a.home,b.home)}));
  for(const p of P)if(p.k===16||p.k===17)base.set(p.num,[...at.get(p.num)||[]])}
else{const J=JSON.parse(fs.readFileSync(path.join(dir,id+'.s14scn.json'),'utf8')),plan=JSON.parse(fs.readFileSync(path.join(dir,'plan.json'),'utf8'));P=J.places;T=plan.T;A=plan.A;
  for(const l of fs.readFileSync(path.join(dir,'tables.txt'),'utf8').split('\n')){const m=l.match(/^(area|base) (.*) : (.*)$/);if(!m)continue;const a=m[2].split(' ').map(Number),b=m[3].split(' ').map(Number);if(m[1]==='area')area.push([a[0],a[1],b]);else base.set(a[0],b.filter(Boolean))}}
function TRIBES(){const t=require('./battle_people.js')[id].tribes||[];return Object.fromEntries(t.map(r=>[r[2],r[1]]))}
const who=new Map(P.map(p=>[p.area,p]));
const lord=a=>who.get(a)?.force||0,forces=[...new Set(P.map(p=>p.force))].filter(Boolean),ally=new Set();   // 동맹 달이 있는 짝만 적이 아니다
for(const l of fs.readFileSync(path.join(dir,id+'.s14scn'),'utf8').split('\n')){const m=l.match(/^diplo (\d+) (\d+) (\d+)/);if(m&&(+m[2]>>8)===1&&+m[3]>0){ally.add(m[1]+','+(+m[2]&255));ally.add((+m[2]&255)+','+m[1])}}
const foe=(a,b)=>a!==b&&!ally.has(a+','+b),foes=[];forces.forEach((a,i)=>forces.slice(i+1).forEach(b=>{if(foe(a,b))foes.push([a,b])}));
const at=new Map(P.filter(p=>p.k===16||p.k===17).map(p=>[p.num,p])),STRONG=new Set((process.env.STRONG||'').split(',').filter(Boolean).map(Number)),rows=[];
for(const [b,to] of base){const s=at.get(b);if(!s||s.k!==16)continue;for(const g of to){const t=at.get(g);if(!t)continue;const war=s.force&&(!t.force||foe(s.force,t.force)),mine=P.filter(p=>p.home===g||p.area===t.area).map(p=>p.area);
  rows.push([s.area,t.area,war?s.force:0,war?t.force:0,STRONG.has(s.force)?1:0,mine.length,...mine].join(' '))}}
const h=[];for(let c=0;c<48400;c++)h.push(T[c]+' '+(P[A[c]]?.area||0));
fs.writeFileSync(out+'.txt',[...h,area.length,...area.map(([a,c,l])=>[a,c,lord(a),...l].join(' ')),foes.length,...foes.map(f=>f.join(' ')),rows.length,...rows].join('\n')+'\n');
const V='C:/Program Files/Microsoft Visual Studio/18/Community/VC/Tools/MSVC/14.51.36231',K='C:/Program Files (x86)/Windows Kits/10',N='10.0.26100.0',exe=path.join(dir,'march_page.exe'),src=path.join(__dirname,'march_page.cpp');
const old=f=>fs.existsSync(f)?fs.statSync(f).mtimeMs:0;
if(old(exe)<Math.max(old(src),old(path.join(__dirname,'../../src/march_relay.h')))){const c=spawnSync(`${V}/bin/Hostx64/x64/cl.exe`,['/nologo','/W4','/WX','/utf-8','/O2','/MT','/std:c++17','/EHsc','/D_CRT_SECURE_NO_WARNINGS',src,`/Fo${dir}/`,`/Fe${exe}`],{encoding:'utf8',env:{...process.env,INCLUDE:`${V}/include;${K}/Include/${N}/ucrt;${K}/Include/${N}/shared;${K}/Include/${N}/um`,LIB:`${V}/lib/x64;${K}/Lib/${N}/ucrt/x64;${K}/Lib/${N}/um/x64`}});if(c.status){console.log(c.stdout,c.stderr);process.exit(1)}}
const r=spawnSync(exe,[out+'.txt',process.env.TRIALS||'40'],{encoding:'utf8',maxBuffer:1<<29});if(r.status){console.log('진군로 셈 실패',r.status,r.stderr);process.exit(1)}
fs.writeFileSync(out,r.stdout);const W=JSON.parse(r.stdout),n=a=>who.get(a)?.n||a;
let odd=0;const say=[];for(const p of W){const best=Math.min(...p.ways.filter(w=>w.cost).map(w=>w.cost),p.least||1e9),head=`${n(p.from)}→${n(p.to)}${p.who?' (전쟁)':''}`;
  if(!p.ways.length){say.push([9,`${head}: 진군로 없음 (걷는 비용 ${p.least})`]);odd++;continue}
  for(const w of p.ways){const r=w.cost/best;if(w.m<.04)continue;if(!w.cost||r>1.6)say.push([w.cost?r:8,`${head}: ${Math.round(w.m*100)}% ${w.cost?`${r.toFixed(1)}배 돌아감`:'못 가는 길'} ${w.w.map(n).join('>')}${w.sea>.4?' [바다 '+Math.round(w.sea*100)+'%]':''}`]),odd++}}
say.sort((a,b)=>b[0]-a[0]);const sum=[0,0,0];for(const p of W)for(const w of p.ways)if(w.cost){sum[0]+=w.m;sum[1]+=w.m*w.cost/p.least;if(w.cost>2.5*p.least)sum[2]+=w.m}
console.log(`평균 돌아감 ${(sum[1]/sum[0]).toFixed(2)}배(원작 1.60), 2.5배 넘는 몫 ${(sum[2]/sum[0]*100).toFixed(1)}%(원작 6%)`);console.log(`짝 ${W.length} 길 ${W.reduce((s,p)=>s+p.ways.length,0)} 살펴볼 길 ${odd}`);say.slice(0,+process.env.N||60).forEach(s=>console.log('  '+s[1]));
