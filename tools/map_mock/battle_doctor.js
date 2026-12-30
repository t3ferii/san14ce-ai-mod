// 전장을 고친 뒤 한 번에 점검한다(imjin1226-47·51). 만들기 전에 이것이 0이어야 preset.py를 돌린다
//   node tools/map_mock/battle_doctor.js <world.json> <전장 id | all> […]      결과 폴더: build/development/doctor/<id>/*.txt
// 등록: 새 전장을 더할 때 id를 적어야 하는 표에 모두 적었는가. 꼭 있어야 하는 표가 없으면 ✗, 없으면 그 내용이 조용히 빠지는 표는 알림(2026-12-26: 살림 표가 없는데 「모두 맞음」이 나오고 만들기가 까닭 모를 오류로 멈췄다)
// 이름: 세력·주인 없는 거점·산출·군단이 가리키는 거점이 새 배치에 있는가(땅을 바꾸면 이름이 달라진다: 육구 → 육구항)
// 규칙 check.js · 땅 land_check.js · 진군로 history_check.js · 배치와 지방 preset_plan.js · 흩어짐 spread_check.js · 군단 battle_corps.js · 포위점령 encircle_check.js · 관문의 양쪽 gate_check.js · 싸움터 famous_check.js(알림만) · 원작의 모양 shape_check.js(지금은 알림만)
const fs=require('fs'),path=require('path'),{spawnSync}=require('child_process'),[,,world,...ids]=process.argv,ROOT=path.resolve(__dirname,'../..'),PEOPLE=require('./battle_people.js'),a=require('./algo.js');
const LORE='C:/SAN14Dev/legacy_sc',lore=fs.existsSync(LORE)?fs.readdirSync(LORE).filter(f=>/조사\.md$/.test(f)):[];
const BOOK={chuhan:'초한지',america:'북아메리카',hannibal:'한니발-역사',guandu:'관도',guandu2:'관도',hefei215:'합비',hebei202:'하북쟁란',hebei199:'하북쟁란',luoyang:'반동탁',chibi:'적벽',yiling:'이릉-양번',qishan:'제갈량',wuzhang:'오장원',liao238:'사마의',liao246:'관구검',goguryeo:'고구려-중원',samguk:'삼국과-가야',imjin:'임진왜란',imjin2:'임진왜란',europe:'유럽'};
// [파일, 무엇, 꼭?]
const TABLES=[['battle_provinces.js','지방·지역이점',1],['battle_wealth.js','성마다의 살림',1],['battle_scenic.js','명승지(BOOK)',1],['battle_fields.js','격전지 둘레'],['battle_terrain.js','땅 새기기'],['battle_roads.js','성 사이 길의 세 등급',1],['battle_gear.js','명마·명품'],['cast_han.js','주인공 세력의 새 무장'],['history_check.js','역사 진군로(WAYS)'],['battle_doctor.js','조사 문서(BOOK)'],['../scenario_packs.py','배포 묶음(BATTLES)'],['../library_build.py','자료실 차례(ORDER)'],['cast_numbers.js','공개한 새 무장의 차례(공개한 뒤에 적음)']].map(([f,n,must])=>({f,n,must,s:fs.readFileSync(path.join(__dirname,f),'utf8')}));
const listed=(t,id)=>new RegExp(t.f.endsWith('.py')?`['"]${id}['"]`:`(?:^|[\\s{,])${id}:`).test(t.s);
const known=a.BATTLES.map(b=>b.id),lost=ids.filter(i=>i!=='all'&&!(known.includes(i)&&PEOPLE[i]));
if(!ids.length||lost.length){console.log(ids.length?lost.map(i=>`모르는 전장 ${i}: ${known.includes(i)?'battle_people.js':'algo.js의 BATTLES'}에 없음`).join('\n'):'battle_doctor.js <world.json> <전장 id | all> …');process.exit(2)}
let sick=0;
for(const B of a.BATTLES.filter(b=>PEOPLE[b.id]&&(ids.includes('all')||ids.includes(b.id)))) {
  const id=B.id,D=path.join(ROOT,'build/development/doctor',id);fs.mkdirSync(D,{recursive:true});
  const run=(file,...args)=>{const r=spawnSync(process.execPath,[path.join(__dirname,file),...args],{encoding:'utf8',maxBuffer:1e9,cwd:ROOT}),t=(r.stdout||'')+(r.stderr||'');fs.writeFileSync(path.join(D,file.replace('.js','.txt')),t);return{bad:r.status!==0,t}},plan=path.join(D,'plan.json');
  const P=PEOPLE[id],out=[],say=(n,bad,t)=>{out.push(`${n} ${bad?'✗':'○'}`);if(bad){sick++;console.log(`  [${id}] ${n}: `+t.split(/\r?\n/).filter(l=>/어김|어긴|틀림|갇히|한 곳:|6곳 넘게|없는|Error|떨어진|한쪽이|✗/.test(l)&&!/(?:어김|어긴 것|어긴 진군로|자리) 0\b/.test(l)).slice(0,8).join('\n      ').slice(0,1200))}};
  console.log('■ '+id);
  const gone=TABLES.filter(t=>!listed(t,id)&&!(t.f==='cast_han.js'&&PEOPLE[id].cast)),must=[...gone.filter(t=>t.must).map(t=>`${t.f} ${t.n}`),...['base','title','intro','star'].filter(k=>!PEOPLE[id][k]).map(k=>'battle_people.js '+k)],soft=gone.filter(t=>!t.must);
  say('등록',must.length,'없는 표: '+must.join(', '));if(soft.length)console.log('  알림(표에 없어서 그 내용이 빠짐): '+soft.map(t=>`${t.f.replace('../','tools/')} ${t.n}`).join(', '));
  const place=run('preset_plan.js',world,id,plan);
  if(!fs.existsSync(plan)){say('배치',true,place.t);continue}
  const J=JSON.parse(fs.readFileSync(plan,'utf8')),N=new Set(J.places.map(p=>p.n)),C=new Set(J.places.filter(p=>p.k===16).map(p=>p.n)),no=[],ask=(what,L,S)=>{for(const n of L)if(!S.has(n))no.push(what+' '+n)};
  ask('nobody',P.nobody||[],N);ask('rich',Object.keys(P.rich||{}),N);ask('empty',P.empty||[],C);ask('own',Object.keys(P.own||{}),N);ask('troops',Object.keys(P.troops||{}),N);ask('seat',Object.values(P.seat||{}),C);
  for(const r of[...(P.rise||[]),...(P.tribes||[])])ask('rise·tribes',[r.city],N);for(const L of Object.values(P.corps||{}))for(const[,...c]of L)ask('corps',c,C);if(P.emperor)ask('emperor',[P.emperor.city],C);
  say('이름',no.length,'없는 거점: '+no.join(', '));say('배치·지방',place.bad,place.t);
  for(const[n,f,...x]of[['규칙','check.js',world,id],['땅','land_check.js',world,id],['진군로','history_check.js',world,id],['흩어짐','spread_check.js',plan],['군단','battle_corps.js',world,id],['포위점령','encircle_check.js',world,id],['길','roads_check.js',world,id,plan],['관문','gate_check.js',world,id]]){const r=run(f,...x);if(f==='history_check.js'&&soft.some(t=>t.f===f)&&!r.bad)out.push(n+' 안 잼');else say(n,r.bad,r.t)}
  const book=lore.find(f=>BOOK[id]&&f.includes(BOOK[id]));if(book){const r=run('famous_check.js',plan,path.join(LORE,book)),L=r.t.split(/\r?\n/).filter(Boolean);console.log('  싸움터 알림: '+(L[L.length-1]||'').slice(0,200))}
  {const r=run('shape_check.js',world,id);say('원작 모양',r.bad,r.t.split(/\r?\n/).filter(l=>/✗|못 잼/.test(l)).map(l=>l.slice(0,260)).join('\n'))}   // mapfix1230
  console.log('  '+out.join(' · '));
}
console.log(sick?`고칠 것 ${sick}`:'모두 맞음');process.exitCode=sick?1:0;
