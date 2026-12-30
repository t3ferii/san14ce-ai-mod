// 갇히는 자리(한 곳만 뺏겨도 저절로 넘어가는 거점)를 없애는 late 값을 찾는다(imjin1226-40)
//   node tools/map_mock/late_fit.js <world.json> <전장 id> [초]
// 갇히는 곳의 성과 뺏긴 곳 둘레 14곳의 늦기를 하나씩 4·8·2로 바꿔 본다. 줄어들고 배치 규칙이 그대로면 남긴다. 나온 값은 algo.js의 late에 손으로 적는다
// 작은 섬과 포구의 바다를 줄이는 답이면 쓰지 않는다(imjin1226-27)
const fs=require('fs'),a=require('./algo.js'),[,,worldFile,id,sec]=process.argv,b=s=>new Uint8Array(Buffer.from(s,'base64')),J=JSON.parse(fs.readFileSync(worldFile,'utf8')),open=J=>({...J,t:b(J.t),rim:b(J.rim),e:b(J.e),a0:J.a0?new Uint16Array(b(J.a0).buffer):new Uint16Array(48400),nw:J.new,jp:b(J.jp||'')}),W=open(J);
for(const k of['fl','eu',...a.LANDS])if(J[k])W[k]=open(J[k]);
const B=a.BATTLES.find(x=>x.id===id),end=Date.now()+1000*(+sec||120);if(!B)throw new Error('algo.js에 없는 전장 '+id);
const run=late=>{try{const R=a.enlarge(W,{...B,late:{...B.late,...late}},B.k),n=R.places.map(p=>p.n);return{R,n,P:a.pockets(R),bad:a.lawCheck(R).bad.length}}catch(e){return null}},say=r=>r.P.map(([x,g])=>r.n[x]+'→'+g.map(i=>r.n[i]).join('·')).join(' | ')||'0';
let best={},now=run({});if(!now)throw new Error('배치가 서지 않는다');console.log('처음',say(now));
const near=r=>{const c=new Set(r.P.flatMap(([x,g])=>[x,...g])),d=new Map();for(const i of c)r.R.places.forEach((p,j)=>d.set(j,Math.min(d.get(j)??999,a.hexDist(p.c,r.R.places[i].c))));return[...d].sort((p,q)=>p[1]-q[1]).slice(0,28).map(([j])=>r.n[j])};
for(let more=true;more&&now.P.length;){more=false;for(const v of[4,8,2]){for(const n of near(now)){if(Date.now()>end)break;if(n in best)continue;const r=run({...best,[n]:v});if(r&&r.P.length<now.P.length&&r.bad<=now.bad){best[n]=v;now=r;more=true;console.log(JSON.stringify(best),'→',say(r));break}}if(more||Date.now()>end)break}}
console.log(now.P.length?'못 없앤 것 '+now.P.length:'갇히는 자리 0','late:',JSON.stringify({...B.late,...best}));process.exitCode=now.P.length?1:0;
