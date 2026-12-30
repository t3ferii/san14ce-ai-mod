// 세력의 군단(imjin1226-48). battle_people.js의 corps = {세력: [[군단장, 앉을 성, 꼭 맡을 성…], …]}. 제1군단은 군주의 것이라 적지 않는다. 군주가 꼭 맡을 성은 ['군주', 성…]으로 적는다. 적지 않은 성은 이웃을 따라 고르게 나눈다.
// 원작 시나리오 28개를 센 기준(성이 4곳 이상인 세력만): 1~3곳 = 모두 한 군단(35곳에 하나만 예외), 4곳 = 반반, 5~8곳 = 2, 9~13곳 = 3, 16~19곳 = 4, 20~21곳 = 5, 27곳 = 7.
// 군단 하나가 성을 4곳 안팎(2~5곳) 맡고, 군단장은 이름난 장수이며 자기 군단의 성에 산다(97명 중 96명).
// node tools/map_mock/battle_corps.js <world.json> [전장 id…]: 나눈 모양과 어김을 적는다
const CITY=16,MAX=8,want=n=>n<5?1:n<9?2:n<15?3:n<20?4:n<24?5:n<29?6:n<34?7:8;
// P 거점들, R {adj,base}, own(i) = 성 i의 세력 이름(없으면 빈 값), skip = 군단에 넣지 않을 성(이민족, 새로 서는 세력의 성)
function groups(P,R,own,SET,skip,hexDist,fail){
  const city=P.map((p,i)=>i).filter(i=>P[i].k===CITY&&!skip.has(i)),at=n=>{const i=city.find(i=>P[i].n===n);if(i===undefined)fail('군단: 없는 성 '+n);return i};
  const near=new Map(city.map(i=>[i,new Set()])),home=i=>P[i].k===CITY?i:R.base[i];R.adj.forEach((L,x)=>{for(const y of L){const a=home(x),b=home(y);if(a!==b&&near.has(a)&&near.has(b)){near.get(a).add(b);near.get(b).add(a)}}});
  const out=[];
  for(const[f,L]of Object.entries(SET.corps||{})){
    const mine=city.filter(i=>own(i)===f),seat=SET.seat&&SET.seat[f];if(!mine.length||!seat)fail('군단: 성이 없는 세력 '+f);if(L.filter(x=>x[0]!=='군주').length+1>MAX)fail('군단이 8개를 넘음 '+f);
    const lord=L.find(x=>x[0]==='군주')||['군주'],G=[{lord:true,seat:at(seat),list:[seat,...lord.slice(1)].map(at)},...L.filter(x=>x!==lord).map(([who,c,...more])=>({who,seat:at(c),list:[c,...more].map(at)}))],took=new Map();
    for(const g of G)for(const i of g.list){if(own(i)!==f)fail(`군단: ${P[i].n}은(는) ${f}의 성이 아님`);if(took.has(i))fail('군단: 두 번 적은 성 '+P[i].n);took.set(i,g)}
    // 가장 작은 군단부터 이웃한 성을 하나씩 받는다. 이웃한 성이 없으면 남은 성 가운데 가장 가까운 군단이 받는다
    for(let left=mine.filter(i=>!took.has(i));left.length;left=mine.filter(i=>!took.has(i))){
      let pick=null;for(const g of G.slice().sort((x,y)=>x.list.length-y.list.length||G.indexOf(x)-G.indexOf(y))){const L=left.filter(i=>g.list.some(j=>near.get(i).has(j)));if(L.length){pick=[g,L.sort((x,y)=>hexDist(P[x].c,P[g.seat].c)-hexDist(P[y].c,P[g.seat].c)||x-y)[0]];break}}
      if(!pick){const c=[];for(const i of left)for(const g of G)c.push([Math.min(...g.list.map(j=>hexDist(P[i].c,P[j].c))),g,i]);c.sort((x,y)=>x[0]-y[0]);pick=[c[0][1],c[0][2]]}
      pick[0].list.push(pick[1]);took.set(pick[1],pick[0])}
    // 두 곳 넘게 차이가 나면 큰 군단의 가장자리 성을 이웃한 작은 군단에 넘긴다(넘겨준 군단이 둘로 끊기지 않을 때만)
    const whole=(g,out)=>{const L=g.list.filter(i=>i!==out),seen=new Set([L[0]]),q=[L[0]];while(q.length)for(const y of near.get(q.pop()))if(L.includes(y)&&!seen.has(y)){seen.add(y);q.push(y)}return seen.size===L.length},fixed=new Set([seat,...L.flatMap(x=>x.slice(1))].map(at));
    for(let n=0;n<200;n++){const c=[];for(const x of G)for(const y of G)if(x.list.length-y.list.length>=2)for(const i of x.list)if(!fixed.has(i)&&y.list.some(j=>near.get(i).has(j))&&whole(x,i))c.push([y.list.length-x.list.length,hexDist(P[i].c,P[y.seat].c)-hexDist(P[i].c,P[x.seat].c),x,y,i]);
      if(!c.length)break;c.sort((p,q)=>p[0]-q[0]||p[1]-q[1]||p[4]-q[4]);const[,,x,y,i]=c[0];x.list.splice(x.list.indexOf(i),1);y.list.push(i)}
    out.push({force:f,groups:G})}
  return out}
// 원작 기준과 견준다
function judge(P,R,own,SET,skip,made){
  const bad=[],count={};P.forEach((p,i)=>{if(p.k===CITY&&!skip.has(i)&&own(i))count[own(i)]=(count[own(i)]||0)+1});
  for(const[f,n]of Object.entries(count)){const g=(made.find(x=>x.force===f)||{groups:[0]}).groups.length,w=want(n);if(Math.abs(g-w)>1||(g===1)!==(w===1)&&n!==4)bad.push(`${f} 성 ${n}곳에 군단 ${g}개(원작이면 ${w})`)}
  for(const{force,groups}of made)for(const g of groups){if(g.list.length>6)bad.push(`${force} ${g.who||'군주'}의 군단이 성 ${g.list.length}곳`);if(g.list.length<2&&!g.lord)bad.push(`${force} ${g.who}의 군단이 성 하나`)}
  return bad}
module.exports={groups,judge,want};
if(require.main===module){
  const fs=require('fs'),a=require('./algo.js'),PEOPLE=require('./battle_people.js'),[,,world,...ids]=process.argv,b64=s=>new Uint8Array(Buffer.from(s,'base64')),J=JSON.parse(fs.readFileSync(world,'utf8')),open=J=>({...J,t:b64(J.t),rim:b64(J.rim),e:b64(J.e),a0:J.a0?new Uint16Array(b64(J.a0).buffer):new Uint16Array(48400),nw:J.new,jp:b64(J.jp||'')}),W=open(J);
  if(J.fl)W.fl=open(J.fl);if(J.eu)W.eu=open(J.eu);for(const k of a.LANDS)if(J[k])W[k]=open(J[k]);let all=0;
  for(const B of a.BATTLES){const SET=PEOPLE[B.id];if(!SET||ids.length&&!ids.includes(B.id))continue;const R=a.enlarge(W,B,B.k),P=R.places,empty=new Set(SET.empty||[]),skip=new Set(P.map((p,i)=>i).filter(i=>(SET.rise||[]).some(r=>r.city===P[i].n)||(SET.tribes||[]).some(r=>r.city===P[i].n)));
    const own=i=>empty.has(P[i].n)?'':SET.own&&SET.own[P[i].n]||R.force[i]||'',made=groups(P,R,own,SET,skip,a.hexDist,m=>{throw new Error(B.id+' '+m)}),bad=judge(P,R,own,SET,skip,made);all+=bad.length;
    console.log('== '+B.id);for(const{force,groups}of made)for(const g of groups)console.log(`  ${force} ${g.who||'군주'} ${g.list.length}: ${g.list.map(i=>P[i].n).join(' ')}`);for(const m of bad)console.log('  어김 '+m)}
  console.log('군단 어김 '+all);process.exitCode=all?1:0}
