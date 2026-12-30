// 전장의 포위점령 점검(imjin1226-27~30). 도우미의 계산(encircle_audit.cpp → src/encircle_core.h)을 그대로 부른다
//   node tools/map_mock/encircle_check.js <world.json> <전장 id | all> [그림용.json]
// 보는 것: ① 땅 모양: 한 곳만 뺏겨도 갇히는 자리(원작 1건 → 우리는 0건) ② 두 곳(원작 7건) ③ 시작할 때의 주인으로 한 곳을 뺏겨 한꺼번에 넘어가는 수(원작은 많아야 5) ④ 예외 지역이 지도 테두리에서 안으로 새는 곳
// 시작할 때의 주인은 preset.py가 만든 build/development/presets/<id>/<id>.s14scn.json에서 읽는다. 없으면 ③은 「안 잼」
const fs=require('fs'),path=require('path'),{execFileSync}=require('child_process'),ROOT=process.env.MOCK_ROOT||path.join(__dirname,'../..'),a=require(path.join(ROOT,'tools/map_mock/algo.js')),D=path.join(ROOT,'build/development/encircle/'),EXE=process.env.ENCIRCLE_EXE||D+'encircle_audit.exe',[,,worldFile,want,outFile]=process.argv;
if(!worldFile||!want){console.error('encircle_check.js <world.json> <전장 id | all> [그림용.json]');process.exit(2)}
if(!fs.existsSync(EXE)){console.error('먼저 만든다: powershell -File tools/map_mock/encircle_build.ps1');process.exit(2)}
fs.mkdirSync(D,{recursive:true});
const b=s=>new Uint8Array(Buffer.from(s,'base64')),J=JSON.parse(fs.readFileSync(worldFile,'utf8')),open=J=>({...J,t:b(J.t),rim:b(J.rim),e:b(J.e),a0:J.a0?new Uint16Array(b(J.a0).buffer):new Uint16Array(48400),nw:J.new,jp:b(J.jp||'')}),W=open(J);for(const k of ['fl','eu',...a.LANDS])if(J[k])W[k]=open(J[k]);
const S=220,far=new Int32Array(S*S).fill(-1),z=[];for(let h=0;h<S*S;h++){const x=h%S,y=h/S|0;if(!x||!y||x===S-1||y===S-1){far[h]=0;z.push(h)}}for(let i=0;i<z.length;i++)for(let j=0;j<6;j++){const u=a.NB[z[i]*6+j];if(u>=0&&far[u]<0){far[u]=far[z[i]]+1;z.push(u)}}
function solve(id,rows){const f=D+id+'.txt';fs.writeFileSync(f,rows.map(r=>[r.i,r.e?1:0,r.o,r.k,r.adj.length,...r.adj].join(' ')).join('\n')+'\n');
  return execFileSync(EXE,[f],{encoding:'utf8',maxBuffer:1e9}).trim().split(/\r?\n/).filter(Boolean).map(l=>{const[c,p,,x,y,...g]=l.split(' ');return{c,p:+p,a:+x-1,b:+y-1,g:g.map(q=>+q-1)}})}
const PEOPLE=require(path.join(ROOT,'tools/map_mock/battle_people.js')),NOB=id=>new Set((PEOPLE[id]||{}).nobody||[]);   // nobody는 작업 줄(areaneutral)로 비워지므로 목록에는 옛 주인이 남아 있다
let worst=0;for(const B of a.BATTLES.filter(x=>want==='all'?x.id!=='free':x.id===want)){let R;try{R=a.enlarge(W,B,B.k)}catch(e){console.log(B.id+': 못 잼 '+String(e.message).slice(0,160));worst=1;continue}
  const n=R.places.map(p=>p.n),file=path.join(ROOT,`build/development/presets/${B.id}/${B.id}.s14scn.json`),own=fs.existsSync(file)?new Map(JSON.parse(fs.readFileSync(file,'utf8')).places.map(p=>[p.n,NOB(B.id).has(p.n)?0:p.force||0])):null,known=own&&n.every(x=>own.has(x));
  const out=solve(B.id,R.places.map((p,i)=>({i:i+1,e:R.edge[i],o:known?own.get(p.n):1,k:p.k,adj:R.adj[i].map(x=>x+1)}))),one=out.filter(f=>f.c==='s'&&f.b<0),two=out.filter(f=>f.c==='s'&&f.b>=0),now=out.filter(f=>f.c==='n'&&f.b<0),say=f=>n[f.a]+'→'+f.g.map(i=>n[i]).join('·');
  const same=JSON.stringify(a.pockets(R).map(([x,g])=>x+':'+g).sort())===JSON.stringify(one.map(f=>f.a+':'+f.g).sort()),md=n.map(()=>999);R.A.forEach((r,h)=>{if(r>=0)md[r]=Math.min(md[r],far[h])});
  const deep=n.map((x,i)=>[x,md[i],i]).filter(q=>R.edge[q[2]]&&q[1]>=40&&!(B.exit||[]).includes(q[0])).sort((p,q)=>q[1]-p[1]),rim=n.filter((x,i)=>!R.edge[i]&&md[i]<=3),SET=PEOPLE[B.id]||{},pact=(p,q)=>Object.entries(SET.bond||{}).some(([k,v])=>{const[x,y]=k.split(' ').map(m=>SET.forces[m]);return Array.isArray(v)&&(x===p&&y===q||x===q&&y===p)}),big=now.filter(f=>f.g.filter(i=>!pact(f.p,own.get(n[i]))).length>6&&!pact(f.p,own.get(n[f.a])));   // 동맹인 세력의 땅은 넘어가지 않는다
  console.log(`■ ${B.id}: 한 곳 ${one.length} | 두 곳 ${two.length} | 시작 때 ${known?`${now.length}건, 가장 많이 ${Math.max(0,...now.map(f=>f.g.length))}곳`:'안 잼(파일 없음)'} | 예외 ${R.edge.filter(Boolean).length}/${n.length} | 이웃 한 곳뿐 ${n.filter((x,i)=>!R.edge[i]&&R.adj[i].length===1).length} | pockets와 ${same?'같음':'다름!'}`);
  if(one.length)console.log('  한 곳: '+one.map(say).join(' | '));if(big.length)console.log('  시작 때 6곳 넘게: '+big.map(f=>`세력${f.p} `+n[f.a]+'→'+f.g.length+'곳').join(' | '));if(deep.length)console.log('  안쪽 예외(지도 끝에서 40칸 넘게): '+deep.map(q=>q[0]+q[1]).join(' '));if(rim.length)console.log('  테두리인데 예외 아님: '+rim.join(' '));
  if(one.length||big.length||!same)worst=1;
  if(outFile&&want!=='all')fs.writeFileSync(outFile,JSON.stringify({A:Array.from(R.A),T:Array.from(R.T),edge:R.edge.map(Number),open:n.map(x=>(B.exit||[]).includes(x)?1:0),c:R.places.map(p=>p.c),k:R.places.map(p=>p.k),n}))}
process.exitCode=worst;
