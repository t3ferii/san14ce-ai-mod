// asis 전장(원작 무장 그대로): 위의 셈 대신 무장·세력 작업 줄이 0이고 성마다 병사·금·군량이 바탕과 같은지 본다(더 엄하다)
// node tools/map_mock/battle_roll.js <전장 id> <결과.s14scn>: 세력마다 성·병사·금·군량·무장을 세고 지킬 것을 본다(map1224-77·78).
// 주인 있는 성에 무장이 없거나, 세력 평균이 성마다 5명보다 적거나, 병력 순서(order)가 틀리거나, 성이 모두 같은 병력이거나, DLC가 있어야 보이는 바탕·얼굴이 있으면 실패한다
const fs=require('fs'),[,,id,scn]=process.argv,SET=require('./battle_people.js')[id],D=JSON.parse(fs.readFileSync(scn+'.json','utf8')).places,byNum=new Map(D.filter(p=>p.num).map(p=>[p.num,p]));
const F={},who=new Map(),faces=[],gone=new Set();let base=0;
for(const l of fs.readFileSync(scn,'utf8').split('\n')){const[w,...a]=l.split(' '),n=a.map(Number);
  if(w==='base')base=n[0];else if(w==='basefield')(F[n[0]]=F[n[0]]||{})[n[1]]=n[2];else if(w==='personmove'){who.set(n[0],n[2]);gone.delete(n[0])}else if(w==='personfield'&&n[1]===62)faces.push(n[2])}
let bad=0;const say=m=>{bad++;console.log('틀림: '+m)};
// 원작 340E50이 본편이라고 답하는 시나리오. 얼굴 5000번대와 6215~6999는 추가 콘텐츠의 것이다(370FB0; 5106~5205는 예외지만 쓰지 않는다)
const own=n=>n>=1&&n<=9||n>=12&&n<=18||n>=21&&n<=28||n===30||n===31||n===34||n===35||n>=55&&n<=73;
if(!own(base))say(`바탕 ${base}번은 DLC 시나리오`);for(const f of new Set(faces))if(f>=5000&&f<6000||f>6214&&f<7000)say(`얼굴 ${f}번은 DLC의 것`);
const men={};for(const c of who.values())men[c]=(men[c]||0)+1;
if(SET.asis){const Z=JSON.parse(fs.readFileSync(require('path').join(require('path').dirname(scn),'base.json'),'utf8'));
  for(const l of fs.readFileSync(scn,'utf8').split('\n'))if(/^(person|ruler|revive|corps|diplo|forceset|palette|flagletter|newforce|forceabsorb|forceextinct|forcedisband|relation|treasure |trait)/.test(l)||/^text /.test(l)&&!/^text \d+ (11|12|14) /.test(l))say('원작을 그대로 두는 전장에 무장·세력 작업 줄: '+l);   // text 11·12는 지방, 14는 명승지의 이름
  const C=D.filter(p=>p.k===16);if(C.length!==51||new Set(C.map(p=>p.num)).size!==51)say('원작 성 51곳을 모두 쓰지 않음 '+C.length);
  for(const p of C){const z=Z.bases[p.num],v=F[p.num]||{};if(!z){say('원작에 없는 성 '+p.n);continue}if(v[0]!==z.troops||v[3]!==z.gold||v[4]!==z.food)say(`${p.n} 병사·금·군량이 바탕과 다름`);if((Z.force[p.num]||0)!==p.force)say(`${p.n} 주인이 바탕과 다름 ${Z.force[p.num]} / ${p.force}`)}
  console.log('원작 그대로: 성',C.length,'틀린 것',bad);process.exit(bad?1:0)}
const T={};for(const p of D.filter(p=>p.k===16&&p.force)){const t=T[p.force]=T[p.force]||{c:0,s:0,g:0,f:0,m:0,L:[]},v=F[p.num]||{};t.c++;t.s+=v[0]||0;t.g+=v[3]||0;t.f+=v[4]||0;t.m+=men[p.num]||0;t.L.push([p.n,v[0]||0,men[p.num]||0]);if(!men[p.num])say(p.n+'에 무장이 없음')}
module.exports=T;const names=JSON.parse(fs.readFileSync(scn+'.json','utf8')).forces||{},nm=f=>names[f]||f,all=Object.values(T).flatMap(t=>t.L.map(x=>x[1]));
for(const[f,t]of Object.entries(T).sort((x,y)=>y[1].s-x[1].s)){console.log(nm(f),`성 ${t.c} 병사 ${t.s} 금 ${t.g} 군량 ${t.f} 무장 ${t.m}(성마다 ${(t.m/t.c).toFixed(1)})`);if(t.m/t.c<5)say(nm(f)+'의 무장이 모자람')}
if(new Set(all).size<all.length/5)say('성의 병력이 거의 같음');
const at=n=>Object.entries(T).find(([f])=>names[f]===n);let last=null;for(const n of SET.order||[]){const x=at(n);if(!x){say('order의 세력이 없음 '+n);continue}if(last&&last[1].s<=x[1].s)say(`${names[last[0]]}의 병력이 ${n}보다 많아야 함`);last=x}
process.exitCode=bad?1:0;
