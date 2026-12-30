// 성 사이 길 검사(roads1228). node tools/map_mock/roads_check.js <world.json> <전장 id> [배치.json]   배치.json은 preset_plan.js의 결과. 없으면 스스로 만든다
//  험로: 관문을 거치지 않고 걸어서 넘을 수 있고, 산을 지나는 곳에 가도·산길이 없고, 고산·중산이 열두 칸 넘고(짧은 고개는 일곱 할), 관문 길보다 칸 수가 짧으며 값은 더 든다(dear:0이면 관문 길과 견주지 않는다)
//  이음: 이웃 성 사이(험로 빼고)에 맨 산만 여덟 칸 넘게 지나야 하는 짝이 스무 짝에 하나를 넘지 않는다
//  너비: 큰길에서 넓히지 않기로 한 자리를 뺀 칸의 아홉 할은 양옆이 걷기 쉬운 땅이다
//  빠르기: 직선 한 칸의 값 가운데값이 150(모두 가도) 가까이 내려가면 안 된다. 원작 256, 아래 끝 170
const fs=require('fs'),r=require('./battle_roads.js'),{NB,hexDist}=require('./algo.js'),{path,HILL,ROAD,COST,near}=r,[,,file,id,plan]=process.argv,N=48400;
let J=plan&&fs.existsSync(plan)&&JSON.parse(fs.readFileSync(plan,'utf8'));
if(!J){const o=require('path').join(require('os').tmpdir(),`roads_${id}_${process.pid}.json`);require('child_process').spawnSync(process.execPath,[__dirname+'/preset_plan.js',file,id,o]);J=JSON.parse(fs.readFileSync(o,'utf8'));fs.unlinkSync(o)}
const T=J.T,R={places:J.places},D=r.ROADS[id],at=Object.fromEntries(J.places.map(p=>[p.n,p.c])),shut=r.gateShut(R),wild=new Set(D?r.barred(D):[]);
let bad=0;const say=(x,s)=>{if(x)bad++;console.log((x?'  어김 ':'       ')+s)},med=(v,p=.5)=>{v=[...v].sort((x,y)=>x-y);return v[Math.min(v.length-1,v.length*p|0)]||0};
if(!D){console.log('  어김 battle_roads.js에 없는 전장 '+id);process.exit(1)}
for(const w of D.wild||[]){const x=at[w.from],y=at[w.to];if(x===undefined||y===undefined){say(1,`험로 ${w.name}: 없는 거점`);continue}
  const g=path(T,x,y,shut),o=path(T,x,y,null,h=>HILL(T[h])?3:1);if(!g){say(1,`험로 ${w.name}: 걸어서 넘을 수 없음`);continue}
  const mid=g.L.filter(h=>hexDist(h,x)>5&&hexDist(h,y)>5),rough=mid.filter(h=>{const L=near(h,3);return L.filter(n=>T[n]>=8&&T[n]<=11).length>=L.length*.5}),road=rough.filter(h=>ROAD(T[h])).length,high=mid.filter(h=>T[h]===9||T[h]===10).length;
  say(road>2||high<Math.min(12,mid.length*.7)||w.dear!==0&&(!o||g.c<=o.c||g.L.length>=o.L.length),`험로 ${w.name} ${w.from}→${w.to}: ${g.L.length}칸 값 ${g.c}, 산을 지나는 곳의 길 ${road}칸, 고산·중산 ${high}칸${w.dear===0?'':`, 관문 길 ${o?o.L.length+'칸 값 '+o.c:'없음'}`}`)}
const P=r.pairs(R),bare=[],cost=[],flat=[];for(const[x,y]of P){if(wild.has(x.n+'|'+y.n))continue;const g=path(T,x.c,y.c);if(!g)continue;cost.push(g.c/hexDist(x.c,y.c));let run=0,most=0,f=0,n=0;for(const h of g.L){run=HILL(T[h])?run+1:0;most=Math.max(most,run);if(hexDist(h,x.c)>3&&hexDist(h,y.c)>3)for(const m of near(h,2))if(T[m]!==14&&T[m]!==24){n++;if(T[m]>=1&&T[m]<=5||T[m]===12||T[m]>=15&&T[m]<=18)f++}}if(n)flat.push(f/n);if(most>=8)bare.push(`${x.n}-${y.n} ${most}`)}
say(bare.length>P.length/20,`맨 산을 여덟 칸 넘게 지나는 이웃 성 ${bare.length} / ${P.length}: ${bare.join(', ')}`);
say(med(cost)<170,`직선 한 칸의 값 가운데 ${med(cost).toFixed(0)} · 열에 아홉 ${med(cost,.9).toFixed(0)} (원작 256 · 501), 길 둘레 두 칸의 평탄한 땅 ${(med(flat)*100).toFixed(0)}% (원작 79%)`);
if(J.roads){const c=J.roads.wide;say(c.of&&c.ok<c.of*.9,`큰길 너비: 세 줄 ${c.ok}/${c.of}칸, 큰길 ${J.roads.ways.length}구간, 고친 칸 큰길 ${J.roads.big}·보통 ${J.roads.plain}·낮춘 산 ${J.roads.soft}·험로 ${J.roads.wild}${J.roads.open?'·연 산줄기 '+J.roads.open:''}`);if(J.roads.skip.length)console.log('       그대로 둔 짝: '+J.roads.skip.join(', '))}
console.log('어긴 것 '+bad);process.exitCode=bad?1:0;
