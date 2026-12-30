// 확대전장이 그대로인지 지문으로 본다(imjin1226). algo.js·world.json을 고쳤을 때, 고치지 않은 전장이 달라지지 않았는지 확인한다
//   node tools/map_mock/preset_same.js <world.json> save <지문.txt>      고치기 전에 한 번
//   node tools/map_mock/preset_same.js <world.json> check <지문.txt> [바뀌어도 되는 전장 id,…]
const fs=require('fs'),path=require('path'),c=require('crypto'),a=require(process.env.MOCK_ROOT?path.join(process.env.MOCK_ROOT,'tools/map_mock/algo.js'):'./algo.js'),[,,worldFile,mode,file,may]=process.argv,b=s=>new Uint8Array(Buffer.from(s,'base64'));
if(!['save','check'].includes(mode)||!file){console.error('preset_same.js <world.json> save|check <지문.txt> [바뀌어도 되는 id,…]');process.exit(2)}
const J=JSON.parse(fs.readFileSync(worldFile,'utf8')),open=J=>({...J,t:b(J.t),rim:b(J.rim),e:b(J.e),a0:J.a0?new Uint16Array(b(J.a0).buffer):new Uint16Array(48400),nw:J.new,jp:b(J.jp||'')}),W=open(J);for(const k in J)if(J[k]&&typeof J[k].t==="string")W[k]=open(J[k]);
const now=new Map(a.BATTLES.filter(B=>B.id!=='free').map(B=>{const R=a.enlarge(W,B,B.k);return[B.id,c.createHash('md5').update(JSON.stringify([Array.from(R.T),Array.from(R.A),R.places.map(p=>[p.n,p.c,p.k]),Array.from(R.base),R.adj,R.force,R.edge.map(Number)])).digest('hex')]}));
if(mode==='save'){fs.writeFileSync(file,[...now].map(r=>r.join(' ')).join('\n')+'\n');console.log('지문 '+now.size+'개 적음')}
else{const old=new Map(fs.readFileSync(file,'utf8').trim().split(/\r?\n/).map(l=>l.split(' '))),ok=new Set((may||'').split(',')),d=[...now].filter(([k,v])=>old.has(k)&&old.get(k)!==v).map(r=>r[0]),gone=[...old.keys()].filter(k=>!now.has(k)),bad=[...d.filter(k=>!ok.has(k)),...gone];
  console.log(`같음 ${now.size-d.length} | 바뀜 ${d.join(' ')||'없음'} | 뜻하지 않게 바뀌거나 사라짐 ${bad.join(' ')||'없음'}`);process.exitCode=bad.length?1:0}
