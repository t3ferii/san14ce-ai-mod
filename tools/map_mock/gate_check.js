// 관문의 양쪽이 모두 뚫려 있는지 본다(chuhan1229, 사용자 2026-12-29 「소관은 위치가 왜저래? 동쪽으로 막히면 관문이 무슨 의미가 있어」).
//   node tools/map_mock/gate_check.js <world.json> <id|all>
// 막힌 관문 = 관문 자리를 막고 걸었을 때, 두 쪽이 저마다 LAND칸 넘는 땅에 닿지 못하는 관문
// 끊은 이웃(trimLinks)의 경계가 산이 되면서 생긴다. 고치기: BATTLES의 touch에 [관문,막힌 쪽 거점]을 적는다
const a=require('./algo.js'),{S,NB,hexDist}=a,LAND=200,WALK=t=>t>=1&&t<=13||t>=15&&t<=17;
function shutGates(R){const out=[],near=(c,r)=>{const L=new Map([[c,0]]),q=[c];for(let i=0;i<q.length;i++)for(let j=0;j<6;j++){const n=NB[q[i]*6+j],d=L.get(q[i])+1;if(n>=0&&d<=r&&!L.has(n)){L.set(n,d);q.push(n)}}return L};
  for(const g of R.places)if(g.k===17){const ring=near(g.c,2),used=new Set();let sides=0;
    const fill=(n,ok)=>{const q=[n],own=new Set(q);for(let i=0;i<q.length;i++)for(let j=0;j<6;j++){const m=NB[q[i]*6+j];if(m>=0&&!own.has(m)&&WALK(R.T[m])&&ok(m)){own.add(m);q.push(m)}}return own};
    for(const[n,d]of ring){if(d!==2||used.has(n)||!WALK(R.T[n]))continue;for(const h of fill(n,m=>ring.get(m)===2))used.add(h);if(fill(n,m=>!(ring.get(m)<2)).size>=LAND)sides++}   // 둘레의 이어진 칸 묶음 하나 = 관문의 한쪽
    if(sides<2)out.push(g.n)}
  return out}
module.exports=shutGates;
if(require.main===module){const fs=require('fs'),[,,file,id]=process.argv,b=s=>new Uint8Array(Buffer.from(s,'base64')),J=JSON.parse(fs.readFileSync(file,'utf8')),open=J=>({...J,t:b(J.t),rim:b(J.rim),e:b(J.e),a0:J.a0?new Uint16Array(b(J.a0).buffer):new Uint16Array(48400),nw:J.new,jp:b(J.jp||'')}),W=open(J);for(const k in J)if(J[k]&&typeof J[k].t==='string')W[k]=open(J[k]);
  let bad=0;for(const B of a.BATTLES)if(id==='all'?B.id!=='free':B.id===id){const L=shutGates(a.enlarge(W,B,B.k));bad+=L.length;console.log(`${B.id} 한쪽이 막힌 관문 ${L.length} ${L.join(' ')}`)}process.exitCode=bad?1:0}
