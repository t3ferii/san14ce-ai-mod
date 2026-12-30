// node tools/map_mock/battle_ops.js <world.json> <base.json> <전장 id> <땅.sheet> <결과.s14scn>
// 배율맵 시안(algo.js)을 시나리오 편집기의 보통 편집 작업으로 옮긴다(map1223-61). 땅 모양(terraincell·terraincorner)은 battle_ground가 뒤에 붙인다.
// 번호: 성은 원작 도시 번호 46개를 큰 성·전선의 성부터 쓰고 모자란 것만 127부터 내려온다. 관문은 62부터. 지역은 원작 번호만 쓴다(344~499는 유저 몫).
const fs=require('fs'),path=require('path'),a=require('./algo.js'),{N,S,NB,hexDist}=a,[,,worldFile,baseFile,id,sheetFile,outFile]=process.argv;
const b64=s=>new Uint8Array(Buffer.from(s,'base64')),J=JSON.parse(fs.readFileSync(worldFile,'utf8')),open=J=>({...J,t:b64(J.t),rim:b64(J.rim),e:b64(J.e),a0:J.a0?new Uint16Array(b64(J.a0).buffer):new Uint16Array(48400),nw:J.new,jp:b64(J.jp||'')}),W=open(J);if(J.fl)W.fl=open(J.fl);if(J.eu)W.eu=open(J.eu);for(const k of a.LANDS)if(J[k])W[k]=open(J[k]);
const Z=JSON.parse(fs.readFileSync(baseFile,'utf8'));if(!require('./battle_people.js')[id])throw new Error('battle_people.js에 '+id+' 정의가 없음');
const SET=require('./battle_people.js')[id],B=a.BATTLES.find(b=>b.id===id),R=a.enlarge(W,B,B.k);if(Z.scenario!==SET.base)throw new Error(`바탕이 다름 ${Z.scenario} / ${SET.base}`);
const sheet=fs.readFileSync(sheetFile);
const T=Uint8Array.from({length:N},(_,h)=>sheet[h*9]),off=h=>((h/S|0)-W.Y0)*W.W+h%S-W.X0,T0=Uint8Array.from({length:N},(_,h)=>W.t[off(h)]),A0=W.a0;
const TOWN=15,CITY=16,GATE=17,PORT=18,P=R.places.map(p=>({...p})),ops=[],op=(w,x,y=0,z=0)=>ops.push(`${w} ${x} ${y} ${z}`),fail=m=>{throw new Error(m)};
{const L=P.filter(p=>p.isle),free=new Set(L),pair=[];for(const[n,[x,y]]of Object.entries(SET.isles||{}))for(const p of L){const d=hexDist(p.c,y*S+x);if(d<=8)pair.push([d,n,p])}const got=new Set();for(const[,n,p]of pair.sort((a,b)=>a[0]-b[0]))if(!got.has(n)&&free.delete(p)){got.add(n);p.n=n}
  for(const n in SET.isles)if(!got.has(n))console.log('자리를 못 찾은 나루 이름',n);if(SET.isles&&free.size)console.log('이름 없는 나루',[...free].map(p=>`${p.n} [${p.c%S},${p.c/S|0}]`).join(' '))}
if(a.lawOn(B)){const C=a.lawCheck(R);console.log('배치',C.line);if(C.bad.length)fail('성 배치 규칙: '+C.bad.join(' / '))}
const shut=t=>t>=19&&t<=23,ground=t=>t>=1&&t<=11,wet=t=>t===12||t===13||t===14||t===21||t===24,area0=i=>Z.area[i],centre0=i=>area0(i).center_cell;
const cityArea=n=>{for(let i=1;i<=343;i++)if(area0(i).base===n&&T0[centre0(i)]===CITY)return i;return 0};
// ── 번호 ──
const own=P.map(p=>p.k===CITY&&p.o&&T0[centre0(p.o)]===CITY&&area0(p.o).base<47?area0(p.o).base:0),num=own.slice(),areaOf=P.map(p=>p.o||0),used=new Set(areaOf.filter(Boolean));
// 황제(5003 헌제)는 원작 도시 번호를 따라다닌다: emperor = {city 황제가 있는 성, sur, given, born(화면 연도), bio}. 안쪽 234년 4월부터 달마다 (안쪽 나이 - 52)*3+50 %로 원작이 붕어 사건을 연다(429290; 36살부터)
const EMP=Z.people.find(p=>p.id===5003);if(SET.emperor){const i=P.findIndex(p=>p.n===SET.emperor.city&&p.k===CITY);if(i<0||!EMP.base)fail('황제의 성이 없음 '+SET.emperor.city);num.forEach((n,j)=>{if(n===EMP.base)num[j]=0});num[i]=EMP.base}
// 이민족(map1224-17): tribes = [{force 46 오환·47 선비·48 강·49 산월·50 남만, city, word 국호, letter 깃발, lord [성,이름,열전], troops, rule {1 상한,2 회복 비율,3 최소,4 최대,5 출진 확률,6 반응 거리}}]. 성은 원작 번호와 자기 지역을 지니고 자리만 옮긴다. 딸린 마을은 이웃 성이 맡는다(원작 이민족은 지역 하나뿐)
const TRIBES=(SET.tribes||[]).map(r=>{const i=P.findIndex(p=>p.n===r.city&&p.k===CITY);if(i<0)fail('이민족의 성이 없음 '+r.city);num[i]=r.force+1;return{...r,i}}),tribal=new Set(TRIBES.map(r=>r.i));
for(const r of TRIBES){const kin=new Set([r.i]);let left=P.map((p,j)=>j).filter(j=>j!==r.i&&P[j].k!==CITY&&R.base[j]===r.i);while(left.length){const got=left.map(j=>[j,R.adj[j].map(n=>R.base[n]).find(b=>b!==r.i&&!tribal.has(b))]).filter(x=>x[1]!==undefined);if(!got.length){   // 이민족의 성 뒤에 갇힌 마을: 빈 땅(nobody)으로 적었을 때만 가까운 성에 딸린다
    for(const j of left){if(!(SET.nobody||[]).includes(P[j].n))fail('이민족 땅의 마을을 넘길 이웃이 없음 '+r.city+' '+P[j].n);got.push([j,P.map((p,c)=>c).filter(c=>P[c].k===CITY&&!tribal.has(c)).sort((x,y)=>hexDist(P[x].c,P[j].c)-hexDist(P[y].c,P[j].c))[0]])}}for(const[j,b]of got)R.base[j]=b;left=left.filter(j=>R.base[j]===r.i)}}
// 군주의 자리는 그 군주가 원작에서 살던 도시의 번호를 쓴다(성이 하나뿐인 세력은 다른 번호로 옮길 수 없다)
for(const[f,c]of Object.entries(SET.seat)){const i=P.findIndex(p=>p.n===c&&p.k===CITY),r=Z.people.find(p=>p.status===1&&p.force===SET.forces[f]);if(i>=0&&r&&!num[i]&&!num.includes(r.base)&&r.base<=46)num[i]=r.base}
// 교역국마다 여행 날수를 재는 성의 번호가 정해져 있다: 그 번호를 교역 이점이 있는 지방의 성에 준다(battle_provinces.js EXIT). 원작의 그 도시가 이 전장에 있거나 군주·황제가 쓰면 그대로 둔다
{ const PV=JSON.parse(fs.readFileSync(path.join(path.dirname(outFile),'plan.json'),'utf8')).provinces||[];
  for(const t of require('./battle_provinces.js').trades(id)){const L=(PV.find(r=>r.name===t.name)||{cities:[]}).cities,at=f=>P.findIndex((p,i)=>p.k===CITY&&L.includes(p.n)&&f(i)),spare=at(i=>!num[i]),free=spare>=0?spare:at(i=>(SET.empty||[]).includes(P[i].n)&&!tribal.has(i)&&!(EMP&&num[i]===EMP.base));   // 모두 번호가 있으면 시작할 때 빈 성의 번호를 바꾼다
    if(!num.includes(t.exit)&&free>=0)num[free]=t.exit;const i=num.indexOf(t.exit);console.log('교역',['','천축','귀상','안식','대진'][t.nation],t.name,'출구',i<0?'-':P[i].n,i>=0&&L.includes(P[i].n)?'':'(지방 밖)')}}
{ const left=[];for(let n=1;n<=46;n++)if(!num.includes(n))left.push(n);
  const back=i=>[R.map[0].from(P[i].c%S),R.map[1].from(P[i].c/S|0)],rank=i=>((SET.rise||[]).some(r=>r.city===P[i].n)||Object.values(SET.corps||{}).flat().some(c=>c[1]===P[i].n)?100:0)+(P[i].s||0)*10+(P[i].o?1:0),want=P.map((p,i)=>i).filter(i=>P[i].k===CITY&&!num[i]).sort((x,y)=>rank(y)-rank(x)||x-y).slice(0,left.length),pairs=[];
  for(const i of want)for(const n of left){const c=centre0(cityArea(n)),q=back(i);pairs.push([Math.hypot(c%S-q[0],(c/S|0)-q[1]),i,n])}
  pairs.sort((x,y)=>x[0]-y[0]||x[1]-y[1]);const got=new Set();for(const[,i,n]of pairs)if(!num[i]&&!got.has(n)){num[i]=n;got.add(n)}
  let next=127;P.forEach((p,i)=>{if(p.k===CITY&&!num[i])num[i]=next--});let gate=62;P.forEach((p,i)=>{if(p.k===GATE)num[i]=gate++});if(gate>next+1)fail('거점 번호가 모자람')}
const portsKept=Z.trade.filter(Boolean),tribe=new Set([47,48,49,50,51].map(cityArea));
{ const kind0=i=>T0[centre0(i)],free=k=>{let c=0;for(let i=1;i<=343;i++)if(!used.has(i)&&!tribe.has(i)&&(k===0||kind0(i)===k)&&(k===PORT||!portsKept.includes(i))){c=i;break}return c};
  for(const r of TRIBES){used.delete(areaOf[r.i]);areaOf[r.i]=cityArea(num[r.i]);used.add(areaOf[r.i])}
  P.forEach((p,i)=>{if(p.k===PORT&&!areaOf[i]){const t=portsKept.find(x=>!used.has(x));areaOf[i]=t||free(PORT)||free(TOWN)||free(0);used.add(areaOf[i])}});
  P.forEach((p,i)=>{if(p.k===CITY&&!areaOf[i]){const q=num[i]<=46?cityArea(num[i]):0;areaOf[i]=q&&!used.has(q)?q:free(CITY)||free(TOWN)||free(0);used.add(areaOf[i])}});
  P.forEach((p,i)=>{if(!areaOf[i]){areaOf[i]=free(TOWN)||free(GATE)||free(0)||portsKept.find(x=>!used.has(x));used.add(areaOf[i])}});if(areaOf.some(x=>!x)||new Set(areaOf).size!==P.length)fail('지역 번호가 모자람')}
// empty = 공백지. rise = 시작할 때 새로 서는 세력 {who 군주, city 성, from 그 성을 잠시 맡는 세력, men 따르는 무장, troops, color, ally [[세력,달]]}: 원작의 독립과 같은 모양(그 성에 있는 무장이 일어선다)
const empty=new Set(SET.empty||[]),hosts=new Map((SET.rise||[]).map(r=>[r.city,r.from]));
const at=n=>{const i=P.findIndex(p=>p.n===n&&(p.k===CITY||p.k===GATE));if(i<0)fail('없는 거점 '+n);return i},FN=SET.forces,force=P.map((p,i)=>{const c=p.k===CITY&&tribal.has(i)?-1:p.k===CITY?i:R.base[i];return c<0?num[i]-1:empty.has(P[c].n)?0:FN[hosts.get(P[c].n)||SET.own&&SET.own[P[c].n]||R.force[c]]||0});
for(const n of[...empty,...hosts.keys(),...Object.keys(SET.own||{}),...Object.keys(SET.troops),...Object.keys(SET.state||{})])at(n);
const cities=P.map((p,i)=>i).filter(i=>P[i].k===CITY);
// ── 구조: 세력, 성 ──
for(const[x,y]of SET.absorb||[])op('forceabsorb',x,y);// free = {무장: 성}: 이 전장에 없는 세력의 무장을 그 성의 재야로 남긴다(멸망한 세력의 무장은 모두 죽는다)
const freed=Object.entries(SET.free||{}).map(([n,c])=>{const p=Z.people.find(p=>p.name===n)||fail('재야로 둘 무장이 없음 '+n);op('personfree',p.id);p.status=5;p.force=0;return[p,c]});
for(const f of SET.gone)op('forceextinct',f);for(const c of SET.merge||[])op('corpsmerge',c);
const heirCity=num[at(SET.heir)];for(let k=0;k<5;k++)if(!TRIBES.some(r=>r.force===46+k)){op('forceextinct',46+k);op('basevoid',47+k,heirCity,0)}
for(let g=52;g<=61;g++)op('basevoid',g,heirCity,0);
for(let n=1;n<=46;n++)if(!num.includes(n))op('basevoid',n,heirCity,0);   // 성이 46곳보다 적은 전장: 쓰지 않는 원작 성을 비운다. 안 비우면 이웃 성의 표에 없는 성이 남는다(yiling, 정적 검사 「인접 거점」)
SET.plus=SET.cast?undefined:require('./cast_han.js')[id];if(SET.cast||SET.plus)SET.people=require('./battle_cast.js')(SET,Z,{op,ops,fail,areas:areaOf,start:SET.year||Z.year,id});
const STAY=65536,near=i=>cities.filter(j=>j!==i&&num[j]<=46).sort((x,y)=>(force[y]===force[i])-(force[x]===force[i])||hexDist(P[x].c,P[i].c)-hexDist(P[y].c,P[i].c))[0];
for(const i of cities)if(num[i]<=46)op('basevoid',num[i],num[near(i)],STAY);
for(const i of cities)if(!tribal.has(i))op('basefound',num[i],num[near(i)],num[i]<=46?areaOf[i]+STAY:areaOf[i]);
// 군주가 옮겨 갈 성의 주인을 먼저 바꾸고, 군주를 옮기고, 나머지 성의 주인을 바꾼다
const now=n=>n<=46?Z.force[n]:-1,done=new Set();for(const[f,c]of Object.entries(SET.seat)){const i=at(c);if(now(num[i])!==FN[f])op('baseowner',num[i],FN[f]);op('rulermove',FN[f],num[i]);done.add(i)}
for(const i of cities)if(!tribal.has(i)&&!done.has(i)&&now(num[i])!==force[i])op('baseowner',num[i],force[i]);
if(SET.emperor){const m=SET.emperor,y0=SET.year||Z.year,b=m.born-((SET.shown||y0)-y0);ops.push(`text 5003 5 ${m.sur}`,`text 5003 6 ${m.given}`,`text 5003 4 ${m.bio}`);op('personfield',5003,31,b);op('personfield',5003,32,Math.min(350,b+70))}
if(EMP&&EMP.base){const i=cities.find(i=>num[i]===EMP.base);console.log('황제가 있는 성',i===undefined?'이 전장에 없음':P[i].n+' ('+(Object.keys(FN).find(n=>FN[n]===force[i])||'공백지')+')')}
// 무장: 이름으로 정한 자리, 나머지는 자기 세력의 성에 고르게(사람이 적은 성부터, 같으면 큰 성)
// turn = {세력:[무장]}: 이 전장이 시작할 때 이미 그 세력으로 돌아선 무장
for(const[f,L]of Object.entries(SET.turn||{}))for(const n of L){const p=Z.people.find(p=>p.status>=2&&p.status<=4&&p.name.startsWith(n));if(!p)fail('돌아설 무장이 없음 '+n);p.force=FN[f]}
// dead = 바탕 시나리오의 해와 이 전장의 해 사이에 죽은 무장. year = 시작 해
for(const n of SET.dead||[]){const p=Z.people.find(p=>p.status>=2&&p.status<=5&&p.name.startsWith(n));if(!p)fail('죽은 것으로 할 무장이 없음 '+n);op('personkill',p.id);p.status=9}
const find0=n=>Z.people.find(p=>p.name===n)||Z.people.find(p=>p.name.startsWith(n))||fail('없는 무장 '+n);
// 성마다 무장 8~9명(map1224-77, 사용자 「사실무장들 적당히 편나눠서 집어넣고 성마다 8~9명있어야하잖아」): 모자란 세력에 재야·미등장·죽은 사실무장을 넣는다. 원작 시나리오에서 그 군주의 집안을
// 섬긴 횟수(served.py)가 많고, 이 전장의 해에 가까이 산 무장부터. 한 번도 섬기지 않은 무장은 그 세력의 땅에서 가까운 사람만. 군주였던 죽은 사람과 전장이 죽었다고 적은 사람은 오지 않는다
const recruits=new Map(),riseWant=new Map();   // 새로 일어나는 세력(rise)의 몫은 그 두목의 이름으로 센다
// asis = 원작의 무장·병력·산출을 그대로 두고 땅만 바꾸는 전장(america1229). 성은 원작 번호 46개를 모두 쓰고, 무장 작업 줄을 하나도 내지 않는다(battle_roll.js가 막는다)
if(!SET.asis&&(!SET.cast||SET.fill)){
  const SERVED=JSON.parse(fs.readFileSync(path.join(path.dirname(outFile),'../served.json'),'utf8')),FULL=SET.crowd||8.5,year=SET.year||Z.year,named=[...(SET.dead||[]),...(SET.never||[]),...Object.values(SET.people).flat(),...(SET.rise||[]).flatMap(r=>[r.who,...(r.men||[])])];
  const lordOf=f=>Z.people.find(p=>p.status===1&&p.force===f),mine=new Map(),join=new Map(SET.absorb||[]),FR=Object.values(FN).filter(f=>lordOf(f)&&(!SET.fill||SET.fill.some(n=>FN[n]===f))),host=r=>FN[r.from];
  const riseAt=new Set((SET.rise||[]).map(r=>at(r.city))),ncity=f=>cities.filter(i=>force[i]===f&&!tribal.has(i)&&!riseAt.has(i)).length,riser=new Set((SET.rise||[]).flatMap(r=>[r.who,...(r.men||[])]));
  const count=f=>Z.people.filter(p=>p.status>=1&&p.status<=4&&(join.get(p.force)||p.force)===f&&![...riser].some(n=>p.name.startsWith(n))).length;
  // 아직 안 나온·숨은·재야인 사람이 먼저이고, 죽은 사람은 마지막이다. 군주였거나 이름난(능력 하나가 85를 넘는) 죽은 사람은 오지 않는다. 다른 나라를 섬기고 있는 사람도 오지 않는다
  const gap=p=>Math.max(0,p.birth+16-year,year-p.death),late=SET.late||(SET.cast?45:20),lord=p=>(SERVED[p.id]||{l:0}).l>0,sum=p=>p.stats.reduce((x,y)=>x+y);
  const gone9=p=>p.status===9&&!p.sent;   // sent = 새 인물 전장이 명단에서 뺀 산 사람(battle_cast): 1 그 세력의 사람, 2 이 전장에 없는 나라의 사람
  // local = [원작 도시 번호]: 재야·미등장 무장은 이 도시들에서 나올 사람만 데려온다(하북의 전장에 남쪽 사람이 오지 않게)
  const pool=Z.people.filter(p=>p.id<=1000&&!freed.some(x=>x[0]===p)&&(!SET.local||p.status===9||SET.local.includes(p.base))&&[5,7,8,9].includes(p.status)&&p.stats[0]&&!p.left&&(SET.fillAll?p.sent&&!lord(p)&&Math.max(...p.stats)<=90:p.sent!==2)&&!named.some(n=>p.name.startsWith(n))&&(SET.fillAll||gap(p)<=(gone9(p)?late:12))&&(p.sent||!(p.status===9&&(lord(p)||Math.max(...p.stats)>85))));
  for(const f of FR)mine.set(f,{want:Math.round(ncity(f)*FULL)-count(f),clans:[lordOf(f).clan,...((SET.kin||{})[Object.keys(FN).find(n=>FN[n]===f)]||[]).map(n=>find0(n).clan)],got:0,f});
  for(const r of SET.rise||[])mine.set('rise '+r.who,{want:Math.round(FULL)-1-(r.men||[]).length,clans:[find0(r.who).clan,...(r.kin||[]).map(n=>find0(n).clan)],got:0,rise:r.who,f:host(r)});
  const s=(p,k)=>Math.max(...mine.get(k).clans.map(c=>(SERVED[p.id]||{c:{}}).c[c]||0)),K=[...mine.keys()],best=p=>Math.max(...K.map(k=>s(p,k)));
  // 0 = 가장 오래 섬긴 군주에게, 1 = 섬긴 적이 있는 다른 군주에게, 2 = 아무도 섬기지 않은 사람, 3 = 남은 모두
  for(let round=0;round<4;round++)for(let any=true;any;){any=false;for(const k of[...K].sort((x,y)=>mine.get(y).want-mine.get(x).want)){const m=mine.get(k);if(m.want<=0)continue;
    const L=pool.filter(p=>!recruits.has(p.id)&&(round===0?s(p,k)>0&&s(p,k)===best(p):round===1?s(p,k)>0:round===2?best(p)===0:true)).sort((x,y)=>gone9(x)-gone9(y)||(gap(x)>0)-(gap(y)>0)||s(y,k)-s(x,k)||gap(x)-gap(y)||sum(y)-sum(x)||x.id-y.id);
    if(!L.length)continue;const p=L[0];recruits.set(p.id,m.f);if(m.rise)riseWant.set(p.id,m.rise);m.want--;m.got++;any=true}}
  const dead=[];for(const[id,f]of recruits){const p=Z.people.find(p=>p.id===id);p.was=p.status;p.status=4;p.force=f;p.age=gap(p);if(p.was===9&&!p.sent)dead.push(p.name+(p.age?'-'+p.age:''))}
  const label=k=>mine.get(k).rise||Object.keys(FN).find(n=>FN[n]===k);
  console.log('채운 사실무장',recruits.size,K.filter(k=>mine.get(k).got||mine.get(k).want>0).map(k=>label(k)+' +'+mine.get(k).got+(mine.get(k).want>0?` (모자람 ${mine.get(k).want})`:'')).join(' '));console.log('  그 가운데 죽은 사람',dead.length,dead.join(' '))}
const alive=Z.people.filter(p=>p.status>=1&&p.status<=4),joined=new Map((SET.absorb||[]).map(x=>x)),side=p=>joined.get(p.force)||p.force,where=new Map();
for(const[c,L]of Object.entries(SET.people))for(const n of L){const p=alive.find(p=>p.name===n)||alive.find(p=>p.name.startsWith(n));if(!p)fail('없는 무장 '+n);if(side(p)!==force[at(c)])fail(`${n}의 세력이 ${c}과 다름`);if(where.has(p.id))fail('두 번 적은 무장 '+n);where.set(p.id,at(c))}
for(const p of alive)if(p.status===1&&!where.has(p.id)){const n=Object.keys(FN).find(n=>FN[n]===p.force);if(n&&SET.seat[n])where.set(p.id,at(SET.seat[n]))}
const find=n=>alive.find(p=>p.name===n)||alive.find(p=>p.name.startsWith(n))||Z.people.find(p=>p.name===n&&p.status===5)||Z.people.find(p=>p.name.startsWith(n)&&p.status===5)||fail('없는 무장 '+n);
const rises=(SET.rise||[]).map(r=>({...r,i:at(r.city),lead:find(r.who),men:[...(r.men||[]).map(find),...[...riseWant].filter(([,w])=>w===r.who).map(([id])=>alive.find(p=>p.id===id))]})),taken=new Set(rises.flatMap(r=>[r.lead.id,...r.men.map(p=>p.id)]));for(const id of taken)if(where.has(id))fail('두 번 적은 무장 '+id);
// 군단(imjin1226-48, battle_corps.js): 군단장은 맡은 군단의 성에 산다
const CORPS=require('./battle_corps.js'),noCorps=new Set([...tribal,...rises.map(r=>r.i)]),ownName=i=>Object.keys(FN).find(n=>FN[n]===force[i])||'',corps=CORPS.groups(P,R,ownName,SET,noCorps,hexDist,fail);
{const bad=CORPS.judge(P,R,ownName,SET,noCorps,corps);if(bad.length)fail('군단: '+bad.join(' / '))}
for(const{force:f,groups}of corps)for(const g of groups)if(g.who){const p=find(g.who);if(side(p)!==FN[f]||p.status===1)fail(`군단장 ${g.who}은(는) ${f}의 무장이 아님`);if(!where.has(p.id)&&!taken.has(p.id))where.set(p.id,g.seat);if(where.get(p.id)!==g.seat)fail(`군단장 ${g.who}이(가) ${P[g.seat].n}이 아니라 ${P[where.get(p.id)]?.n}에 있음`);g.id=p.id}
// 적지 않은 무장은 원작에서 있던 성에 둔다. 그 성이 이 전장에 없거나 남의 것이면 원작 지도에서 가장 가까운 자기 성으로 간다. 빈 자리가 없게 한 명도 없는 성에는 이웃에서 한 명씩 보낸다
const back=R.map?i=>[R.map[0].from(P[i].c%S),R.map[1].from(P[i].c/S|0)]:i=>[P[i].c%S,P[i].c/S|0],seat0=n=>{const a=cityArea(n),c=a?centre0(a):0;return[c%S,c/S|0]},far=(i,b)=>{const q=back(i),c=seat0(b);return num[i]===b&&own[i]?-1:Math.hypot(q[0]-c[0],q[1]-c[1])};
const load=new Map(cities.map(i=>[i,0])),power=p=>Math.max(...p.stats.slice(0,3));for(const i of where.values())load.set(i,(load.get(i)||0)+1);
const riseCity=new Set(rises.map(r=>r.i)),room=i=>P[i].s>=3?14:P[i].s===2?9:6;
const free=alive.filter(p=>!where.has(p.id)&&!taken.has(p.id)&&cities.some(i=>force[i]===side(p)&&!riseCity.has(i))).sort((x,y)=>power(y)-power(x)||x.id-y.id);
for(const p of free){const L=cities.filter(i=>force[i]===side(p)&&!riseCity.has(i)).sort((x,y)=>far(x,p.base)-far(y,p.base)||x-y),i=L.find(i=>load.get(i)<room(i))??L.sort((x,y)=>load.get(x)/room(x)-load.get(y)/room(y))[0];where.set(p.id,i);load.set(i,load.get(i)+1)}
{ const auto=new Set(free.map(p=>p.id));for(let need=1;need<=2;need++)for(const i of cities)if(force[i]&&!riseCity.has(i))while(load.get(i)<need){
    const from=cities.filter(j=>force[j]===force[i]&&load.get(j)>need+1&&[...where].some(([p,c])=>c===j&&auto.has(p))).sort((x,y)=>hexDist(P[x].c,P[i].c)-hexDist(P[y].c,P[i].c))[0];if(from===undefined)break;
    const q=[...where].filter(([p,c])=>c===from&&auto.has(p)).map(([p])=>alive.find(x=>x.id===p)).sort((x,y)=>power(y)-power(x))[1]||alive.find(x=>where.get(x.id)===from&&auto.has(x.id));where.set(q.id,i);load.set(from,load.get(from)-1);load.set(i,load.get(i)+1)}}
{ const bare=cities.filter(i=>force[i]&&!riseCity.has(i)&&!load.get(i));if(bare.length)console.log('무장이 없는 성',bare.map(i=>P[i].n).join(' '))}
const stay=new Set(SET.stay);const enlist=(p,i)=>{if(!recruits.has(p))return;const q=alive.find(x=>x.id===p),y=SET.year||Z.year,shift=(SET.shown||y)-y;if(q.was!==5)op('revive',p,num[i]);   // 때가 안 맞는 사람은 스물에서 마흔다섯 사이로 옮긴다
  if(q.age||q.birth+15>y||q.death<y+8){const b=q.birth+16>y?y-20:q.death<y?y-(SET.fillAll?20+p*7%26:45):q.birth;op('personfield',p,31,b);op('personfield',p,32,Math.min(350,Math.max(q.death,y+15+p*5%23)))}};
for(const[p,i]of where)enlist(p,i);
for(const[p,i]of where){const q=alive.find(x=>x.id===p);if(SET.asis&&q.base===num[i]&&q.force===side(q))continue;if(q.status!==1&&!stay.has(q.name))op('personmove',p,side(q),num[i])}
const F={troops:0,morale:2,gold:3,food:4,durability:5,size:6};
// 시작 값(map1224-77, 사용자 「세력간의 비대칭? 그런것도 산출이나 시작 병사 금군량으로 표현해야해. 지금은 거의 일괄 2000명 이런식」). 자는 원작·승리이 시나리오의 분포(start_values.py, MAP_BATTLE_PROPOSAL 3-5절).
// troops에 적지 않은 성 = 크기 × 인구 등급 × (전선 1.35, 뒤쪽 0.8). power {세력:배} = 그 세력의 모든 성의 병사. store {세력:[금 배, 군량 배]} = 비축. stock {성:[금, 군량]} = 그 성만의 값(오소 같은 곳간)
const START=require('./battle_wealth.js').wealth(id),front=i=>{const L=new Set();R.adj.forEach((A,x)=>{if((P[x].k===CITY?x:R.base[x])===i)for(const y of A){const j=P[y].k===CITY?y:R.base[y];if(j!==i&&force[j]&&force[j]!==force[i])L.add(j)}});return L.size>0};
for(const n in SET.power||{})if(!FN[n])fail('power에 없는 세력 '+n);for(const n in SET.store||{})if(!FN[n])fail('store에 없는 세력 '+n);for(const n in SET.stock||{})at(n);
// fort = {성: 내구}: 그 성의 최대 내구와 내구. gatefort = {관문: 내구}
for(const[n,v]of Object.entries(SET.gatefort||{})){const g=P.findIndex(p=>p.n===n&&p.k===GATE);if(g<0)fail('gatefort에 적은 관문이 없음 '+n);op('basefield',num[g],7,v);op('basefield',num[g],F.durability,v)}
for(const i of cities){const p=P[i],o=num[i]<=46&&own[i]?Z.bases[num[i]]:null,s=SET.fort&&SET.fort[p.n]?3:o?o.size:(p.s||1)>1?2:1,w=START.get(p.n),who=Object.keys(FN).find(n=>FN[n]===force[i]),k=Math.min(3,p.s||1),
  mine=(TRIBES.find(r=>r.i===i)||{}).troops||(force[i]?Math.min(100000,Math.round((SET.troops[p.n]||[0,5000,9000,14000][k]*(.55+.09*w[2])*(front(i)?1.35:.8))*((SET.power||{})[who]||1)/500)*500):0),store=(SET.store||{})[who]||[1,1],own1=(SET.stock||{})[p.n]||[],
  v={size:s,troops:mine,morale:mine?80:0,gold:own1[0]||Math.round([0,2500,3000,3800,4600,5600,6800,8200,10000,13000][w[0]]*[0,.7,1,1.4][k]*(force[i]?store[0]:.5)/100)*100,
    food:own1[1]||Math.round(Math.max(mine*1.8,[0,8000,11000,14000,18000,22000,28000,34000,42000,52000][w[1]]*[0,.7,1,1.4][k])*(force[i]?store[1]:.5)/500)*500};if(SET.asis){const z=Z.bases[num[i]];if(num[i]>51||!z)fail('asis 전장의 성은 원작 번호여야 함 '+p.n);v.troops=z.troops;v.gold=z.gold;v.food=z.food;v.size=z.size;delete v.morale}if(SET.fort&&SET.fort[p.n]){op('basefield',num[i],7,SET.fort[p.n]);v.durability=SET.fort[p.n]}for(const k in v)op('basefield',num[i],F[k],v[k])}
for(const r of rises){op('personmove',r.lead.id,FN[r.from],num[r.i]);for(const p of r.men){enlist(p.id,r.i);op('personmove',p.id,FN[r.from],num[r.i])}}
for(const{force:f,groups}of corps){groups.forEach((g,k)=>{if(!g.who)return;op('corpsnew',FN[f],g.id,num[g.seat]);for(const i of g.list)if(i!==g.seat)op('corpsbase',num[i],k+1)});console.log('군단',f,groups.map((g,k)=>`${k+1} ${g.who||'군주'}(${g.list.map(i=>P[i].n).join(' ')})`).join(' | '))}
// 재야와 아직 나오지 않은 무장: 원작 도시 번호는 이 전장의 다른 성이 쓰므로, 원작 지도에서 가까운 성 셋 가운데 하나에서 나오게 한다
for(const p of Z.people)if((p.status===5||p.status===7||p.status===8)&&!taken.has(p.id)&&p.base>=1&&p.base<=46){const kept=cities.find(i=>own[i]===p.base);if(kept!==undefined)continue;const L=cities.slice().sort((x,y)=>far(x,p.base)-far(y,p.base));op('personhome',p.id,num[L[p.id%3]],0)}
for(const[p,c]of freed)if(!taken.has(p.id))op('personhome',p.id,num[at(c)],0);
require('./battle_gear.js')(id,SET,Z,{op,fail,dead:a=>!used.has(a),land:P.map((p,i)=>i).filter(i=>P[i].k!==CITY&&!tribe.has(areaOf[i])).map(i=>areaOf[i])});   // 명마와 명품(map1224-81)
// navy = {무장: 수군육성 Lv(1~5)}. 세력의 합이 5면 몽충(수송선도 격류를 지남), 10이면 누선. 컴퓨터는 물길 지방에 적이 있으면 이 시정부터 앉힌다(263520).
// 그 세력에서 여기 없는 무장의 수군육성은 병참개혁(11)으로 바꾼다. 자리를 채운 원작 무장(동습·여범…)이 본래 가진 정책도 센다: 바탕의 값 위에 작업 줄을 얹은 것이 게임이 보는 값이다
if(SET.navy){const last=new Map(),line=(w,id,f)=>last.get(`${w} ${id}${f?' '+f:''}`),put=(id,f,v)=>{for(let k=ops.length;k--;)if(ops[k].startsWith(`personfield ${id} ${f} `))ops.splice(k,1);op('personfield',id,f,v);last.set(`personfield ${id} ${f}`,v)};
  for(const o of ops){const w=o.split(' ');if(w[0]==='personfield')last.set(`personfield ${w[1]} ${w[2]}`,+w[3]);if(w[0]==='personmove')last.set('personmove '+w[1],+w[2]);if(w[0]==='personkill')last.set('personmove '+w[1],0)}
  const L=Z.people.map(p=>({id:p.id,name:p.name,force:line('personmove',p.id)??(p.status>=1&&p.status<=4?p.force:0),was:p.policy||[0,0]})),has=(p,f)=>line('personfield',p.id,f)??p.was[f-42],want=new Set(),mine=n=>L.find(p=>p.name===n&&p.force)||fail('수군육성을 줄 무장이 없음 '+n);
  for(const n in SET.navy){const p=mine(n);want.add(p.force);put(p.id,42,39);put(p.id,43,SET.navy[n])}
  const off=[],sum={};for(const p of L)if(want.has(p.force)&&has(p,42)===39){if(p.name in SET.navy)sum[p.force]=(sum[p.force]||0)+has(p,43);else{put(p.id,42,11);off.push(p.name)}}
  const said={};for(const n in SET.navy){const f=mine(n).force;said[f]=(said[f]||0)+SET.navy[n]}for(const f in said)if(said[f]!==sum[f])fail(`수군육성 합이 다름 ${f} ${said[f]} ${sum[f]}`);
  console.log('수군육성 Lv 합',Object.entries(sum).map(([f,v])=>`${Object.keys(FN).find(n=>FN[n]===+f)} ${v}(${v>=10?'누선':v>=5?'몽충':'주가'}까지)`).join(' '),'| 다른 정책으로 바꾼 무장',off.length,off.join(' '))}
for(const x of SET.extra||[])ops.push(x);
// 배(ships1226, src/scenario_ship_rules.h): ships = {세력:[Lv1, Lv5, Lv10의 배]}, captains = [[새 개성, 언제나 타는 배, 설명, [무장]]]. 새 개성은 355번부터 아래로(플레이어의 신개성은 256번부터 찬다)
{ const SHIP={주가:11,몽충:12,누선:13,판옥선:15,거북선:16,안택선:17,세키부네:18},ship=n=>SHIP[n]||fail('없는 배 '+n);let trait=355;
  for(const f in SET.ships||{}){if(!FN[f]||SET.ships[f].length!==3)fail('배를 정할 세력이 없거나 단계가 셋이 아님 '+f);SET.ships[f].forEach((n,k)=>{if(ship(n)!==11+k)op('forceship',FN[f],k,ship(n))})}
  for(const[name,s,desc,men]of SET.captains||[]){const t=trait--;if(name.length>5||desc.length>50)fail('개성 글이 김 '+name);for(let q=0;q<3;q++)op('traitname',t,q,((name.charCodeAt(q*2)||0)|(name.charCodeAt(q*2+1)||0)<<16)>>>0);
    op('traitdef',t,9,3);ops.push(`text ${t} 1 ${desc}`);op('traitship',t,0,ship(s));
    for(const n of men){const p=Z.people.find(p=>p.name===n&&p.status!==9)||fail('배의 개성을 줄 무장이 없음 '+n),own=[0,1,2,3,4].map(k=>+((ops.filter(o=>o.startsWith(`personfield ${p.id} ${10+k} `)).pop()||'').split(' ')[3]??p.look[3][k]));
      const k=own.indexOf(0);op('personfield',p.id,10+(k<0?4:k),t);console.log('배의 개성',name,s,n,k<0?'(마지막 개성 자리)':'(빈 자리)')}}}
// ── 지도 ── 지금 상태를 함께 따라가며, 원작의 거점을 모두 한 칸 마을로 줄이고 새 자리로 옮긴 뒤 땅과 영역을 바꾸고 종류를 되돌린다
const t=T0.slice(),ar=A0.slice(),at0=new Map();for(let i=1;i<=343;i++)at0.set(i,centre0(i));
const ring=c=>[0,1,2,3,4,5].map(j=>NB[c*6+j]),paint=(h,v)=>{if(t[h]===v)return;if(t[h]>=15&&t[h]<=18)fail('거점 칸을 칠함 '+h);op('terrain',h,v);t[h]=v;if(shut(v))ar[h]=0},give=(h,x)=>{if(ar[h]!==x){op('hexarea',h,x,A0[h]);ar[h]=x}};
for(let i=1;i<=343;i++){const c=at0.get(i),k=t[c],w=k===CITY||k===GATE?ring(c).filter(h=>h>=0&&ar[h]===i&&t[h]===k):[];if(k<15||k>18)fail(`지역 ${i}의 중심이 거점이 아님`);
  if(used.has(i)&&tribe.has(i))continue;   // 살아 있는 이민족의 성: 땅을 다 칠한 뒤에 옮긴다
  if(used.has(i)){if(k!==TOWN){op('areakind',i,TOWN,1);t[c]=TOWN;for(const h of w)t[h]=1}}else{op('areavoid',i,areaOf[at(SET.heir)],1);t[c]=1;for(const h of w)t[h]=1;at0.delete(i)}}
// 이민족의 성이 서 있던 칸은 이 전장의 거점 자리일 수 있다. 아무 거점과도 겹치지 않는 빈 곳에 잠시 세워 둔다
const put=(i,c)=>{const was=at0.get(i);op('areamove',i,c,1);for(const h of[was,...ring(was)])if(h>=0)t[h]=1;for(const h of[c,...ring(c)])t[h]=CITY;at0.set(i,c)};
if(TRIBES.length){const goal=new Set(P.map(p=>p.c)),busy=()=>new Set([...at0.values()].flatMap(c=>[c,...ring(c)]));for(const r of TRIBES){const b=busy(),i=areaOf[r.i];let c=-1;for(let h=0;h<N&&c<0;h++){const x=h%S,y=h/S|0;if(x<4||y<4||x>S-5||y>S-5)continue;const L=[h,...ring(h)];if(L.every(q=>!goal.has(q)&&!b.has(q)&&(t[q]<15||t[q]>18)))c=h}if(c<0)fail('이민족 성을 둘 빈 곳이 없음');for(const q of[c,...ring(c)]){if(!ground(t[q]))paint(q,1);give(q,i)}put(i,c)}}
{ const todo=new Map(P.map((p,i)=>[areaOf[i],p.c]).filter(x=>!tribe.has(x[0]))),held=()=>new Map([...at0].map(([i,c])=>[c,i]));let spare=0;
  const move=(i,c)=>{if(!ground(t[c]))paint(c,1);give(c,i);op('areamove',i,c,1);t[at0.get(i)]=1;t[c]=TOWN;at0.set(i,c)};
  while(todo.size){let any=false;const h=held();for(const[i,c]of[...todo]){if(at0.get(i)===c){todo.delete(i);any=true;continue}if(h.has(c))continue;h.delete(at0.get(i));move(i,c);h.set(c,i);todo.delete(i);any=true}
    if(!any){const i=todo.keys().next().value,goal=new Set(P.map(p=>p.c));while(goal.has(spare)||h.has(spare)||t[spare]>=15&&t[spare]<=18)spare++;move(i,spare)}}}
const old=new Set(TRIBES.flatMap(r=>{const c=at0.get(areaOf[r.i]);return[c,...ring(c)]})),land=h=>{let v=T[h];if(v>=15&&v<=18)v=1;return v===22||v===23?19:v};
for(let h=0;h<N;h++){if(old.has(h)&&t[h]===CITY)continue;let v=T[h];if(v>=15&&v<=18){if(at0.get(areaOf[R.A[h]])===h)continue;v=1}if(v===22||v===23)v=19;paint(h,v)}
for(let h=0;h<N;h++)if(!(old.has(h)&&t[h]===CITY)&&!shut(t[h]))give(h,areaOf[R.A[h]]);
for(const r of TRIBES){const i=areaOf[r.i],c=P[r.i].c,was=at0.get(i);put(i,c);for(const h of[was,...ring(was)]){paint(h,land(h));if(!shut(t[h]))give(h,areaOf[R.A[h]])}
  op('tribedef',r.force,0,1);for(const k in r.rule||{})op('tribedef',r.force,k,r.rule[k])}
P.forEach((p,i)=>{if(at0.get(areaOf[i])!==p.c)fail('자리가 다름 '+p.n);if(p.k===TOWN||tribal.has(i))return;const w=p.k===CITY?63:p.k===GATE?ring(p.c).reduce((m,h,j)=>m|(T[h]===GATE?1<<j:0),0):0;op('areakind',areaOf[i],p.k|w<<8,1);
  if(p.k===CITY)op('basestand',num[i],areaOf[i]);if(p.k===GATE){const g={9:90,27:60,45:120,54:180}[w];if(g===undefined)fail(`${p.n} 벽 모양 ${w}`);op('basecreate',num[i]|6<<8,p.c|g<<16,areaOf[i])}if(p.k===PORT&&!ring(p.c).some(h=>wet(t[h])&&ar[h]===areaOf[i]))fail('물이 없는 항구 '+p.n)});
P.forEach((p,i)=>tribal.has(i)||op('areabase',areaOf[i],num[p.k===CITY?i:R.base[i]],1));
// 아무도 차지하지 않은 거점(map1225-22·24). 빈 땅이라 지나가는 부대의 병참이 이어지지 않는다
for(const n of SET.nobody||[]){const i=P.findIndex(p=>p.n===n);if(i<0||P[i].k===CITY||P[i].k===GATE)fail('비워 둘 거점이 없음 '+n);op('areaneutral',areaOf[i],0,1)}
for(const n in SET.rich||{})if(!P.some(p=>p.n===n))fail('산출을 실을 거점이 없음 '+n);
require('./battle_scenic.js')(id,Z,{op,ops,fail,R,P,areaOf,t:t.map((v,h)=>T[h]>=15&&T[h]<=18?T[h]:v),ar,hexDist,NB,view:B.view,N});   // 명승지(map1224-85)
// 건설 상한(map1224-83, 사용자 「원작이랑 비슷한 분포로 … 너무 많이배치하면 안돼」): 원작 값은 그 지역의 평지·길·모래 칸 수의 1/5에 저산·중산 칸의 1/20을 더한 것과 거의 같다(303곳에서 설명력 96%, 차이 중앙 0~1).
// 같은 식을 이 전장의 땅에 쓰고, 마을·성·관문마다 평균을 원작의 평균에 맞춘다(산이 많은 전장은 1.4배까지만 올리고, 넘으면 줄인다). 땅이 있는 성은 5보다 작지 않다. 항구는 원작처럼 가장 가까운 원작 항구의 값(4~8), 이민족의 성은 0
{ const flat=new Map(),hill=new Map(),add=(m,x)=>m.set(x,(m.get(x)||0)+1);for(let h=0;h<N;h++)if(ar[h]){if(t[h]>=1&&t[h]<=3)add(flat,ar[h]);else if(t[h]===8||t[h]===9)add(hill,ar[h])}
  const all=[];for(let i=1;i<=343;i++)if(!tribe.has(i))all.push(i);const kind0=i=>T0[centre0(i)],stat=L=>{L=L.slice().sort((a,b)=>a-b);const q=x=>L[Math.min(L.length-1,Math.floor(x*L.length))];return`평균 ${(L.reduce((a,b)=>a+b,0)/L.length).toFixed(1)} (가운데 ${q(.5)}, 90% ${q(.9)}, 최대 ${L[L.length-1]})`};
  const TOP={[TOWN]:23,[CITY]:27,[GATE]:14},LOW={[TOWN]:0,[CITY]:5,[GATE]:1},mean=L=>L.length?L.reduce((a,b)=>a+b,0)/L.length:0,fit={};
  const raw=P.map((p,i)=>tribal.has(i)?0:p.k===PORT?area0(all.filter(j=>kind0(j)===PORT).sort((x,y)=>hexDist(centre0(x),R.src[p.c])-hexDist(centre0(y),R.src[p.c]))[0]).build_cap:Math.max(0,.195*(flat.get(areaOf[i])||0)+.05*(hill.get(areaOf[i])||0)-.3));
  const room=i=>(flat.get(areaOf[i])||0)+(hill.get(areaOf[i])||0),at1=(i,x)=>Math.min(TOP[P[i].k],Math.max(Math.min(LOW[P[i].k],room(i)/4|0),Math.round(raw[i]*x)));
  for(const k of[TOWN,CITY,GATE]){const L=P.map((p,i)=>i).filter(i=>P[i].k===k&&!tribal.has(i)),goal=mean(all.filter(i=>kind0(i)===k).map(i=>area0(i).build_cap));let x=1.4;while(x>.3&&mean(L.map(i=>at1(i,x)))>goal)x-=.01;fit[k]=x}
  const cap=P.map((p,i)=>p.k===PORT||tribal.has(i)?raw[i]:at1(i,fit[p.k]));
  // 토성과 철쇄로 모든 진군로를 막을 수 있으면 그 자리의 상한을 낮춘다(preset1227-3). 세력마다, 그다음 성마다
  { const BLOCK=require('./battle_block.js'),was=cap.slice(),own=Object.keys(FN).map(n=>[n,cities.filter(i=>force[i]===FN[n]&&!tribal.has(i))]).filter(x=>x[1].length>1),each=cities.filter(i=>!tribal.has(i)).map(i=>[P[i].n,[i]]);
    if(process.env.S14_BLOCK!=='0'){const G=BLOCK.limit(R,T,cap,own),C=BLOCK.limit(R,T,cap,each),cut=cap.reduce((s,v,i)=>s+was[i]-v,0);
      console.log('막힘 계산: 고치기 전에 모든 진군로를 막을 수 있던 세력',G.length+'/'+own.length,G.map(x=>x[0]+x[1].length).join(' ')||'없음','| 성',C.length+'/'+each.length,'(원작 22/46)',C.slice(0,12).map(x=>x[0]+x[1].length).join(' '),'| 낮춘 상한',cut,'곳',cap.filter((v,i)=>v<was[i]).length,'| 남은 것',[...G,...C].filter(x=>!x[2]).map(x=>x[0]).join(' ')||0)}}
  P.forEach((p,i)=>op('areafield',areaOf[i],2,cap[i]));
  for(const[k,n]of[[TOWN,'마을'],[CITY,'성'],[GATE,'관문'],[PORT,'항구']]){const L=P.map((p,i)=>i).filter(i=>P[i].k===k&&!tribal.has(i)).map(i=>cap[i]);if(L.length)console.log('건설 상한',n,stat(L),'원작',stat(all.filter(i=>kind0(i)===k).map(i=>area0(i).build_cap)))}
  console.log('건설 상한 합',cap.reduce((a,b)=>a+b,0),'원작',all.reduce((s,i)=>s+area0(i).build_cap,0),'맞춘 비율 마을·성·관문',[TOWN,CITY,GATE].map(k=>fit[k].toFixed(2)).join(' '))}
// 이웃: 시안의 이웃 표와 칸이 맞닿은 이웃이 다르면 잇고 끊는다(칸이 맞닿은 이웃은 편집기가 계산한다)
{ const touch=new Set(),want=new Set(),key=(x,y)=>Math.min(x,y)*65536+Math.max(x,y);for(let h=0;h<N;h++)if(R.A[h]>=0)for(let j=0;j<6;j++){const n=NB[h*6+j];if(n>=0&&R.A[n]>=0&&R.A[n]!==R.A[h])touch.add(key(areaOf[R.A[h]],areaOf[R.A[n]]))}
  R.adj.forEach((L,i)=>L.forEach(j=>want.add(key(areaOf[i],areaOf[j]))));const line=(k,on)=>op('arealink',(k/65536|0)+k%65536*65536,0,on);for(const k of touch)if(!want.has(k))line(k,0);for(const k of want)if(!touch.has(k))line(k,1);
  // 맞닿은 이웃이 여덟을 넘는 지역은 계산이 몇을 빠뜨리므로, 끊은 뒤에 남길 이웃을 모두 적는다
  const n=new Map();for(const k of touch)for(const x of[k/65536|0,k%65536])n.set(x,(n.get(x)||0)+1);for(const k of want)if(touch.has(k)&&(n.get(k/65536|0)>8||n.get(k%65536)>8))line(k,1)}
P.forEach((p,i)=>op('areafield',areaOf[i],6,R.edge[i]?1:0));
// 산출: 금·군량·병사는 성이 아니라 지역마다 있다(원작 지역 표). 지역 번호는 빌려 쓰는 것이라 모든 지역에 새로 적는다.
// 성마다의 살림은 battle_wealth.js의 등급(원작의 거점 평균이 자)이고, 딸린 거점은 그 자리의 원작 땅이 이웃보다 기름진 만큼만 오르내린다. yield = 화면 밖 땅의 물량까지 싣는 세력의 배수 [금,군량,병사]. 큰 도시에 더 많이 싣는다
{ const kindOf=i=>T0[centre0(i)],mid=(L,k)=>{const v=L.map(k).sort((x,y)=>x-y);return v.length?v[v.length>>1]:0},all=[];for(let i=1;i<=343;i++)if(!tribe.has(i))all.push(i);
  const near0=p=>{const h=R.src[p.c],a=A0[h];if(a&&!tribe.has(a))return a;let b=0,bd=1e9;for(const i of all){const d=hexDist(centre0(i),h);if(d<bd){bd=d;b=i}}return b},sum={},sum0={};
  for(const i of all){const f=Z.force[area0(i).base];if(f){const q=sum0[side({force:f})]=sum0[side({force:f})]||[0,0,0];q[0]+=area0(i).commerce_ref;q[1]+=area0(i).agri_ref;q[2]+=area0(i).barracks_ref}}
  const RICH=require('./battle_wealth.js'),rich=RICH.wealth(id),cityOf=P.map((p,i)=>{const b=p.k===CITY?i:R.base[i];if(P[b]&&P[b].k===CITY)return b;let c=-1,bd=1e9;P.forEach((q,j)=>{if(q.k===CITY){const d=hexDist(q.c,p.c);if(d<bd){bd=d;c=j}}});return c}),
    worth=c=>{const w=rich&&rich.get(P[c].n);if(!w)fail('battle_wealth.js에 살림 등급이 없는 성 '+P[c].n);return[RICH.GOLD[w[0]],RICH.FOOD[w[1]],600*RICH.TROOPS[w[2]],RICH.PEOPLE[w[2]]].map((x,k)=>k<3?x*Math.max(.35,Math.min(2.2,RICH.SPAN[w[k]]/size[c])):x)},avg={},town={},size={};
  cityOf.forEach(c=>size[c]=(size[c]||0)+1);
  P.forEach((p,i)=>{if(p.k===CITY){const q=avg[force[i]]=avg[force[i]]||[0,0,0,0],w=worth(i);for(let k=0;k<3;k++)q[k]+=w[k]*size[i];q[3]++}});
  const popOf={};for(const k of[TOWN,CITY,GATE,PORT])popOf[k]=mid(all.filter(i=>kindOf(i)===k),i=>Z.region[i].population);
  // goal = [{at:[성], sum:[금,군량,병사]}]: 그 성들의 땅이 모두 합쳐 내는 양(imjin1226-16, 사용자 「지재천리 조조급 산출량이 일본 본토에서 몰려있어야」). poor = {성:[배수 셋]}: 전쟁에 짓밟힌 성
  const aim=new Map();for(const g of SET.goal||[]){const S=new Set(g.at.map(at)),L=P.map((p,i)=>i).filter(i=>S.has(cityOf[i])),tot=[0,0,0],raw=i=>{const p=P[i],w=worth(cityOf[i]),k=p.k===CITY?1.2:p.k===PORT?.85:1;return[w[0]*k,w[1]*k,w[2]*(p.k===CITY?1:p.k===TOWN?.75:.5)]};for(const i of L)raw(i).forEach((v,k)=>tot[k]+=v);
    // 지역 하나는 9999까지다. 넘친 몫은 아직 차지 않은 지역에 나눈다(imjin1226-20)
    const got=L.map(()=>[0,0,0]);for(let k=0;k<3;k++){if(g.sum[k]>9995*L.length)fail(`산출 목표가 지역 상한을 넘음 ${g.sum[k]} > ${9995*L.length}`);let rate=g.sum[k]/tot[k];for(let it=0;it<60;it++){let full=0,open=0;for(const i of L){const v=raw(i)[k];if(v*rate>=9995)full+=9995;else open+=v}if(!open)break;const next=(g.sum[k]-full)/open;if(Math.abs(next-rate)<1e-9)break;rate=next}L.forEach((i,q)=>got[q][k]=Math.min(9995,Math.round(raw(i)[k]*rate/5)*5))}
    L.forEach((i,q)=>aim.set(i,got[q]));console.log('산출 목표',g.at.join('·'),L.length+'곳',[0,1,2].map(k=>got.reduce((s,v)=>s+v[k],0)).join('/'),'목표',g.sum.join('/'))}
  for(const n in SET.poor||{})at(n);
  P.forEach((p,i)=>{const a=near0(p),home=area0(a).base,L=all.filter(j=>area0(j).base===home),f=force[p.k===CITY?i:R.base[i]],y=(SET.yield||{})[Object.keys(FN).find(n=>FN[n]===f)]||[1,1,1],
      wob=1+((areaOf[i]*37%13)-6)/100,g=p.k===CITY?1.2:p.k===PORT?.85:1,mean=k=>L.reduce((s,j)=>s+area0(j)[k],0)/L.length,w=worth(cityOf[i]),near=k=>Math.max(.85,Math.min(1.15,area0(a)[k]/mean(k)||1)),load=k=>1+(y[k]-1)*(avg[f]?w[k]*size[cityOf[i]]*avg[f][3]/avg[f][k]:1);
    const v=aim.get(i)||[w[0]*g*wob*near('commerce_ref'),w[1]*g*wob*near('agri_ref'),w[2]*(p.k===CITY?1:p.k===TOWN?.75:.5)].map((x,k)=>Math.min(9999,Math.round(x*load(k)*(((SET.rich||{})[p.n]||[1,1,1])[k])*(((SET.poor||{})[P[cityOf[i]].n]||[1,1,1])[k])/5)*5));   // rich = 싸움의 목표가 되는 거점의 산출 배수
    const people=Z.region[a]||{},pop=Math.round(popOf[p.k]*w[3]/10)*10;
    op('areafield',areaOf[i],0,Math.min(60000,pop));op('areafield',areaOf[i],1,people.security||50);v.forEach((x,k)=>op('areafield',areaOf[i],3+k,x));
    const q=sum[f]=sum[f]||[0,0,0,0];v.forEach((x,k)=>q[k]+=x);q[3]++;const o=town[cityOf[i]]=town[cityOf[i]]||[0,0,0,0];v.forEach((x,k)=>o[k]+=x);o[3]++});
  {const L=Object.entries(town).map(([c,v])=>[P[c].n,...v]).sort((x,y)=>y[1]*4+y[2]-x[1]*4-x[2]),say=v=>`${v[0]} ${v[1]}/${v[2]}/${v[3]}(${v[4]}곳)`;console.log('살림 넉넉한 성',L.slice(0,6).map(say).join(' '));console.log('살림 가난한 성',L.slice(-6).map(say).join(' '));if(process.env.WEALTH)fs.writeFileSync(process.env.WEALTH,JSON.stringify(L))}
  for(const n in FN)if(sum[FN[n]])console.log('산출',n,'지역',sum[FN[n]][3],'금·군량·병사',sum[FN[n]].slice(0,3).join('/'),'| 원작 전체',(sum0[FN[n]]||[]).join('/'))}
// 이름
// 새 인물 전장: 이름 없는 항구는 가까운 성의 포구로, 여덟 자가 넘는 마을은 띄어쓰기를 뺀다
if(SET.cast){const got=new Set(P.map(p=>p.n)),fresh=(...L)=>{for(const n of L)if(!got.has(n)){got.add(n);return n}for(let k=2;;k++)if(!got.has(L[0]+k)){got.add(L[0]+k);return L[0]+k}};
  for(const p of P)if(p.k===PORT&&/^(새 항구|섬 나루)/.test(p.n)){const c=P.filter(q=>q.k===CITY).sort((x,y)=>hexDist(x.c,p.c)-hexDist(y.c,p.c))[0].n;p.n=/^섬/.test(p.n)?fresh(c+' 앞섬',c+' 먼섬',c+' 바깥섬'):fresh(c+' 포구',c+' 나루',c+' 갯벌')}}
for(const p of P)if(p.n.length>8)p.n=p.n.replace(/ /g,'');
for(const p of P)if(p.n.length>8)p.n=p.n.replace('쪽','');   // 스트라스부르동북
for(const p of P)if(p.n.length>8){const m=p.n.match(/^(.*?)((?:동북|서북|동남|서남|동|서|남|북)\d*)$/);if(m)p.n=m[1].slice(0,8-m[2].length)+m[2]}
const name=(target,n)=>{if(n.length>8)fail('이름이 김 '+n);for(let q=0;q<(n.length>4?4:2);q++)op('placename',target,q,((n.charCodeAt(q*2)||0)|(n.charCodeAt(q*2+1)||0)<<16)>>>0)};
P.forEach((p,i)=>{name(areaOf[i],p.n);if(num[i])name(65536+num[i],p.n)});
// 주: 가장 가까운 원작 성의 주를 따른다(state에 적은 성은 그 주). 원작 성도 적는다: basefound가 땅을 내준 성의 주로 바꾸므로(map1223-66, 진류가 「오월·양주」)
const home=i=>P[i].k===CITY?i:R.base[i],SPLIT=JSON.parse(fs.readFileSync(path.join(path.dirname(outFile),'plan.json'),'utf8')).provinces,stateOf={};   // preset_plan.js가 battle_provinces.js를 검사해 적어 둔 것(map1224-30)
if(SPLIT){SPLIT.forEach(r=>r.cities.forEach(n=>stateOf[n]=r.st));
  for(const r of SPLIT){const e=r.effect;op('geo',r.st,5,r.look);[e[0]||0,e[2]||0,e[1]||0,e[3]||0].forEach((v,k)=>op('geo',r.st,k+1,v));op('geo',r.st,0,r.need);ops.push(`text ${r.st} 11 ${r.name}`,`text ${r.st} 12 ${r.geo}`)}
  for(const i of cities)if(!tribal.has(i))op('cityprovince',num[i],0,stateOf[P[i].n]||fail('지방이 없는 성 '+P[i].n))}
else for(const i of cities)if(!tribal.has(i)){const j=cities.filter(j=>own[j]).sort((x,y)=>hexDist(P[x].c,P[i].c)-hexDist(P[y].c,P[i].c))[0];op('cityprovince',num[i],0,(SET.state||{})[P[i].n]||Z.cs[own[j]||Array.from({length:46},(_,k)=>k+1).sort((x,y)=>far(i,x)-far(i,y))[0]])}   // 원작 성이 하나도 없는 전장(한반도)은 원작 지도에서 가장 가까운 도시의 주
// 이민족의 이름·국호·깃발·족장. 국호 번호는 90부터
TRIBES.forEach((r,j)=>{const k=90+j,b=4101+(r.force-46)*20;if(r.word)ops.push(`text ${k} 8 ${r.word}`);if(r.word)op('forceset',r.force,2,k);if(r.word)op('flagletter',r.force,0,(r.letter.charCodeAt(0)|(6144+k)<<16)>>>0);if(r.lord)r.lord.forEach((v,q)=>v&&ops.push(`text ${b} ${[5,6,4][q]} ${v}`));
  // 외교(imjin1226-18): bond = {세력 이름 또는 이민족 번호: [우호도, 동맹 달]}. 우호 50 미만인 세력의 땅에만 쳐들어간다(2607E0). 동맹이면 서로의 땅을 지나고 수송도 이어진다
  for(const n in r.bond||{}){const f=FN[n]||(+n>=46&&+n<=50?+n:0);if(!f)fail('이민족의 외교에 없는 세력 '+n);const[v,m]=[].concat(r.bond[n],0);op('diplo',r.force,f,v);op('diplo',r.force,f|256,m)}});
// 조타(audit1226-24, src/river_castles.h): helm = {castles:[성 이름을 순서대로], helped:'이웃 성의 도움을 받는 성', closed:['그 강으로 가지 않을 성']}. 셋 다 없어도 된다. 적지 않으면 규칙이 고른다
if(SET.helm){const H=SET.helm,city=n=>{const i=at(n);if(P[i].k!==CITY)fail('조타 성은 성이어야 함 '+n);return num[i]};for(const k in H)if(!['castles','helped','closed'].includes(k))fail('helm에 없는 칸 '+k);
  if((H.castles||[]).length>60||new Set(H.castles||[]).size!==(H.castles||[]).length)fail('조타 성이 너무 많거나 겹침');if(H.helped&&H.castles&&!H.castles.includes(H.helped))fail('도움받는 성이 조타 성에 없음 '+H.helped);
  (H.castles||[]).forEach((n,k)=>op('river',city(n),0,k+1));if(H.helped)op('river',city(H.helped),1,1);for(const n of H.closed||[])op('river',city(n),2,1)}
// 중심인물의 충성과 친애(preset1227-1, battle_faith.js). 무장을 옮기고 군단을 세운 뒤에 적는다(옮기면 충성이 새로 정해진다)
{ const FAITH=require('./battle_faith.js')[id]||{},last=new Map();for(const o of ops){const w=o.split(' ');if(w[0]==='personmove')last.set(+w[1],+w[2]);if(w[0]==='personkill')last.set(+w[1],0)}
  const of=p=>last.get(p.id)??(p.status>=1&&p.status<=4?side(p):0),said=[];
  for(const f in FAITH){if(!FN[f])fail('battle_faith.js에 없는 세력 '+f);const lord=Z.people.find(p=>p.status===1&&side(p)===FN[f])||fail('군주를 못 찾음 '+f);let n=0;
    for(const w of FAITH[f]){const p=Z.people.find(p=>p.name===w&&of(p)===FN[f])||Z.people.find(p=>p.name.startsWith(w)&&of(p)===FN[f]);if(!p){said.push(w+'(이 전장에 없음)');continue}if(p.id===lord.id||p.status===1)continue;
      const L=p.like||[];if(!L.includes(lord.id)){const k=[0,1,2,3,4,5,6,7].find(k=>!L[k]);op('relation',p.id,k===undefined?7:k,lord.id)}op('personfield',p.id,5,120);n++}
    said.push(f+' '+n)}
  console.log('중심인물',said.join(' ')||'없음')}
// 거점 전법(preset1227-6): 원작의 거점이 쓰는 여덟 가지를 이웃과 겹치지 않게 하나씩. 관문은 원작 관문이 쓰는 넷. 이민족의 성은 원작대로 없다. tactic = {거점:번호}로 정할 수 있다
{ const ALL=[17,10,18,4,15,11,14,6],PASS=[10,11,14,4],got=new Map(),n={},spots=P.map((p,i)=>i).filter(i=>(P[i].k===CITY||P[i].k===GATE)&&!tribal.has(i)&&num[i]);for(const k in SET.tactic||{})got.set(at(k),SET.tactic[k]);
  const near=new Map(spots.map(i=>[i,spots.filter(j=>j!==i).sort((x,y)=>hexDist(P[x].c,P[i].c)-hexDist(P[y].c,P[i].c)).slice(0,4)]));
  for(const i of spots){if(!got.has(i)){const L=P[i].k===GATE?PASS:ALL,by=new Set(near.get(i).map(j=>got.get(j)));got.set(i,L.slice().sort((x,y)=>by.has(x)-by.has(y)||(n[x]||0)-(n[y]||0)||L.indexOf(x)-L.indexOf(y))[0])}n[got.get(i)]=(n[got.get(i)]||0)+1;if(!SET.asis||P[i].k===GATE)op('basefield',num[i],8,got.get(i))}
  console.log('거점 전법',spots.length+'곳',JSON.stringify(n))}
// 새 세력은 맨 끝에 선다(원작 독립 함수가 다 지은 게임을 바라므로, 편집기는 첫 newforce부터를 세력선택 화면에서 한다)
// 받을 세력 번호(원작 2AB710): 빈 번호 가운데 기본 군주가 그 무장인 것, 같은 혈통인 것, 없으면 38~45의 가장 큰 번호
{ const busy=new Set(Object.values(FN)),free=[];for(let f=1;f<=45;f++)if(!busy.has(f))free.push(f);
  for(const r of rises){const f=free.find(f=>Z.lords[f]===r.lead.id)||free.find(f=>Z.lords[f]===r.lead.clan)||free.filter(f=>f>=38).pop();if(!f)fail('빈 세력 번호가 없음');free.splice(free.indexOf(f),1);r.force=f;FN[r.who]=f;console.log('새 세력',r.who,'번호',f,r.city)}}
for(const r of rises){op('newforce',r.lead.id,num[r.i],r.color||0);for(const p of r.men)op('personmove',p.id,r.force,num[r.i])}
for(const r of rises){for(const[who,months]of r.ally||[]){op('diplo',r.force,FN[who],130);op('diplo',r.force,FN[who]|256,months)}const v={troops:r.troops||8000,morale:80,food:30000,gold:4000};for(const k in v)op('basefield',num[r.i],F[k],v[k])}
// 시나리오 고르기 화면에 크게 보이는 세 사람(map1225-11): star = [무장 셋], 뒤에 =번호를 붙이면 그 얼굴(원작 목록이 쓰는 나이 든 얼굴 2188 사마의, 2195 제갈량). 적지 않으면 바탕 시나리오의 얼굴이 남는다. 설명은 원작의 가장 긴 것(125자)까지만 상자에 들어간다
if(SET.intro.length>125)fail('설명이 김 '+SET.intro.length);
const faceOf=s=>{const[n,look]=s.split('='),q=Z.people.filter(p=>p.name===n),L=q.length?q:Z.people.filter(p=>p.name.startsWith(n)),mine=L.filter(p=>p.id>3000),id=L.length===1?L[0].id:mine.length===1?mine[0].id:0;if(!id)fail(`목록에 보일 무장이 없음 ${n} ${L.map(p=>p.name)}`);
  const set=ops.filter(o=>o.startsWith(`personfield ${id} 62 `)).pop();return look?+look:set?+set.split(' ')[3]:Z.people.find(p=>p.id===id).look[0]};
const n={};for(const o of ops){const w=o.slice(0,o.indexOf(' '));n[w]=(n[w]||0)+1}
fs.writeFileSync(outFile,['san14-scenario 2','name '+SET.title,'intro '+SET.intro,'base '+SET.base,'fact 0','basecheck '+Z.check,SET.year?'year '+SET.year:'',SET.month?'month '+SET.month:'',SET.shown?`yearshift 0 0 ${SET.shown-SET.year}`:'','faces '+(SET.star||fail('목록에 보일 무장 셋(star)이 없음')).map(faceOf).join(' '),...ops].filter(Boolean).join('\n')+'\n');fs.writeFileSync(outFile+'.json',JSON.stringify({forces:Object.fromEntries(Object.entries(FN).map(([k,v])=>[v,k])),places:P.map((p,i)=>({n:p.n,k:p.k,c:p.c,area:areaOf[i],num:num[i]||0,force:force[i],corps:corps.reduce((o,c)=>c.groups.reduce((o,g,k)=>g.list.includes(i)?k+1:o,o),1),home:num[p.k===CITY?i:R.base[i]]}))}));
console.log('작업',ops.length,JSON.stringify(n));const names=new Map(Z.people.map(p=>[p.id,p.name]));for(const f of[...new Set(force)].sort((x,y)=>x-y))console.log('무장',Object.keys(FN).find(k=>FN[k]===f)||'공백',cities.filter(i=>force[i]===f).map(i=>P[i].n+'('+[...where].filter(([,c])=>c===i).map(([p])=>names.get(p)).join(',')+')').join(' '));
