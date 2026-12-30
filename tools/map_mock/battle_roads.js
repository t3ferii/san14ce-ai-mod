// 성 사이 길을 세 등급으로 고친다(roads1228, 사용자 2026-12-28 「산길이나 가도 연결이 너무 없지 않아? … 성과성사이가 이정도로 답답하진 않아」,
// 「확대전장은 산길이나 가도 세줄로 만들어도 되지 않아?」, 「등애루트나 위연의 자오곡계책이나 이런데는 산길이 생기면 안되지 않나?」).
//   큰길 = 가운데 가도, 양옆이 산이면 낮은 평지(통로는 세 칸 폭, 길로 보이는 것은 한 줄. 산길 세 줄은 길이 아니라 넓은 띠로 보였다: mapfix1230, 사용자 2026-12-30 승인)   보통 길 = 한 줄, 양옆의 산을 군데군데 평지로 낮춤   험로 = 길 없음. 걸을 수 있는 고산만
// 거점과 영역이 모두 정해진 뒤(trimLinks 다음, battle_block.gaps 앞)에 걸을 수 있는 칸끼리만 바꾼다. 그래서 거점·이웃·영역·이름은 바뀌지 않는다.
// 전장마다 적는 것:
//   big    세 칸 폭으로 할 길(거점 차례). 적지 않으면 history_check.js의 뭍길과 BATTLES의 flow·routes. more = 거기에 더할 길
//   thin   한 칸 폭으로 둘 곳 [거점,반지름]: 좁다는 것이 그 자리의 뜻인 골짜기
//   wild   험로 {from,to,gate}: from에서 to로 관문을 거치지 않고 넘는 산. open:1 = 산줄기가 막고 있으면 고산으로 연다. dear = 관문 길보다 비싸야 하는가(기본 예)
//   raw    고치지 않을 두 성의 짝: 관문을 거치지 않는 산길이 없어야 하는 곳   light·hill 표의 풀이를 본다
//   calm   길을 고치지 않을 성: 이 성들 사이와 여기에 닿는 길은 그대로 둔다(뭍 보급이 어려워야 하는 곳)
const ROADS={
 // light: 평야가 넓은 전장. 보통 길은 산을 지나는 칸만 고친다(들판까지 가도로 덮으면 부대가 원작보다 너무 빨라진다)
 guandu2:{light:1},
//<hefei>
 hefei215:{light:1},
//</hefei>
 // 노룡새와 연나라 장성은 관문으로만 지난다(사용자 「노룡새루트가 아니면 … 멸망 못시키는」)
 hebei202:{light:1,raw:[["비여","평강"],["비여","도하"],["평강","탄한산"],["어양","평강"]]},
 hebei199:{light:1,raw:[["비여","평강"],["비여","도하"],["평강","탄한산"],["어양","평강"]]},
 yiling:{thin:[["자귀",6]]},
 guandu:{light:1,more:[["업","평원"]]},luoyang:{light:1},chibi:{light:1},
 qishan:{thin:[['가정',9],['기곡',5]],raw:[['흥세','호현'],['흥세','주질'],['흥세','태현']],wild:[{name:'자오곡',from:'흥세',to:'장안'},{name:'등애의 길',from:'음평',to:'강도',dear:0}]},
 wuzhang:{thin:[['목문',7],['오장원',8]],raw:[['흥세','호현'],['흥세','주질'],['기곡','고도']],wild:[{name:'자오곡',from:'낙성',to:'장안',open:1},{name:'등애의 길',from:'음평',to:'강도',dear:0}]},
 liao238:{light:1},liao246:{light:1,thin:[['양맥',8]]},
//<chuhan>
chuhan:{big:[['남정','고도','산관','진창','호치','폐구','함양','역양'],['역양','임진'],['포판','안읍','평양'],['안읍','야왕','수무'],['역양','함곡관','섬','낙양','형양','대량','외황','수양','팽성'],['함양','요관','무관','완','양적'],['팽성','노','박양','임치'],['조가','한단','양국','정형']],raw:[['서성','함양'],['서성','폐구'],['성고','역양'],['남정','폐구'],['남정','함양'],['성고','함양'],['성고','폐구'],['남정','호치']]},
//</chuhan>
//<america>
america:{light:1},
//</america>
//<hannibal>
hannibal:{},
//</hannibal>
 goguryeo:{big:[['평양성','오골성','요동성'],['평양성','국내성','신성','요동성'],['요동성','유성','임유관','북평','탁군'],['요동성','안시성','비사성'],['탁군','낙수','평원'],['태원','서하','하동'],['낙양','호뢰관','형양','동군'],['낙양','홍농','동관','장안'],['형양','양군','팽성','산양','강도'],['평양성','한성','북한산성'],['금성','죽령','국원','북한산성'],['사비','완산','발라'],['완산','팔량치','대야성','금성'],['마읍','태원'],['평양성','비열홀','하슬라']]},
 samguk:{big:[['국내성','평양성','수곡성','관미성','위례성'],['국내성','남소성','신성','현도성','요동성'],['요동성','도하','임유관','영지','계','중산','업'],['도하','용성'],['평양성','안주성','박작성'],['국내성','개마','옥저','비열홀'],['위례성','국원'],['국원','죽령','고타','금성'],['국원','계립령','사벌','금성'],['위례성','웅진','완산','고사부리','발라'],['금성','금관가야']]},
 // 임진왜란: 일본군의 뭍 보급은 어려워야 한다(사용자 2026-12-25). 경상도와 충주의 길은 넓히지도 새로 내지도 않는다(동래성만 두면 한성까지의 값이 9% 싸진다: supply_route.js)
 imjin:{hill:.4,calm:['동래성','대구','경주','상주','안동','충주','합천'],big:[['한성','개성','황주','평양성','안주','의주','봉황성','요양'],['나주','전주','공주','독산성','한성'],['한성','철령관','안변','함흥','단천','길주','경성'],['요양','광녕','영원위','산해관','영평부','제남'],['하카타','구마모토'],['교토','오사카']]},
 imjin2:{hill:.4,calm:['동래성','대구','창원','울산','경주','상주','안동','충주','합천'],big:[['한성','개성','자비령','평양성','안주','의주','수암','요양'],['나주','담양','전주','공주','독산성','한성'],['한성','철원','철령관','함흥','북청','길주','회령'],['요양','금주위'],['순천','남원','전주'],['하카타','구마모토'],['교토','오사카']]},
 europe:{big:[['파리','스트라스부르','프랑크푸르트','라이프치히','베를린'],['파리','랭스','쾰른','하노버','베를린','포즈난','바르샤바'],['파리','오를레앙','보르도'],['사라고사','마드리드','세비야'],['빈','부다페스트','베오그라드','소피아','이스탄불'],['밀라노','피렌체','로마','나폴리'],['이스탄불','앙카라'],['바르샤바','민스크']]}};
const S=220,N=S*S,a=require('./algo.js'),{NB,hexDist}=a;
const COST=[0,225,150,300,375,450,525,750,450,525,600,375,375,450,300,150,150,150,150,0,0,0,0,0,300];   // 원작 fixdata의 이동 비용
const HILL=t=>t===6||t>=8&&t<=10,ROAD=t=>t===2||t===11,FOOT=t=>t>=1&&t<=13||t>=15&&t<=17;
const near=(h,r)=>{const L=[h],s=new Set(L);let q=[h];while(r-->0){const z=[];for(const c of q)for(let j=0;j<6;j++){const n=NB[c*6+j];if(n>=0&&!s.has(n)){s.add(n);L.push(n);z.push(n)}}q=z}return L};
const patch=(h,s)=>{const x=h%S,y=h/S|0,f=(u,v)=>{let k=Math.imul(u*374761393+v*668265263+s*69069|0,1274126177);k^=k>>>13;return((Math.imul(k,1103515245)^k>>>16)>>>0)/4294967296},c=5,i=Math.floor(x/c),j=Math.floor(y/c),e=t=>t*t*(3-2*t),u=e(x/c-i),v=e(y/c-j);return(f(i,j)*(1-u)+f(i+1,j)*u)*(1-v)+(f(i,j+1)*(1-u)+f(i+1,j+1)*u)*v};
// 가장 싼 길. shut = 못 가는 칸, dear = 칸마다의 값 배수
function path(T,s,g,shut,fee){const d=new Float64Array(N).fill(1e12),p=new Int32Array(N).fill(-1),B=[[s]];d[s]=0;
  for(let k=0;k<B.length;k++)for(const h of B[k]||[]){if((d[h]/75|0)!==k)continue;if(h===g){const L=[];for(let x=h;x>=0;x=p[x])L.push(x);L.reverse();return{L,c:d[h]}}
    for(let j=0;j<6;j++){const n=NB[h*6+j];if(n<0||!FOOT(T[n])||shut&&shut[n]&&n!==g)continue;const e=d[h]+COST[T[n]]*(fee?fee(n):1);if(e<d[n]){d[n]=e;p[n]=h;const z=e/75|0;(B[z]||(B[z]=[])).push(n)}}}return null}
const spot=(R,n)=>R.places.find(p=>p.n===n);
// 가까운 이웃 성: 두 성을 지름으로 하는 원 안에 다른 성이 없는 짝(50칸 안)
function pairs(R){const c=R.places.filter(p=>p.k===16),P=c.map(p=>{const x=p.c%S,y=p.c/S|0;return[x*.866,y+(x&1?0:.5)]}),L=[];for(let i=0;i<c.length;i++)for(let j=i+1;j<c.length;j++){if(hexDist(c[i].c,c[j].c)>50)continue;const x=(P[i][0]+P[j][0])/2,y=(P[i][1]+P[j][1])/2,r=((P[i][0]-P[j][0])**2+(P[i][1]-P[j][1])**2)/4;if(!c.some((_,k)=>k!==i&&k!==j&&(P[k][0]-x)**2+(P[k][1]-y)**2<r))L.push([c[i],c[j]])}return L}
const gateShut=(R,r=1)=>{const s=new Uint8Array(N);for(const p of R.places)if(p.k===17)for(const h of near(p.c,r))s[h]=1;return s};
const barred=D=>[...(D.wild||[]).map(w=>[w.from,w.to]),...(D.raw||[])].flatMap(([x,y])=>[x+'|'+y,y+'|'+x]);
// 큰길로 삼을 구간들
function bigWays(R,B,D){const W=D.big||[...((require('./history_check.js').WAYS||{})[B.id]||[]).filter(r=>r[1]==='l').map(r=>r.slice(2).filter(x=>typeof x==='string')),...(B.flow&&B.flow.length?[B.flow]:[]),...(B.routes||[]),...(D.more||[])],wild=new Set(barred(D)),seen=new Set(),out=[];
  for(const w of W)for(let i=1;i<w.length;i++){const x=spot(R,w[i-1]),y=spot(R,w[i]),k=[w[i-1],w[i]].sort().join('|');if(!x||!y||x===y||seen.has(k)||wild.has(k))continue;seen.add(k);out.push([x,y])}return out}
function pave(R,B){const D=ROADS[B.id];if(!D)return null;const{T,A,places}=R,say={big:0,plain:0,soft:0,wild:0,open:0,ways:[],wilds:[],skip:[]},free=h=>T[h]>=1&&T[h]<=11&&!(T.wall&&T.wall[h])&&A[h]>=0,set=(h,t)=>{if(T[h]===t)return 0;T[h]=t;return 1};
  // 이름을 붙여 새긴 땅은 그 자리의 뜻이다: 가운데 줄만 지나고 넓히지 않는다
  const keep=new Uint8Array(N),lock=new Uint8Array(N);for(const l of T.laid||[])if(l.n&&(l.op==='땅'||l.op==='벼랑'||l.op==='골'))for(const h of l.cells)keep[h]=1;
  for(const p of places){if(p.k===17)for(const h of near(p.c,4))keep[h]=1;for(const h of near(p.c,p.k===16?1:0))lock[h]=1}
  for(const[n,r]of D.thin||[]){const p=spot(R,n);if(p)for(const h of near(p.c,r))keep[h]=1}
  const calm=new Set((D.calm||[]).map(n=>(spot(R,n)||{}).c));
  // 1) 험로: 통로의 길을 걷고 고산으로 둔다. 그 뒤의 길은 이 칸을 지나지 않는다
  const wild=new Uint8Array(N),shut=gateShut(R);
  for(const w of D.wild||[]){const x=spot(R,w.from),y=spot(R,w.to);if(!x||!y){say.skip.push('험로 '+w.name);continue}
    if(w.open){const V=Uint8Array.from(T);for(let h=0;h<N;h++)if(T[h]===19||T[h]===20)V[h]=10;const r=path(V,x.c,y.c,shut,h=>T[h]>=19?4:HILL(T[h])||T[h]===11?.7:1.3);
      if(r)for(const h of r.L)if(T[h]===19||T[h]===20)for(const m of[h,NB[h*6]])if(m>=0&&(T[m]===19||T[m]===20)){T[m]=10;if(T.wall)T.wall[m]=0;say.open++;for(let k=1;k<9&&A[m]<0;k++)for(const n of near(m,k))if(A[n]>=0){A[m]=A[n];break}}}
    // 정의에 새긴 그 이름의 길도 산에서는 걷는다(통로가 옆으로 나면 조각이 남는다)
    for(const l of T.laid||[])if(l.op==='길'&&l.n===w.name)for(const h of l.cells)for(const n of near(h,1))if(free(n)&&ROAD(T[n])&&!lock[n]&&hexDist(n,x.c)>5&&hexDist(n,y.c)>5&&near(n,3).filter(m=>T[m]>=8&&T[m]<=11).length>=18){wild[n]=1;say.wild+=set(n,10)}
    const r=path(T,x.c,y.c,shut,h=>ROAD(T[h])?.6:HILL(T[h])?.8:1.3);if(!r){say.skip.push('험로 '+w.name+' 길 없음');continue}
    const far=h=>hexDist(h,x.c)>5&&hexDist(h,y.c)>5,rough=h=>{const L=near(h,3).filter(n=>T[n]<14);return L.filter(n=>T[n]>=8&&T[n]<=11).length>=L.length*.5},core=r.L.filter(h=>far(h)&&rough(h));
    for(const h of core)for(const n of near(h,2))if(free(n)&&far(n)&&!lock[n]){wild[n]=1;if(T[n]>=8)say.wild+=set(n,10);else if(T[n]===2)say.wild+=set(n,10)}
    say.wilds.push({...w,cells:core.length})}
  const T1=Uint8Array.from(T),hillFee=h=>HILL(T1[h])?1.5:1,big=new Uint8Array(N),lay=(L,wide)=>{for(const h of L){if(free(h)&&!lock[h]&&!wild[h]){if(wide)say.big+=set(h,2);else if(HILL(T[h])||T[h]===7)say.plain+=set(h,T[h]>=9?11:2);else if(T[h]<=5&&!D.light)say.plain+=set(h,2)}if(wide)big[h]=1}
    for(const h of L)for(const n of near(h,wide?1:2)){if(!free(n)||lock[n]||wild[n]||keep[n]||big[n])continue;if(wide){if(HILL(T[n]))say.big+=set(n,1)}else if(HILL(T[n])&&patch(n,B.seed)>(D.hill||.5))say.soft+=set(n,1)}};
  const quiet=(x,y)=>calm.has(x.c)||calm.has(y.c);
  // 2) 큰길
  const bw=bigWays(R,B,D),done=[],core=new Set();for(const[x,y]of bw){if(quiet(x,y))continue;const r=path(T1,x.c,y.c,wild,hillFee);if(!r){say.skip.push(`큰길 ${x.n}-${y.n}`);continue}done.push([x.n,y.n]);r.L.forEach(h=>core.add(h));lay(r.L,true)}
  for(let h=0;h<N;h++)if(big[h])for(const n of near(h,1))if(ROAD(T[n]))big[n]=1;say.ways=done;
  // 3) 보통 길. 관문을 거치지 않고 산을 넘는 새 지름길은 만들지 않는다
  const all=pairs(R),gates=new Set(places.filter(p=>p.k===17).map(p=>p.c)),is=new Set(barred(D));
  for(const[x,y]of all){if(quiet(x,y)||is.has(x.n+'|'+y.n))continue;const r=path(T1,x.c,y.c,wild,hillFee);if(!r||r.c>hexDist(x.c,y.c)*900){say.skip.push(`${x.n}-${y.n}`);continue}
    if(!r.L.some(h=>gates.has(h))){let run=0,most=0;for(const h of r.L){run=HILL(T1[h])?run+1:0;most=Math.max(most,run)}
      // 가까운 관문을 지나는 길이 있던 두 성이면 산을 그대로 둔다
      if(most>=5){const nat=path(T1,x.c,y.c);if(nat&&nat.L.some(h=>gates.has(h))){say.skip.push(`${x.n}-${y.n}(관문 옆)`);continue}}}
    lay(r.L,false)}
  // 너비: 넓히기로 한 가운데 줄의 이웃 여섯 칸이 모두 걷기 쉬운가(못 가는 칸과 물가는 세지 않는다)
  say.wide={of:0,ok:0};for(const h of core){if(keep[h]||wild[h]||lock[h])continue;say.wide.of++;if(near(h,1).every(n=>!HILL(T[n])||!free(n)||keep[n]||wild[n]||lock[n]))say.wide.ok++}
  R.roads=say;R.wildCells=wild;return say}
module.exports={ROADS,barred,pave,path,pairs,near,gateShut,bigWays,COST,HILL,ROAD};
