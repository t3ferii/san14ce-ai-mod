// 게임에서 볼 것(C:\SAN14Dev\게임확인_v19.1부터.md) 가운데 시나리오 파일에 이미 답이 있는 항목을 파일에서 읽어 답한다(사용자 2026-12-27 「내가 최소행동해서 다 알아볼 수 있게 메모리 감시하는건데」)
//   node tools/map_mock/game_facts.js [결과.json]     preset.py가 끝난 뒤 저장소 맨 위에서. 파일이 설치된 것과 같은지는 부르는 쪽이 견준다
// 인자는 땅 자료가 아니라 결과를 적을 파일이다. 이미 있는 파일이 이 도구의 결과가 아니면 덮지 않고 멈춘다(2026-12-29 world.json을 덮은 사고)
{const f=process.argv[2],q=require('fs');if(f&&q.existsSync(f)){let ok=false;try{const v=Object.values(JSON.parse(q.readFileSync(f,'utf8')));ok=v.length>0&&v.every(x=>x&&typeof x.ok==='boolean'&&typeof x.words==='string')}catch{}if(!ok){console.error('덮지 않음: '+f+'은 이 도구의 결과 파일이 아님');process.exit(2)}}}
const fs=require('fs'),a=require('./algo.js'),{NAMES,NB,hexDist}=Object.assign({NAMES:['','평지','가도','모래','습지','숲','밀림','독늪','저산','중산','고산','산길','여울','강','대하','마을','성','관문','항구','험산','절벽','급류','불가','불가','격류']},a);
const dir='build/development/presets/',memo={},W=id=>memo[id]||(memo[id]=(()=>{
  const plan=JSON.parse(fs.readFileSync(dir+id+'/plan.json')),J=JSON.parse(fs.readFileSync(dir+id+'/'+id+'.s14scn.json')),T=typeof plan.T==='string'?Buffer.from(plan.T,'base64'):plan.T,by=new Map(J.places.map((p,i)=>[p.n,Object.assign(p,{i})]));
  const lines=fs.readFileSync(dir+id+'/'+id+'.s14scn','utf8').split(/\r?\n/);
  // 「주인 없음」은 지역 번호로, 새로 서는 세력은 군주로 적힌 줄이 앞의 주인보다 나중이다
  const free=new Set,rise=[];for(const l of lines){let m;if(m=l.match(/^areaneutral (\d+) 0 1/))free.add(+m[1]);if(m=l.match(/^newforce (\d+) (\d+)/))rise.push(+m[2])}
  for(const p of J.places)if(free.has(p.area))p.force=0;
  return{id,plan,J,T,A:plan.A,lines,rise,at:n=>{const p=by.get(n);if(!p)throw Error(id+'에 '+n+' 없음');return p},has:n=>by.has(n),lord:n=>{const p=by.get(n);if(p.k===16&&rise.includes(p.num))return (plan.own[n]||"")+'(새 세력)';return p.force?J.forces[p.force]||'세력'+p.force:''}}})());
const KIND={15:'마을',16:'성',17:'관문',18:'항구'},out={};
const near=(w,n,r,ts)=>{const c=w.at(n).c;let k=0;for(let i=0;i<w.T.length;i++)if(ts.includes(w.T[i])&&hexDist(i,c)<=r)k++;return k};
const share=(w,n,r,ts)=>{const c=w.at(n).c;let k=0,m=0;for(let i=0;i<w.T.length;i++)if(hexDist(i,c)<=r){m++;if(ts.includes(w.T[i]))k++}return Math.round(100*k/m)};
const LAND=[1,2,3,4,5,6,7,8,9,10,11,12,13,15,16,17,18];   // 부대가 걷는 땅
const reach=(w,from,ok,shut=new Set)=>{const s=w.at(from).c,seen=new Set([s]),q=[s];for(const u of q)for(let k=0,v;k<6;k++)if(v=NB[u*6+k],v>=0&&!seen.has(v)&&!shut.has(v)&&ok(w.T[v])){seen.add(v);q.push(v)}return seen};
const walk=(w,a,b,cut=[])=>{const shut=new Set;for(const n of cut){const i=w.at(n).i;w.A.forEach((x,c)=>{if(x===i)shut.add(c)})}return reach(w,a,t=>LAND.includes(t),shut).has(w.at(b).c)};
const all=(w,k,...ns)=>ns.map(n=>[w.has(n)&&w.at(n).k===k,`${n} ${w.has(n)?KIND[w.at(n).k]:'없음'}`]);
const empty=(w,...ns)=>ns.map(n=>[w.has(n)&&!w.at(n).force,`${n} ${w.has(n)?w.lord(n)||'주인 없음':'없는 곳'}`]);
const owns=(w,n,f)=>[[w.has(n)&&w.lord(n).includes(f),`${n} ${w.has(n)?w.lord(n)||'주인 없음':'없는 곳'}`]];
const none=(w,...ns)=>ns.map(n=>[!w.has(n),`${n} ${w.has(n)?'있음':'없음'}`]);
const fact=(no,f)=>{try{const r=f();const bad=r.filter(x=>!x[0]);out[no]={ok:!bad.length,words:(bad.length?bad:r).map(x=>x[1]).join(', '),n:r.length}}catch(e){out[no]={ok:false,words:'읽지 못함: '+e.message}}};
module.exports={W,near,share,reach,walk,LAND};
if(require.main===module){
fact('1-6',()=>all(W('europe'),16,'리가','빌뉴스','민스크','르비우'));
fact('2-6',()=>{const w=W('imjin2');return[...['명량','견내량','노량'].map(n=>[near(w,n,8,[24])>=6,`${n} 8칸 안의 격류 ${near(w,n,8,[24])}칸`]),[w.at('우수영').c<w.at('명량').c,`명량 줄 ${w.at('명량').c/220|0}, 우수영 줄 ${w.at('우수영').c/220|0}`]]});
fact('2-8',()=>{const w=W('imjin2');return[...all(w,16,'갑산','북청','회령'),...all(w,17,'죽령','팔량치','탄현','후치령','무산령')]});
fact('3-4',()=>{const w=W('guandu'),v=share(w,'여남',8,[8,9,10,11,19]);return[[v>=20,`여남 8칸 안의 산 ${v}%`]]});
fact('3-3',()=>{const w=W('guandu'),r=require('./battle_people.js').guandu.rich,o=w.at('오소').i;return[['늠연','황지','광성','포읍','남연'].every(n=>w.has(n)&&hexDist(w.at(n).c,w.at('오소').c)<=9)&&[true,'오소 둘레 9칸 안에 다투는 고을 다섯 곳']||[false,'오소 둘레의 고을이 모자람'],[Object.values(r).filter(v=>v[1]>1).length===5,'다섯 고을의 군량이 두세 배'],[w.lord('오소').includes('원소'),'오소 '+w.lord('오소')]]});
fact('3-5',()=>empty(W('guandu'),'고시','곤양','장자','여음'));
fact('4-4',()=>empty(W('liao238'),'송막','백단'));
fact('4-2',()=>{const w=W('liao238');return[[near(w,'요대',12,[4,7])>0,`요대 12칸 안의 늪 ${near(w,'요대',12,[4,7])}칸`],[walk(w,'험독','양평'),'험독에서 양평까지 걸어감']]});
fact('5-1',()=>{const w=W('chibi'),d=hexDist(w.at('적벽').c,w.at('오림').c);return[[near(w,'적벽',15,[14])>=150,`적벽 15칸 안의 대하 ${near(w,'적벽',15,[14])}칸, 오림까지 ${d}칸`],...empty(w,'육구항','양자주','백라기'),...owns(w,'강하','유기'),[share(w,'여남',8,[8,9,10,11,19])>=20,`여남 8칸 안의 산 ${share(w,'여남',8,[8,9,10,11,19])}%`]]});
fact('5-2',()=>{const w=W('qishan');return[...empty(w,'남산','단산'),...owns(w,'상용','맹달'),...all(w,16,'진창')]});
fact('5-3',()=>{const w=W('wuzhang');return[[w.has('북원'),'북원 있음'],...owns(w,'상용','신의'),...owns(w,'유중','양추'),...owns(w,'성기','위')]});
fact('5-4',()=>{const w=W('luoyang');return[...all(w,16,'장자','고노'),...all(w,17,'호뢰관','이궐관'),[w.has('맹진'),'맹진 있음'],[w.has('오창'),'오창 있음']]});
fact('5-5',()=>{const w=W('liao246');return[...empty(w,'양맥곡','골천'),...empty(w,'읍루','오동성','휘발','우두','탄열')]});
fact('5-6',()=>{const w=W('samguk');return[...all(w,17,'대야성'),...['황산벌','탄현','관산성','살수','매소성'].map(n=>[w.has(n),n+(w.has(n)?' 있음':' 없음')]),...none(w,'야마토','축자','기비','나니와')]});
fact('5-7',()=>{const w=W('imjin');return[...['벽파진','고금도','거제도','가덕도'].map(n=>[w.has(n)||w.has(n.replace(/도$/,'')),n+(w.has(n)||w.has(n.replace(/도$/,''))?' 있음':' 없음')]),...none(w,'제주','제주도'),...owns(w,'연안','조선'),...owns(w,'안변','조선'),[walk(w,'동래성','대구')&&!walk(w,'동래성','대구',['작원관',...w.J.places.filter(p=>/조선|명|의병/.test(w.lord(p.n))).map(p=>p.n)]),'동래에서 대구로 가는 뭍길은 작원관 하나(돌아가려면 조선의 울산·안강을 먼저 뺏어야 함)']]});
for(const[k,v]of Object.entries(out))console.log(k,v.ok?'맞음':'다름',v.words);
if(process.argv[2])fs.writeFileSync(process.argv[2],JSON.stringify(out,null,1))}
