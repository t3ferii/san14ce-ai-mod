// node tools/map_mock/battle_check.js <world.json> <전장 id> <결과.s14scn> <S14H_EDIT_TABLES 파일>: 게임 밖에서 적용한 이웃·소속·주인 표를 시안과 대조한다
const fs=require('fs'),a=require('./algo.js'),b=s=>new Uint8Array(Buffer.from(s,'base64')),[,,world,id,scn,tables]=process.argv;
const open=J=>({...J,t:b(J.t),rim:b(J.rim),e:b(J.e),a0:J.a0?new Uint16Array(b(J.a0).buffer):new Uint16Array(48400),nw:J.new,jp:b(J.jp||'')}),J=JSON.parse(fs.readFileSync(world,'utf8')),W=open(J);if(J.fl)W.fl=open(J.fl);if(J.eu)W.eu=open(J.eu);for(const k of a.LANDS)if(J[k])W[k]=open(J[k]);
const B=a.BATTLES.find(x=>x.id===id),R=a.enlarge(W,B,B.k),D=JSON.parse(fs.readFileSync(scn+'.json','utf8')).places,area=new Map(),base=new Map();
for(const l of fs.readFileSync(tables,'utf8').split('\n')){const[w,...r]=l.split(' '),q=r.indexOf(':');if(q<0||w!=='area'&&w!=='base')continue;const h=r.slice(0,q).map(Number),L=r.slice(q+1).map(Number).filter(Boolean);(w==='area'?area:base).set(h[0],{h,L})}
let bad=0;const say=m=>{if(++bad<=30)console.log(m)},same=(x,y)=>{const s=[...x].sort((p,q)=>p-q).join(),t=[...y].sort((p,q)=>p-q).join();return s===t};
if(area.size!==D.length)say(`지역 수 ${area.size}, 시안 ${D.length}`);
D.forEach((p,i)=>{const x=area.get(p.area);if(!x)return say('없는 지역 '+p.n);if(x.h[1]!==p.c)say(p.n+' 중심이 다름');const want=R.adj[i].map(j=>D[j].area);if(!same(x.L,want))say(`${p.n} 이웃: 지금 ${x.L.map(n=>(D.find(d=>d.area===n)||{n}).n)} / 시안 ${R.adj[i].map(j=>D[j].n)}`);if(x.h[2]!==p.home&&p.k!==17)say(`${p.n} 소속 ${x.h[2]} / ${p.home}`)});
const touch=new Map(),join=(x,y)=>{if(x!==y&&x&&y){touch.set(x,(touch.get(x)||new Set()).add(y));touch.set(y,(touch.get(y)||new Set()).add(x))}};
D.forEach((p,i)=>R.adj[i].forEach(j=>join(p.home,D[j].home)));const byNum=new Map(D.filter(p=>p.num).map(p=>[p.num,p])),nm=n=>(byNum.get(n)||{n}).n;
let most=0;for(const p of D.filter(p=>p.k===16)){const x=base.get(p.num);if(!x){say('없는 성 '+p.n);continue}if(x.h[1]!==p.force)say(`${p.n} 주인 ${x.h[1]} / ${p.force}`);const L=x.L.filter(n=>byNum.get(n)?.k!==17),w=[...(touch.get(p.num)||[])];most=Math.max(most,x.L.length);if(!same(L,w))say(`${p.n} 이웃 성: 지금 ${L.map(nm)} / 땅 ${w.map(nm)}`)}
for(const p of D.filter(p=>p.k===17))console.log('관문',p.n,'이웃',(base.get(p.num)||{L:[]}).L.map(nm).join(' '));
for(const[n]of base)if(!byNum.has(n))say('남은 거점 '+n);const corps={};for(const[n,x]of base){const k=x.h[2];(corps[k]=corps[k]||[]).push(nm(n)+(x.h[3]?'':'(태수 없음)'))}
{const slot=new Map(),mine=new Map();for(const p of D.filter(p=>p.k===16&&p.force&&p.force<46)){const k=p.force+' '+(p.corps||1),h=(base.get(p.num)||{h:[]}).h[2];if(!slot.has(k)&&!mine.has(h)){slot.set(k,h);mine.set(h,k)}else if(slot.get(k)!==h||mine.get(h)!==k)say(`${p.n} 군단이 다름: 시안 ${k}, 지금 자리 ${h}`)}}   // imjin1226-48
for(const k in corps)console.log('군단',k,corps[k].join(' '));console.log('성 이웃 최대',most,'다른 것',bad);process.exitCode=bad?1:0;
