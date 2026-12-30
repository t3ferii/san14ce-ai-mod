// 수송대가 가는 길(imjin1226-17): 자기·동맹 땅만 지난다. 이민족 성의 땅은 컴퓨터가 뺏지 못해 끝까지 막힌다. 격류는 몽충부터 지난다.
// node tools/map_mock/supply_route.js <전장 id> <세력 번호> <출발 성,…> <도착 성,…>   preset.py 뒤, 저장소 맨 위에서. PLAN=<시안 json>이면 엔진 전 시안
// OUT=<파일>이면 march_view.js가 그릴 길도 적는다
// 줄마다: 지금 갈 수 있나, 아니면 먼저 뺏어야 할 가장 적은 땅과 그때의 길. 비용은 칸 비용 / 기동(뭍 12, 배 10)
const fs=require('fs'),path=require('path'),[,,id,me,from,to]=process.argv,dir=path.join('build/development/presets',id),J=JSON.parse(fs.readFileSync(path.join(dir,id+'.s14scn.json'),'utf8')),plan=JSON.parse(fs.readFileSync(process.env.PLAN||path.join(dir,'plan.json'),'utf8'));
const T=typeof plan.T==='string'?Buffer.from(plan.T,'base64'):plan.T,A=plan.A,N=J.places.map(p=>p.n),lord=J.places.map(p=>p.force||0),kind=J.places.map(p=>p.k),{NB}=require('./algo.js'),C=[0,225,150,300,375,450,525,750,450,525,600,375,375,450,300,150,150,150,150,0,0,0,0,0,300];
if(process.env.CUT){const[x0,y0,x1,y1]=process.env.CUT.split(',').map(Number);for(let y=y0;y<=y1;y++)for(let x=x0;x<=x1;x++)if([14,24].includes(T[y*220+x]))T[y*220+x]=21}   // CUT=x0,y0,x1,y1: 그 네모의 바다를 막아 본다
const pals=new Set([+me]);for(const l of fs.readFileSync(path.join(dir,id+'.s14scn'),'utf8').split('\n')){const m=l.match(/^diplo (\d+) (\d+) (\d+)/);if(m&&+m[2]>>8===1&&+m[3]>0){if(+m[1]===+me)pals.add(+m[2]&255);if((+m[2]&255)===+me)pals.add(+m[1])}}
const wall=i=>lord[i]>=46&&lord[i]<=50&&kind[i]===16,sea=t=>t===14||t===24;
// 값 = 새로 뺏을 땅의 수 * 크게 + 비용. 땅 하나는 들어설 때 한 번 센다(되돌아 나오는 길은 가장 싼 길에 없다)
function route(s,e,{strong=false,land=true,free=false}={}){const d=new Map(),pr=new Map(),B=[],put=(v,h)=>{const k=Math.floor(v/20);(B[k]||(B[k]=[])).push(h)},src=J.places[s].c;d.set(src,0);put(0,src);
  for(let k=0;k<B.length;k++)if(B[k])for(let i=0;i<B[k].length;i++){const h=B[k][i],v=d.get(h);if(Math.floor(v/20)!==k)continue;if(h===J.places[e].c){const L=[h];while(pr.has(L[L.length-1]))L.push(pr.get(L[L.length-1]));return{v,L:L.reverse()}}
    for(let j=0;j<6;j++){const n=NB[h*6+j];if(n<0)continue;const t=T[n],a=A[n];if(!C[t]||a<0||t===24&&!strong||wall(a)||!land&&!sea(t)&&a!==s&&a!==e&&kind[a]!==18)continue;if(t===16&&a!==s&&a!==e&&!pals.has(lord[a]))continue;
      const w=v+C[t]/(sea(t)?10:12)+(a!==A[h]&&!pals.has(lord[a])&&!free?100000:0);if(!d.has(n)||w<d.get(n)){d.set(n,w);pr.set(n,h);put(w,n)}}}return null}
const uniq=L=>{const r=[];for(const h of L){const a=A[h];if(a>=0&&r[r.length-1]!==a)r.push(a)}return r},tell=(m,R)=>{if(!R)return console.log('   ',m,'길 없음');const u=uniq(R.L),take=u.filter(a=>!pals.has(lord[a])),w=R.L.filter(h=>sea(T[h])).length;console.log(`    ${m} ${take.length?'먼저 뺏을 땅 '+take.length+'곳':'지금 바로'} | 비용 ${Math.round(R.v%100000)} 칸 ${R.L.length} 바다 ${w} | ${u.map(a=>N[a]+(pals.has(lord[a])?'':'*')).join('>')}`)};
const keep=[],no=i=>process.env.PLAN?i+1:J.places[i].area;for(const f of from.split(','))for(const t of to.split(',')){const s=N.indexOf(f),e=N.indexOf(t);console.log(`${f} → ${t}`);tell('가장 적게 뺏고',route(s,e));tell('격류를 지나는 배',route(s,e,{strong:true}));tell('다 뺏은 뒤(안택선)',route(s,e,{free:true}));tell('다 뺏은 뒤(몽충)',route(s,e,{free:true,strong:true}));
  for(const[n,o]of[['지금의 배(안택선)',{}],['센 배(격류를 지남)',{strong:true}]]){const R=route(s,e,o);if(R){const u=uniq(R.L);keep.push({from:no(s),to:no(e),n,c:R.L,w:u.map(no),take:u.filter(a=>!pals.has(lord[a])).map(no)})}}}
if(process.env.OUT)fs.writeFileSync(process.env.OUT,JSON.stringify(keep));
