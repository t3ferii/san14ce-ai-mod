// 전체지도 자르기와 확대맵의 규칙 (시안 화면과 검사가 같은 코드를 쓴다). 칸 번호 = y*220+x, 홀짝 열 육각 격자.
"use strict";
const S=220,N=S*S,WALK=t=>t>=1&&t<=11||t>=15&&t<=17,WATER=t=>t===12||t===13||t===14||t===18||t===24,OPEN=t=>WALK(t)||WATER(t),BIGW=t=>t===14||t===24;
const TOWN=15,CITY=16,GATE=17,PORT=18;
// 원작에서 19~23(험산·절벽·급류·불가)은 지나갈 수 없고 영역도 없다
const NAMES=["","평지","가도","모래","습지","숲","밀림","독늪","저산","중산","고산","산길","여울","강","대하","마을","성","관문","항구","험산","절벽","급류","불가","불가","격류"];
const COST=[9,1,.8,1.4,1.8,1.6,2.2,2.4,2,2.6,3.2,1.6,1.4,1.2,1,1,1,1,1,9,9,1.6,9,9,2];
const NB=new Int32Array(N*6).fill(-1);
for(let y=0;y<S;y++)for(let x=0;x<S;x++){const d=x&1?[[0,-1],[1,-1],[1,0],[0,1],[-1,0],[-1,-1]]:[[0,-1],[1,0],[1,1],[0,1],[-1,1],[-1,0]];
  d.forEach(([a,b],k)=>{const u=x+a,v=y+b;if(u>=0&&u<S&&v>=0&&v<S)NB[(y*S+x)*6+k]=v*S+u});}
const rand=s=>()=>{s|=0;s=s+0x6D2B79F5|0;let t=Math.imul(s^s>>>15,1|s);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296};
const hexDist=(a,b)=>{const q1=a%S,r1=(a/S|0)-((q1+(q1&1))>>1),q2=b%S,r2=(b/S|0)-((q2+(q2&1))>>1),p=q1-q2,r=r1-r2;return Math.max(Math.abs(p),Math.abs(r),Math.abs(p+r))};
function smooth(seed,cell,w=S,h=S){const r=rand(seed),gw=Math.ceil(w/cell)+2,gh=Math.ceil(h/cell)+2,g=Float32Array.from({length:gw*gh},()=>r()*2-1),e=t=>t*t*(3-2*t);
  return(x,y)=>{const a=x/cell,b=y/cell,i=Math.floor(a),j=Math.floor(b),u=e(a-i),v=e(b-j),p=(m,n)=>g[Math.min(gh-1,Math.max(0,n))*gw+Math.min(gw-1,Math.max(0,m))];
    return(p(i,j)*(1-u)+p(i+1,j)*u)*(1-v)+(p(i,j+1)*(1-u)+p(i+1,j+1)*u)*v}}
// 여러 출발점에서 가장 싼 길로 칸을 나눈다
function spread(T,seeds,ok,limit=1e9,late=null){const own=new Int32Array(N).fill(-1),d=new Float64Array(N).fill(1e9),B=[];const put=(h,c)=>{const k=Math.floor(c*4);(B[k]||(B[k]=[])).push(h)};
  seeds.forEach((h,i)=>{const v=late&&late[i]||0;if(h<0||d[h]<=v)return;d[h]=v;own[h]=i;put(h,v)});   // late = 늦게 퍼지기 시작하는 거점(땅이 작아진다)
  for(let k=0;k<B.length;k++)if(B[k])for(let i=0;i<B[k].length;i++){const h=B[k][i];if(Math.floor(d[h]*4)!==k)continue;
    for(let j=0;j<6;j++){const n=NB[h*6+j];if(n<0||!ok(n))continue;const c=d[h]+COST[T[n]]+(WATER(T[n])!==WATER(T[h])?3:0);if(c<d[n]&&c<=limit){d[n]=c;own[n]=own[h];put(n,c)}}}
  return{own,d}}
function comps(ok){const id=new Int32Array(N).fill(-1),list=[];for(let h=0;h<N;h++)if(id[h]<0&&ok(h)){const q=[h],k=list.length;id[h]=k;for(let i=0;i<q.length;i++)for(let j=0;j<6;j++){const n=NB[q[i]*6+j];if(n>=0&&id[n]<0&&ok(n)){id[n]=k;q.push(n)}}list.push(q)}return{id,list}}
const ringOk=(T,h,mine=()=>true)=>{for(let j=0;j<6;j++){const n=NB[h*6+j];if(n<0||!(T[n]>=1&&T[n]<=11)||!mine(n))return false}return true};
function nearest(h,ok,max=14){const seen=new Set([h]),q=[[h,0]];for(let i=0;i<q.length;i++){const[c,d]=q[i];if(ok(c))return c;if(d<max)for(let j=0;j<6;j++){const n=NB[c*6+j];if(n>=0&&!seen.has(n)){seen.add(n);q.push([n,d+1])}}}return -1}
const EDGE1=smooth(5,9),EDGE2=smooth(6,3);
// 지도 끝 규칙: 원작처럼 끝에서 1~9칸의 땅을 못 가는 칸으로 닫는다(물은 연다)
function closeEdge(T,keep){for(let h=0;h<N;h++){const x=h%S,y=h/S|0,d=Math.min(x,y,S-1-x,S-1-y);if(d<10&&!(keep&&keep(h))&&!WATER(T[h])&&T[h]!==21&&d<4.5+3.5*EDGE1(x,y)+1.5*EDGE2(x,y))T[h]=23}}
// 거점 목록(places: {n,c,k,city,s,o})으로 영역을 나누고, 소속·이웃·이어짐을 다시 계산한다
function settle(T,places,opt={}){
  const A=opt.A||new Int32Array(N).fill(-1),open=h=>OPEN(T[h]),note=[];
  // 1) 남은 칸 나누기: 물은 항구 영역이 먼저
  // 원작은 큰 물칸의 99%가 항구 지역이다. 땅 거점이 물을 갖지 않게 항구끼리 먼저 나눈다
  // 한반도 쪽 바다는 한반도 쪽 항구만, 일본 쪽 바다는 일본 쪽 항구만 갖는다. 독도의 물은 섬 둘레까지다
  const Z=opt.zone,slow=places.some(p=>p.late)?places.map(p=>p.late||0):null;   // late = 늦게 퍼지는 거점(큰 항구끼리 바다가 맞닿게 작은 나루의 물을 줄인다)
  const zoned=!!Z&&Z.some(v=>v);places.forEach((p,i)=>{if(p.k===PORT&&(zoned||p.late))for(let j=0;j<6;j++){const n=NB[p.c*6+j];if(n>=0&&A[n]<0&&BIGW(T[n]))A[n]=i}});   // 항구에 닿은 물은 섬이 가져가지 않는다
  if(Z&&Z.some(v=>v))for(const z of[0,1]){const on=h=>Z[h]===z&&(BIGW(T[h])||T[h]===PORT),give=(f,lim)=>{const w=spread(T,places.map(p=>p.k===PORT&&f(p)?p.c:-1),on,lim,slow);for(let h=0;h<N;h++)if(A[h]<0&&BIGW(T[h])&&w.own[h]>=0)A[h]=w.own[h]};give(p=>p.isl&&!p.late,opt.reach||12);give(p=>!p.isl||p.late)}
  if(places.some(p=>p.k===PORT)){const w=spread(T,places.map(p=>p.k===PORT?p.c:-1),h=>BIGW(T[h])||T[h]===PORT,1e9,slow);for(let h=0;h<N;h++)if(A[h]<0&&BIGW(T[h])&&w.own[h]>=0)A[h]=w.own[h]}
  const seeds=places.map(p=>p.c),sp=spread(T,seeds,open,1e9,slow);for(let h=0;h<N;h++)if(A[h]<0&&open(h))A[h]=sp.own[h];
  // 2) 조각은 이웃 영역에 합친다
  const fix=()=>{const cc=new Int32Array(N).fill(-1);places.forEach((p,i)=>{A[p.c]=i;if(p.k!==TOWN&&p.k!==PORT)for(let j=0;j<6;j++){const n=NB[p.c*6+j];if(n>=0&&OPEN(T[n]))A[n]=i}
      const q=[p.c];cc[p.c]=i;for(let a=0;a<q.length;a++)for(let j=0;j<6;j++){const n=NB[q[a]*6+j];if(n>=0&&cc[n]<0&&A[n]===i&&OPEN(T[n])){cc[n]=i;q.push(n)}}});
    const q=[];for(let h=0;h<N;h++)if(cc[h]>=0)q.push(h);for(let a=0;a<q.length;a++)for(let j=0;j<6;j++){const n=NB[q[a]*6+j];if(n>=0&&cc[n]<0&&OPEN(T[n])){cc[n]=cc[q[a]];q.push(n)}}
    A.set(cc)};fix();
  const land=new Int32Array(places.length),size=new Int32Array(places.length);for(let h=0;h<N;h++)if(A[h]>=0){size[A[h]]++;if(WALK(T[h]))land[A[h]]++}
  // 3) 이웃: 맞닿은 칸이 많은 순서로 8개
  const border=new Map();for(let h=0;h<N;h++)if(A[h]>=0)for(let j=0;j<3;j++){const n=NB[h*6+j];if(n>=0&&A[n]>=0&&A[n]!==A[h]){const a=Math.min(A[h],A[n]),b=Math.max(A[h],A[n]),k=a*4096+b;border.set(k,(border.get(k)||0)+1)}}
  const adj=places.map(()=>[]);const pairs=[...border].sort((a,b)=>b[1]-a[1]);let cut=0;
  // 먼저 모두를 잇는 뼈대를 넣어 8개 제한 때문에 끊기지 않게 한다
  const up=places.map((_,i)=>i),find=i=>{while(up[i]!==i)i=up[i]=up[up[i]];return i},tree=new Set();
  for(const[k]of pairs){const a=k>>12,b=k&4095;if(find(a)!==find(b)&&adj[a].length<8&&adj[b].length<8){up[find(a)]=find(b);adj[a].push(b);adj[b].push(a);tree.add(k)}}
  for(const[k,v]of pairs){const a=k>>12,b=k&4095;if(v<(opt.law||places.touch&&places.touch.has(places[a].n+"|"+places[b].n)?1:2)||tree.has(k))continue;if(adj[a].length<8&&adj[b].length<8){adj[a].push(b);adj[b].push(a)}else cut++}
  // 4) 소속 성: 이웃을 따라 가장 가까운 성
  const base=new Int32Array(places.length).fill(-1),q=[];places.forEach((p,i)=>{if(p.k===CITY){base[i]=i;q.push(i)}});
  const owned=new Int32Array(places.length);for(let a=0;a<q.length;a++)for(const n of adj[q[a]])if(base[n]<0&&owned[base[q[a]]]<13){base[n]=base[q[a]];owned[base[n]]++;q.push(n)}
  places.forEach((p,i)=>{if(base[i]<0){let b=-1,bd=1e9;places.forEach((c,j)=>{if(c.k===CITY){const d=hexDist(p.c,c.c);if(d<bd){bd=d;b=j}}});base[i]=b}});
  return{T,A,places,adj,base,size,land,cut,note}}
// 물 위 거점: 가까운 항구에서 가장 먼 큰 강·바다에(격류 속은 특전 세력만 드나들어 뺀다) 모래섬 나루를 놓아 물칸을 나눈다. 섬은 원작 항구에 가장 많은 꼴(둘레 땅 3, 물 3)이고 양쪽으로 배가 지나갈 물을 남긴다
function depth(T){const d=new Int32Array(N).fill(-1),q=[];for(let h=0;h<N;h++)if(!BIGW(T[h])){d[h]=0;q.push(h)}for(let i=0;i<q.length;i++)for(let j=0;j<6;j++){const n=NB[q[i]*6+j];if(n>=0&&d[n]<0){d[n]=d[q[i]]+1;q.push(n)}}return d}
function isles(T,places,target,max,mk){let made=0;const gap=Math.max(9,Math.sqrt(target)*.8);
  while(made<max){const ps=places.filter(p=>p.k===PORT).map(p=>p.c),dep=depth(T),w=ps.length?spread(T,ps,h=>BIGW(T[h])||T[h]===PORT).d:null;let b=-1,bs=0;
    for(let h=0;h<N;h++){const x=h%S,y=h/S|0;if(dep[h]<4||Math.min(x,y,S-1-x,S-1-y)<9)continue;const d=w?Math.min(w[h],60):60;if(d<gap)continue;let calm=true;for(let j=0;j<6&&calm;j++){const n=NB[h*6+j];if(T[n]!==14)calm=false;else for(let i=0;i<6;i++){const m=NB[n*6+i];if(m>=0&&T[m]!==14)calm=false}}if(!calm)continue;const v=d+Math.min(dep[h],8)*.5;if(v>bs){bs=v;b=h}}
    if(b<0)break;T[b]=PORT;for(const j of[2,3,4])T[NB[b*6+j]]=3;places.push(mk(b,made++))}
  return made}
// 큰 강을 배율보다 더 넓힌다(원작이 장강을 키워 해전을 유도한 뜻). 바다는 그대로, 산·절벽 강가도 같이 물러난다
function widen(T,k,g){const dep=depth(T),sea=new Uint8Array(N),q=[],R=4.5*k;for(let h=0;h<N;h++)if(dep[h]>R){sea[h]=1;q.push(h)}const sd=new Int32Array(N).fill(-1);for(const h of q)sd[h]=0;
  for(let i=0;i<q.length;i++){if(sd[q[i]]>R*1.6)continue;for(let j=0;j<6;j++){const n=NB[q[i]*6+j];if(n>=0&&sd[n]<0&&BIGW(T[n])){sd[n]=sd[q[i]]+1;q.push(n)}}}
  const d=new Int32Array(N).fill(-1),o=[];for(let h=0;h<N;h++)if(BIGW(T[h])){d[h]=0;if(sd[h]<0)o.push(h)}let made=0;
  for(let i=0;i<o.length;i++){const h=o[i];if(d[h]>=g)continue;for(let j=0;j<6;j++){const n=NB[h*6+j];if(n>=0&&d[n]<0&&T[n]<22){d[n]=d[h]+1;T[n]=14;made++;o.push(n)}}}
  return made}
// 붙은 거점 없이 비는 땅에 새 거점을 고르게 놓는다(목표 칸 수마다 하나)
function fill(T,places,target,max,mk,seed,need=()=>true){const r=rand(seed),open=h=>OPEN(T[h]);let made=0;
  const cand=[];for(let h=0;h<N;h++)if(T[h]>=1&&T[h]<=5&&need(h)&&ringOk(T,h))cand.push(h);
  for(let i=cand.length-1;i>0;i--){const j=r()*(i+1)|0;[cand[i],cand[j]]=[cand[j],cand[i]]}
  const water=spread(T,Array.from({length:N},(_,h)=>h).filter(h=>WATER(T[h])),h=>OPEN(T[h]),16).d;
  const gap=Math.sqrt(target)*.86,all=places.map(p=>p.c);
  for(let pass=0;pass<2;pass++)for(const h of cand){if(made>=max)break;if(!pass&&!(water[h]>=2&&water[h]<=9))continue;   // 원작 성·마을은 물에서 가까운 곳이 많다
    let ok=true;for(const c of all)if(hexDist(c,h)<gap){ok=false;break}if(ok){all.push(h);places.push(mk(h,made++));}}
  return made}
// 큰 땅덩이가 끊겨 있으면 가장 짧은 산길(바다면 항로)로 잇고, 작은 조각은 닫는다
// T.wall = 관문이 지키는 산줄기 칸. 길 새기기·끊긴 땅 잇기·거점 세우기가 이 칸을 열지 못하고, 넘는 길은 문(관문)뿐이다
const wallAt=(T,h)=>!!T.wall&&T.wall[h]===1;
function join(T,keep,sea){let cut=0;for(let g=0;g<40;g++){const c=comps(h=>OPEN(T[h]));if(c.list.length<2)break;const o=c.list.map((q,i)=>i).sort((a,b)=>c.list[b].length-c.list[a].length),main=o[0];
    let prev,hit=-1;
    for(const i of o.slice(1))if(c.list[i].length<150&&!c.list[i].some(keep))for(const h of c.list[i])T[h]=23;
    for(const over of T.wall?[0,1]:[1]){prev=new Int32Array(N).fill(-2);const q=[...c.list[main]];for(const h of q)prev[h]=-1;for(let i=0;i<q.length&&hit<0;i++)for(let j=0;j<6;j++){const n=NB[q[i]*6+j];if(n<0||prev[n]!==-2||!over&&wallAt(T,n))continue;prev[n]=q[i];if(OPEN(T[n])&&c.id[n]!==main){hit=n;break}q.push(n)}if(hit>=0){if(over&&T.wall)T.holed=(T.holed||0)+1;break}}
    if(hit<0)break;for(let h=prev[hit];h>=0&&!OPEN(T[h]);h=prev[h]){T[h]=sea(h)?14:11;cut++}}return cut}
function addPorts(T,places,want,mk){let made=0;const done=places.filter(p=>p.k===PORT).map(p=>p.c);
  const c=comps(h=>WATER(T[h])),big=c.list.map(q=>q.length>=60);
  // 따로 떨어진 물에는 항구를 하나씩 먼저 둔다
  if(want>0)c.list.forEach((q,i)=>{if(q.length<150||done.some(p=>nearSet(p,1).has(p)&&[...nearSet(p,1)].some(h=>c.id[h]===i)))return;for(const w of q){if(T[w]!==14||made>=want)continue;let g=-1;for(let j=0;j<6;j++){const n=NB[w*6+j];if(n>=0&&T[n]>=1&&T[n]<=5){let l=0;for(let z=0;z<6;z++){const m=NB[n*6+z];if(m>=0&&WALK(T[m]))l++}if(l>=2&&!places.some(p=>hexDist(p.c,n)<6))g=n}}if(g>=0){done.push(g);places.push(mk(g,made++));break}}});
  for(let h=0;h<N&&made<want;h++){const g=(h*7919)%N;if(!(T[g]>=1&&T[g]<=4))continue;let w=0,l=0;for(let j=0;j<6;j++){const n=NB[g*6+j];if(n<0)continue;if(T[n]===14&&big[c.id[n]])w++;else if(WALK(T[n]))l++}
    if(w<2||l<2||done.some(p=>hexDist(p,g)<22)||places.some(p=>hexDist(p.c,g)<6))continue;done.push(g);places.push(mk(g,made++))}return made}
function checks(R){const{T,A,places,adj,base}=R,out=[];const cities=places.filter(p=>p.k===CITY);
  if(!places.length)return{cities:0,areas:0,size:0,near:0,nearMin:99,per:0,ports:0,parts:0,islands:0,maxAdj:0,gates:0,ring:0};
  const seen=new Set([0]),q=[0];for(let i=0;i<q.length;i++)for(const n of adj[q[i]])if(!seen.has(n)){seen.add(n);q.push(n)}
  let split=0;const c2=comps(h=>A[h]>=0),wh=new Map();places.forEach(p=>{});
  const cc=new Int32Array(N).fill(-1);let parts=0;const cnt=new Int32Array(places.length);for(let h=0;h<N;h++)if(A[h]>=0&&cc[h]<0){cnt[A[h]]++;const qq=[h];cc[h]=1;for(let i=0;i<qq.length;i++)for(let j=0;j<6;j++){const n=NB[qq[i]*6+j];if(n>=0&&cc[n]<0&&A[n]===A[h]){cc[n]=1;qq.push(n)}}}
  for(const v of cnt)if(v>1)parts++;
  const near=cities.map(p=>Math.min(...cities.filter(o=>o!==p).map(o=>hexDist(o.c,p.c))));
  const med=a=>{a=[...a].sort((x,y)=>x-y);return a.length?a[a.length>>1]:0};const per=new Map();base.forEach(b=>per.set(b,(per.get(b)||0)+1));
  return{cities:cities.length,areas:places.length,size:med(R.size),near:med(near),nearMin:Math.min(...near),per:med([...per.values()]),ports:places.filter(p=>p.k===PORT).length,parts,islands:places.length-seen.size,maxAdj:Math.max(...adj.map(a=>a.length)),gates:places.filter(p=>p.k===GATE).length,
    ring:cities.filter(p=>{for(let j=0;j<6;j++){const n=NB[p.c*6+j];if(n<0||T[n]!==CITY)return true}return false}).length}}
const stampCity=(T,c)=>{T[c]=CITY;for(let j=0;j<6;j++){const n=NB[c*6+j];if(n>=0)T[n]=CITY}};
// 한반도의 섬(제주도·울릉도·독도). 자료(build_world.py)가 일본 쪽과 만나는 바다를 막아 두므로 여기서는 섬 위에만 세우고, 독도는 울릉도에 딸리게 한다
// 묶음 성 …: 마을 …; 항구 …
const PLACE_NAMES={};if(typeof module!=="undefined")for(const l of require("fs").readFileSync(require("path").join(__dirname,"place_names.txt"),"utf8").split(/\r?\n/)){if(!l||l[0]==="#")continue;const[a,b]=l.split(":"),[g,...cs]=a.trim().split(/\s+/).map(s=>s.replace("_"," ")),[t,w]=b.split(";").map(s=>s.trim().split(/\s+/).filter(Boolean)),D=PLACE_NAMES[g]||(PLACE_NAMES[g]={});for(const c of cs){const e=D[c]||(D[c]=[[],[]]);e[0].push(...t);e[1].push(...w||[])}}
const HOME={독도:"울릉도",제주도:"나주",고금도:"나주",칠천도:"진주성",거제:"진주성",옥포:"진주성"};
function island(T,places,p,c0){if(p.k===PORT){for(let j=0;j<6;j++)T[NB[c0*6+j]]=j>1&&j<5?3:14;T[c0]=PORT}else{for(const h of nearSet(c0,2))if(!WALK(T[h]))T[h]=1;if(p.k===CITY)stampCity(T,c0);else T[c0]=p.k}places.push({n:p.n,c:c0,k:p.k,s:p.s,nw:1,name:1,hist:1,isl:1,t:p.t})}
// 이름 없는 마을·항구·섬에 실제 땅 이름을 준다(place_names.txt, map1225-28). 딸린 성의 이름부터, 모자라면 가까운 성의 남은 이름
// 유럽은 이름마다 제자리(europe_where.txt)가 있다. 가까운 짝부터 이름을 붙여 마을과 항구가 실제 방향에 놓이게 한다(preset1227-0)
const WHERE=[];if(typeof module!=="undefined")for(const l of require("fs").readFileSync(require("path").join(__dirname,"europe_where.txt"),"utf8").split(/\r?\n/)){if(!l||l[0]==="#")continue;const f=l.split(",");WHERE.push({n:f[0],c:+f[4]*S+ +f[3],port:f[5]?1:0})}
function callWhere(P){const used=new Set(P.filter(p=>!nameless(p)).map(p=>p.n));for(const[lim,same]of[[16,1],[16,0],[36,1]]){const L=[];P.forEach((p,i)=>{if(nameless(p))for(const w of WHERE)if(!used.has(w.n)&&(!same||w.port===(p.k===PORT?1:0))){const d=hexDist(p.c,w.c);if(d<=lim)L.push([d,i,w])}});L.sort((a,b)=>a[0]-b[0]||a[1]-b[1]);for(const[,i,w]of L){const p=P[i];if(!nameless(p)||used.has(w.n))continue;used.add(w.n);p.n=w.n;p.dir=0;p.isle=0;p.called=1}}}
function callPlaces(R,B){const P=R.places,D=PLACE_NAMES[B.names||(B.lines==="kr"||B.made)?B.names||B.id:B.lines==="liao"?"liao":B.eu?"europe":"han"];if(!D)return;
  P.forEach((p,i)=>{if(p.k!==CITY&&p.k!==GATE&&P.some((q,j)=>q!==p&&q.n===p.n&&(q.k===CITY||j<i)))p.dir=1});   // 같은 이름은 하나만
  // say:[[이름, x, y]] = 키운 뒤 그 칸에 가장 가까운 마을·항구의 이름(제자리가 아닌 이름을 바로잡는다)
  for(const[n,x,y]of B.say||[]){let k=-1,d=5;P.forEach((p,i)=>{if(p.k!==TOWN&&p.k!==PORT)return;const e=hexDist(p.c,y*S+x);if(e<d){d=e;k=i}});if(k<0){(R.lost||(R.lost=[])).push(n);continue}P.forEach((p,i)=>{if(i!==k&&p.n===n&&p.k!==CITY)p.dir=1});P[k].n=n;P[k].dir=0;P[k].isle=0;P[k].called=1}
  // skip:[이름 …] = 이 전장에서 쓰지 않는 이름(제자리가 이 지도에 없거나 이미 다른 거점이다, mapfix1229-3)
  // 「○○벌」은 이미 있는 이름과 겹칠 때만 쓴다. 겹치지 않으면 ○○로 부른다
  const OWN=/^(사|모|기|급|달구|서라)벌$/,stem=n=>/..벌$/.test(n)&&!OWN.test(n)?n.slice(0,-1):n;
  if(B.eu)callWhere(P);
  const used=new Set([...P.filter(p=>!nameless(p)).map(p=>p.n),...B.skip||[]]),city=P.map((p,i)=>i).filter(i=>P[i].k===CITY),pool=new Map(city.map(i=>[i,D[P[i].n]||[[],[]]])),left=[];
  for(const near of[0,1,2])P.forEach((p,i)=>{if(!nameless(p))return;const w=p.k===PORT?1:0,own=R.base[i],L=near?city.slice().sort((a,b)=>hexDist(P[a].c,p.c)-hexDist(P[b].c,p.c)).filter(c=>hexDist(P[c].c,p.c)<(w?70:48)):[own];
    for(const c of L){const n=pool.has(c)&&(pool.get(c)[w].map(stem).find(n=>!used.has(n))||near>1&&pool.get(c)[w].find(n=>!used.has(n)));if(n){used.add(n);p.n=n;p.dir=0;p.isle=0;p.called=1;break}}if(near>1&&nameless(p))left.push(p.n)});
  R.left=left}
const nameless=p=>p.dir||/^(새 항구|섬 나루)/.test(p.n);
const homeOf=p=>p.home!==undefined?p.home:HOME[p.n];   // home = 이미 만든 땅(made)이 적은 딸린 성
const homes=R=>{R.places.forEach((p,i)=>{const h=homeOf(p)&&p.k!==CITY?R.places.findIndex(q=>q.n===homeOf(p)):-1;if(h>=0)R.base[i]=h})};
const jpBit=(W,x,y)=>{if(!W.jp||x<W.X0||y<W.Y0||x>=W.X0+W.W||y>=W.Y0+W.H)return 0;const i=(y-W.Y0)*W.W+x-W.X0;return W.jp[i>>3]>>(i&7)&1};
// 성은 원작 번호 46개에 추가 번호(62~127, 성과 관문이 함께 66개)를 더해 쓴다. 프리셋은 70개까지 쓰고 나머지는 유저 몫으로 남긴다
// 전장이 아닌 바다를 급류로 닫는다(preset1227-5, 사용자 「주요 전장이 아닌곳은 이동불가로 … 억지로 거점 여러개 만들다보니 거기까지 점령할필요도 없고」).
// 남기는 물: 강(폭이 좁은 물)과, 이름난 항구를 잇는 뱃길에서 B.lane칸(없으면 4) 안. 새 항구와 섬 나루를 만들기 전에 불러야 빈 바다에 거점이 생기지 않는다. B.lanes = 꼭 남길 뱃길 [[항구,항구…]], B.sea===0이면 하지 않는다
function closeSea(T,places,B){if(B.sea===0)return 0;const R=B.lane||4,big=h=>BIGW(T[h]),dep=depth(T),sea=new Uint8Array(N),q=[];
  for(let h=0;h<N;h++)if(dep[h]>=(B.seaDeep||8)){sea[h]=1;q.push(h)}if(!q.length&&!(B.ports<0))return 0;const sd=new Int32Array(N).fill(-1);for(const h of q)sd[h]=0;
  for(let i=0;i<q.length;i++){if(sd[q[i]]>=10)continue;for(let j=0;j<6;j++){const n=NB[q[i]*6+j];if(n>=0&&sd[n]<0&&big(n)){sd[n]=sd[q[i]]+1;sea[n]=1;q.push(n)}}}
  if(B.ports<0)for(let h=0;h<N;h++)if(big(h))sea[h]=1;   // 항구를 두지 않는 전장(기산·오장원의 지도 끝 황하)은 큰 물을 모두 닫는다
  const was=Uint8Array.from(T),keep=new Uint8Array(N),ports=places.filter(p=>p.k===PORT),mark=(L,r)=>{for(const c of L)for(const n of nearSet(c,r))keep[n]=1};
  // 뱃길 값: 물가에 바짝 붙은 칸은 조금 비싸게 해서 띠가 물가와 바다 양쪽에 걸친다
  const ways=(from,to)=>{const d=new Float64Array(N).fill(1e9),pv=new Int32Array(N).fill(-1),bk=[];const put=(h,v)=>{const k=v|0;(bk[k]||(bk[k]=[])).push(h)};for(const h of from){d[h]=0;put(h,0)}let got=null;
    for(let k=0;k<bk.length&&!got;k++)for(const h of bk[k]||[]){if((d[h]|0)!==k)continue;if(d[h]>0&&to(h)){got=h;break}for(let j=0;j<6;j++){const n=NB[h*6+j];if(n<0||!(BIGW(was[n])||was[n]===PORT||to(n)))continue;const v=d[h]+(dep[n]>=2?2:3);if(v<d[n]){d[n]=v;pv[n]=h;put(n,v)}}}
    if(got===null)return null;const L=[];for(let h=got;h>=0;h=pv[h])L.push(h);return{L,d:d[got],at:got}};
  const link=(a,b)=>{const w=ways([a.c],h=>h===b.c);if(w)mark(w.L,R);return w},at=new Map(ports.map(p=>[p.c,p])),up=new Map(ports.map(p=>[p,p])),find=p=>{while(up.get(p)!==p)p=up.get(p);return p};
  for(const p of ports)mark([p.c],R);
  for(const p of ports){const w=ways([p.c],h=>at.has(h)&&at.get(h)!==p);if(w){mark(w.L,R);up.set(find(p),find(at.get(w.at)))}}   // 가장 가까운 항구
  for(;;){let any=0;for(const r of new Set(ports.map(find))){const mine=ports.filter(p=>find(p)===r),w=ways(mine.map(p=>p.c),h=>at.has(h)&&find(at.get(h))!==r);if(w){mark(w.L,R);up.set(find(at.get(w.at)),r);any=1;break}}if(!any)break}   // 모두 이어지게
  for(const L of B.lanes||[])for(let i=1;i<L.length;i++){const end=v=>{if(typeof v==='string')return ports.find(p=>p.n===v);let c=-1,bd=13;for(const h of nearSet(v[1]*S+v[0],12))if(big(h)){const d=hexDist(h,v[1]*S+v[0]);if(d<bd){bd=d;c=h}}return c<0?null:{c}},a=end(L[i-1]),b=end(L[i]);   // 항구의 이름이나 [칸 x, 칸 y](그 가까운 물)
    if(!a||!b)throw Error('lanes에 적은 항구가 없음 '+L[i-1]+' '+L[i]);link(a,b)}
  let shut=0;for(let h=0;h<N;h++)if(sea[h]&&!keep[h]&&big(h)){T[h]=21;shut++}
  // 작은 자투리(25칸 아래)는 다시 연다
  const c=comps(h=>T[h]===21&&was[h]!==21);for(const L of c.list)if(L.length<25&&!(B.ports<0))for(const h of L){T[h]=was[h];shut--}
  // 거점이 있는 땅이 끊겼으면 가장 짧은 물길을 다시 열고, 거점이 없는 조각은 닫는다
  const pc=new Set(places.map(p=>p.c));for(let g=0;g<60;g++){const c=comps(h=>OPEN(T[h])),o=c.list.map((L,i)=>i).filter(i=>c.list[i].some(h=>pc.has(h))).sort((a,b)=>c.list[b].length-c.list[a].length);if(o.length<2)break;let done=0;for(const i of o.slice(1)){const w=ways(c.list[i],h=>c.id[h]===o[0]);if(!w)continue;for(const h of w.L)for(const n of nearSet(h,2))if(T[n]===21&&BIGW(was[n])){T[n]=was[n];shut--}done=1;break}if(!done)break}
  const z=comps(h=>OPEN(T[h]));for(const L of z.list)if(!L.some(h=>pc.has(h)))for(const h of L)T[h]=WATER(T[h])?21:19;
  return shut}
const CAP=70,GAP=17;
// 옛 고을(gazetteer.txt)과 이름 있는 원작 마을을 다른 성에서 먼 곳부터 성으로 세운다. 성이 차면 마을로 둔다. !로 시작하면 관문
function county(T,places,W,keys,at,cap,gap,free,law){let made=0;const G=keys.flatMap(k=>W.gaz&&W.gaz[k]||[]).filter(g=>!places.some(p=>p.n===g[0].replace("!",""))).map(g=>({n:g[0].replace("!",""),gate:g[0][0]==="!",c0:at(g[1],g[2])})).filter(g=>g.c0>=0);
  const spot=(g,r,cg=0,max=8)=>nearest(g.c0,h=>T[h]>=1&&T[h]<=11&&free(h)&&ringOk(T,h)&&Math.min(h%S,S-1-h%S,h/S|0,S-1-(h/S|0))>=8&&!places.some(p=>hexDist(p.c,h)<(cg&&p.k===CITY?cg:r)),max);
  for(const g of G)if(g.gate){g.done=1;const c=spot(g,6);if(c>=0&&Math.min(c%S,S-1-c%S,c/S|0,S-1-(c/S|0))>=20){T[c]=GATE;places.push({n:g.n,c,k:GATE,nw:1,name:1,gz:1});made++}}
  if(places.some(p=>p.gz&&p.k===GATE)){wings(T,places,p=>p.gz);const kp=new Set(places.map(p=>p.c));join(T,h=>kp.has(h),()=>false)}
  // 배치 규칙: 이야기에 나오는 성을 먼저 세우고, 넘치는 작은 성은 마을로 돌린다
  if(law){for(const n of law.vital){const p=places.find(p=>p.n===n),g=G.find(g=>g.n===n&&!g.done);if(p&&p.k!==TOWN||!p&&!g)continue;const c=nearest(p?p.c:g.c0,h=>(p&&h===p.c||T[h]>=1&&T[h]<=11)&&ringOk(T,h)&&Math.min(h%S,S-1-h%S,h/S|0,S-1-(h/S|0))>=10&&!places.some(q=>q!==p&&hexDist(q.c,h)<(q.k===CITY?(law.rank(q)?gap:12):5)),20);if(c<0)continue;
      for(const q of places)if(q!==p&&q.k===CITY&&hexDist(q.c,c)<gap){for(let j=0;j<6;j++)T[NB[q.c*6+j]]=1;q.k=TOWN;T[q.c]=TOWN}
      if(p){T[p.c]=1;p.c=c;p.k=CITY;p.s=p.s||1;p.up=1}else{g.done=1;places.push({n:g.n,c,k:CITY,s:1,nw:1,name:1,gz:1})}stampCity(T,c);made++}
    for(;;){const cs=places.filter(p=>p.k===CITY);if(cs.length<=cap)break;let b=null,bd=1e9;for(const p of cs)if(!law.rank(p)){const d=Math.min(...cs.filter(q=>q!==p).map(q=>hexDist(p.c,q.c)));if(d<bd){bd=d;b=p}}if(!b)break;for(let j=0;j<6;j++)T[NB[b.c*6+j]]=1;b.k=TOWN;T[b.c]=TOWN}}
  while(places.filter(p=>p.k===CITY).length<cap){let b=null,bc=-1,bd=gap-.5;const cs=places.filter(p=>p.k===CITY),dist=c=>{let d=1e9;for(const p of cs)d=Math.min(d,hexDist(p.c,c));return d};
    for(const p of places)if(p.k===TOWN&&p.o&&!p.no){if(!ringOk(T,p.c)){p.no=1;continue}const d=dist(p.c);if(d>bd){bd=d;b=p;bc=p.c}}
    for(const g of G)if(!g.done){if(dist(g.c0)+24<=bd)continue;const c=spot(g,7,GAP,24);if(c<0)continue;const d=dist(c);if(d>bd){bd=d;b=g;bc=c}}
    if(!b)break;stampCity(T,bc);if(b.k===TOWN){b.k=CITY;b.s=1;b.up=1}else{b.done=1;places.push({n:b.n,c:bc,k:CITY,s:1,nw:1,name:1,gz:1})}made++}
  for(const g of G)if(!g.done){if(law&&places.length>=LAW.areas)break;const c=law?nearest(g.c0,h=>T[h]>=1&&T[h]<=11&&ringOk(T,h)&&!wallAt(T,h)&&Math.min(h%S,S-1-h%S,h/S|0,S-1-(h/S|0))>=8&&!places.some(p=>hexDist(p.c,h)<7),6):spot(g,11);if(c<0)continue;g.done=1;T[c]=TOWN;places.push({n:g.n,c,k:TOWN,nw:1,name:1,gz:1});made++}
  return made}
// 그래도 넓게 비는 곳의 마을은 가까운 이름난 곳의 방향으로 부른다
const direct=(T,places)=>{const said=new Map();return c=>{T[c]=TOWN;let b=null,bd=1e9;for(const p of places)if((p.k===CITY||p.o||p.name)&&!p.dir&&!p.isle){const d=hexDist(p.c,c);if(d<bd){bd=d;b=p}}
  let n="들마을";if(b){const a=Math.atan2((c/S|0)-(b.c/S|0),c%S-b.c%S);n=b.n+" "+["동쪽","동남쪽","남쪽","서남쪽","서쪽","서북쪽","북쪽","동북쪽"][(Math.round(a/(Math.PI/4))+8)%8]}const q=(said.get(n)||0)+1;said.set(n,q);return{n:q>1?n+" "+q:n,c,k:TOWN,nw:1,dir:1}}};
// ── 관문 ── 원작은 관문을 돌아가려면 50칸 넘게 걸린다. 관문 양옆으로 산줄기를 세워 우회로를 막는다(사용자 2026-12-23)
// 길이 지나가는 방향(도). 원작 관문 10곳에서 잰 네 가지: 0 = 동서, 30 = 서북~동남, 90 = 남북, 150 = 서남~동북
const PASS={육혼관:90,광성관:30,호뢰관:0,함곡관:0,동관:0,호관:0,무관:30,환원관:30,태곡관:90,이궐관:90,농관:0,소관:30,산관:90,사곡관:90,요관:30,양평관:30,백수관:90,검각:150,부수관:150,면죽관:90,계립령:30,죽령:30,조령관:30,추풍령:30,팔량치:0,철령관:90,자비령:90,론세스바예스:90,브렌너:90,생베르나르:90,철문:0};
// 관문 건물이 차지하는 둘레 칸(NB 차례). 나머지 칸으로 길이 지난다
const GRING={0:[0,3],30:[0,1,3,4],90:[1,2,4,5],150:[0,2,3,5]};
const WING=27,turn=g=>g.th!==undefined?g.th:PASS[g.n]||0;
function wings(T,places,sel){const shut=t=>t===19||t===20||t===21||t===22||t===23,ring=new Set(),R=[];places.forEach(p=>{if(p.k!==GATE)for(const h of nearSet(p.c,p.k===CITY?2:1))ring.add(h)});
  const old=places.line||(places.line=new Set()),post=new Map(),shy=new Set(),tight=new Set();
  const rels=g=>{const th=turn(g)*Math.PI/180,ux=Math.cos(th),uy=Math.sin(th),gx=(g.c%S)*.866,gy=(g.c/S|0)-(g.c%S&1?.5:0);return h=>{const X=(h%S)*.866-gx,Y=(h/S|0)-(h%S&1?.5:0)-gy;return[X*ux+Y*uy,-X*uy+Y*ux]}};
  // 한 산줄기에 관문이 여럿이면 줄기는 이웃 관문의 기둥에서 만난다
  for(const g of places)if(g.k===GATE){const rel=rels(g);for(const h of nearSet(g.c,1))ring.add(h);for(const h of nearSet(g.c,5))shy.add(h);for(const h of nearSet(g.c,2))tight.add(h);for(const side of[-1,1]){let st=-1,sb=-9;for(const n of nearSet(g.c,2)){if(hexDist(n,g.c)<2)continue;const v=rel(n)[1]*side-Math.abs(rel(n)[0]);if(v>sb){sb=v;st=n}}if(st>=0)post.set(st,g)}}
  for(const g of places){if(g.k!==GATE||!sel(g))continue;const rel=rels(g),mine=nearSet(g.c,5),own2=nearSet(g.c,2);   // rel = [길 방향, 산줄기 방향]
    for(const side of[-1,1]){let st=-1,sb=-9;for(const n of nearSet(g.c,2)){if(hexDist(n,g.c)<2)continue;const v=rel(n)[1]*side-Math.abs(rel(n)[0]);if(v>sb){sb=v;st=n}}if(st<0)continue;
      // 이미 있는 산과 높은 땅을 따라, 길과 직각으로 뻗는 가장 싼 줄기
      const d=new Map([[st,0]]),pv=new Map(),bk=[[st]];let end=-1,best=-1,bh=st;const c0=h=>{const t=T[h],[u,v]=rel(h);if(v*side<-.6||places.off&&places.off.has(h)||Math.abs(u)>1.2+v*side*.9||ring.has(h)&&!post.has(h)||own2.has(h)&&h!==st)return 1e9;return(tight.has(h)&&!post.has(h)?12:0)+(shy.has(h)&&!mine.has(h)&&!post.has(h)?4:0)+(old.has(h)?0:shut(t)?.4:t===10?1.4:t===9?1.8:t===8?2.2:BIGW(t)?.5:3)+Math.abs(u)*.16};
      for(let q=0;q<bk.length&&end<0;q++)if(bk[q])for(const h of bk[q]){if(Math.floor(d.get(h)*3)!==q)continue;const v=rel(h)[1]*side,x=h%S,y=h/S|0;if(v>best){best=v;bh=h}if(h!==st&&(post.has(h)||places.meet&&T.wall[h]&&!own2.has(h))||v>=WING||places.shore&&BIGW(T[h])||Math.min(x,y,S-1-x,S-1-y)===0){end=h;break}for(let j=0;j<6;j++){const n=NB[h*6+j];if(n<0)continue;const c=d.get(h)+c0(n);if(c<1e8&&c<(d.has(n)?d.get(n):1e9)){d.set(n,c);pv.set(n,h);const z=Math.floor(c*3);(bk[z]||(bk[z]=[])).push(n)}}}
      for(let h=end<0?bh:end;h!==undefined;h=pv.get(h))R.push([h,g])}}
  const line=new Set(R.map(r=>r[0]));
  // 물은 배가 다녀야 하므로 큰 강과 바다는 남기고, 작은 강은 급류로 막는다. 줄기 둘레는 고산·중산으로 완만하게
  for(const h of line){if(BIGW(T[h])||T[h]===PORT)continue;T[h]=T[h]===13||T[h]===12?21:T[h]===20||T[h]>=22?T[h]:19;if(T.wall)T.wall[h]=1}
  for(const h of line)for(const n of nearSet(h,2))if(!line.has(n)&&!ring.has(n)&&(T[n]>=1&&T[n]<=9)&&T[n]!==2&&!(T[n]===10))T[n]=hexDist(n,h)===1?10:(n*7919>>>3)%5<3?9:8;
  for(const h of line)old.add(h);
  // 관문 앞뒤는 넓은 땅까지 길이 나 있어야 한다: 막혔으면 산길을 낸다
  for(const g of places)if(g.k===GATE&&sel(g)){const rel=rels(g),land=h=>WALK(T[h])||T[h]===12||T[h]===13;for(const side of[-1,1]){for(let j=0;j<6;j++){const n=NB[g.c*6+j];if(n>=0&&!land(n))T[n]=T[n]===21?12:8}let st=-1,sb=-9;for(const n of nearSet(g.c,2)){if(hexDist(n,g.c)<2||old.has(n)||BIGW(T[n]))continue;const v=rel(n)[0]*side-Math.abs(rel(n)[1])*.5;if(v>sb){sb=v;st=n}}if(st<0||sb<=0){sb=0;for(const n of nearSet(g.c,2)){const v=hexDist(n,g.c)<2?-9:rel(n)[0]*side-Math.abs(rel(n)[1])*2;if(v>sb){sb=v;st=n}}if(st<0)continue}
      const size=new Map(),big=h=>{if(!land(h))return false;if(size.has(h))return size.get(h);const q=[h],z=new Set(q);for(let i=0;i<q.length&&q.length<50;i++)for(let j=0;j<6;j++){const n=NB[q[i]*6+j];if(n>=0&&hexDist(n,g.c)>1&&!z.has(n)&&land(n)){z.add(n);q.push(n)}}const b=q.length>=50;for(const c of z)size.set(c,b);return b};
      let pv,hit=-1;for(const cut of[0,1])if(hit<0){pv=new Map([[st,-1]]);const q=[st];for(let i=0;i<q.length&&hit<0;i++){if(big(q[i])){hit=q[i];break}for(let j=0;j<6;j++){const n=NB[q[i]*6+j];if(n>=0&&hexDist(n,g.c)>1&&!pv.has(n)&&(!old.has(n)||cut&&rel(n)[0]*side>1.6)&&!BIGW(T[n])&&T[n]!==PORT&&rel(n)[0]*side>-.3){pv.set(n,q[i]);q.push(n)}}}}
      for(let h=hit;h>=0;h=pv.get(h))if(!land(h)){T[h]=11;if(T.wall)T.wall[h]=0}}
    if(!g.o||!places.whole)for(const j of GRING[turn(g)]){const n=NB[g.c*6+j];if(n>=0)T[n]=GATE}}
  // 새는 틈 막기: 짧게 돌아가는 길을 찾아, 그 길이 산줄기 선을 넘는 칸을 산으로 바꾼다
  const gs=places.filter(p=>p.k===GATE),land=h=>WALK(T[h])||T[h]===12||T[h]===13,shutN=new Set();for(const q of gs)for(const h of nearSet(q.c,1))shutN.add(h);
  for(const g of gs)if(sel(g)){const rel=rels(g),two=[...nearSet(g.c,2)].filter(h=>!shutN.has(h)),A0=two.filter(h=>rel(h)[0]<-.5),B0=new Set(two.filter(h=>rel(h)[0]>.5));for(let it=0;it<90;it++){const pv=new Map(),d=new Map(),q=[];for(const h of A0)if(land(h)){pv.set(h,-1);d.set(h,0);q.push(h)}let hit=-1;for(let i=0;i<q.length&&hit<0;i++){if(B0.has(q[i])){hit=q[i];break}if(d.get(q[i])>44)break;for(let j=0;j<6;j++){const n=NB[q[i]*6+j];if(n>=0&&!pv.has(n)&&!shutN.has(n)&&land(n)){pv.set(n,q[i]);d.set(n,d.get(q[i])+1);q.push(n)}}}
      if(hit<0)break;let b=-1,bd=1e9;for(let h=hit;h>=0;h=pv.get(h)){const[u,v]=rel(h);if(A0.includes(h)||B0.has(h)||ring.has(h)||places.off&&places.off.has(h))continue;const c=Math.abs(u)+(T[h]===2||T[h]===11?1:0)+(Math.abs(v)<1.5?9:0);if(c<bd){bd=c;b=h}}if(b<0)break;T[b]=T[b]===13||T[b]===12?21:19;old.add(b);if(T.wall)T.wall[b]=1}}
  return line.size}
// 관문과 둘레 6칸을 막았을 때 한쪽에서 다른 쪽까지 돌아가는 칸 수(다른 관문도 닫힌 것으로 본다). 999 = 돌아갈 길 없음, -1 = 한쪽이 막힌 관문. 원작은 49~103칸
function detour(T,g,gates=[]){const land=t=>WALK(t)||t===12||t===13,shut=new Set();for(const c of[g,...gates])for(const h of nearSet(c,1))shut.add(h);const L=[];for(const n of nearSet(g,2)){if(shut.has(n)||!land(T[n]))continue;const d=new Map([[n,0]]),q=[n];for(let i=0;i<q.length;i++)for(let z=0;z<6;z++){const m=NB[q[i]*6+z];if(m>=0&&!shut.has(m)&&!d.has(m)&&land(T[m])){d.set(m,d.get(q[i])+1);q.push(m)}}if(q.length>=40)L.push([n,d])}
  let w=0;for(const[,d]of L)for(const[n]of L)w=Math.max(w,d.has(n)?d.get(n):999);return w<12?-1:w}
// ── 간격 ── 원작 성은 실제 거리보다 고르게 퍼져 있다(가장 가까운 성까지 최소 15칸, 가운데값 20칸). 붙은 성을 서로 밀어 빈 땅으로 보낸다
// L: {x,y,fix,gap}. 원래 자리로 당기는 힘을 조금 두어 동서남북 차례는 지킨다
function relax(L,D,cap,good){const home=L.map(p=>[p.x,p.y]);for(let it=0;it<160;it++){for(let i=0;i<L.length;i++)for(let j=i+1;j<L.length;j++){const a=L[i],b=L[j];if(a.fix&&b.fix)continue;let dx=(b.x-a.x)*.866,dy=b.y-a.y,d=Math.hypot(dx,dy);const G=D*(a.w||1)*(b.w||1);if(d>=G)continue;if(d<.01){dx=.7;dy=.7;d=1}
      const m=(G-d)/2*.45,fa=a.fix?0:b.fix?2:1,fb=b.fix?0:a.fix?2:1,put=(p,k,x,y)=>{x=Math.max(11,Math.min(S-12,x));y=Math.max(11,Math.min(S-12,y));if(Math.hypot(x-home[k][0],y-home[k][1])<=cap&&good(x,y))p.x=x,p.y=y};
      put(a,i,a.x-dx/d*m*fa/.866,a.y-dy/d*m*fa);put(b,j,b.x+dx/d*m*fb/.866,b.y+dy/d*m*fb)}
    L.forEach((p,i)=>{if(!p.fix){const x=p.x+(home[i][0]-p.x)*.012,y=p.y+(home[i][1]-p.y)*.012;if(good(x,y))p.x=x,p.y=y}})}
  return L}
// 성에서 가장 가까운 두 성으로 가도를 잇는다. 원작 사이의 길은 건드리지 않는다
function roads(T,places,sel){const cs=places.filter(p=>p.k===CITY),done=new Set();for(const a of cs){const o=cs.filter(b=>b!==a).sort((u,v)=>hexDist(a.c,u.c)-hexDist(a.c,v.c)).slice(0,2);for(const b of o){const key=Math.min(a.c,b.c)+"/"+Math.max(a.c,b.c);if(done.has(key)||!sel(a,b))continue;done.add(key);
      const prev=new Int32Array(N).fill(-1),d=new Float64Array(N).fill(1e9),bk=[[a.c]];d[a.c]=0;let hit=false;for(let q=0;q<bk.length&&!hit&&q<400;q++)if(bk[q])for(const h of bk[q]){if(Math.floor(d[h]*2)!==q)continue;if(h===b.c){hit=true;break}for(let j=0;j<6;j++){const n=NB[h*6+j];if(n<0||!WALK(T[n]))continue;const c=d[h]+(T[n]===2||T[n]===11?.5:COST[T[n]]);if(c<d[n]){d[n]=c;prev[n]=h;const z=Math.floor(c*2);(bk[z]||(bk[z]=[])).push(n)}}}
      if(hit)for(let h=prev[b.c];h>=0&&h!==a.c;h=prev[h])if(T[h]>=1&&T[h]<=7)T[h]=2;else if(T[h]===13)T[h]=12;else if(T[h]>=8&&T[h]<=10)T[h]=11}}}
// ── 1. 전체지도에서 220x220을 잘라 온다 ───────────────────────────────
function crop(W,ox,oy,opt={}){const T=new Uint8Array(N),src=new Int32Array(N).fill(-1),orig=ox===0&&oy===0,stat={};
  for(let h=0;h<N;h++){const x=h%S+ox,y=(h/S|0)+oy;if(x>=0&&x<S&&y>=0&&y<S){const s=y*S+x;src[h]=s;T[h]=!orig&&W.rim[s]?W.rim[s]:W.t[(y-W.Y0)*W.W+x-W.X0]}else T[h]=W.t[(y-W.Y0)*W.W+x-W.X0]}
  const A=new Int32Array(N).fill(-1),places=[],id=new Int32Array(501).fill(-1);
  const cellOf=s=>{const x=s%S-ox,y=(s/S|0)-oy;return x>=0&&x<S&&y>=0&&y<S?y*S+x:-1};
  if(!orig)closeEdge(T);
  // 원작 영역: 중심과 둘레가 창 안에 온전히 남은 것만
  const lost=[],wholeN=new Int32Array(501),keptN=new Int32Array(501);for(let s=0;s<N;s++)if(W.a0[s])wholeN[W.a0[s]]++;for(let h=0;h<N;h++)if(src[h]>=0&&W.a0[src[h]]&&OPEN(T[h]))keptN[W.a0[src[h]]]++;
  for(let i=1;i<=343;i++){const a=W.area[i],c=cellOf(a[2]),k=W.t[((a[2]/S|0)-W.Y0)*W.W+a[2]%S-W.X0];let ok=c>=0&&T[c]===k;if(ok&&k===CITY)for(let j=0;j<6;j++){const n=NB[c*6+j];if(n<0||T[n]!==CITY)ok=false}
    if(ok&&keptN[i]<14)ok=false;
    if(ok){id[i]=places.length;places.push({n:a[0],c,k,s:k===CITY?2:0,o:i,b:a[1]})}else if(c>=0||keptN[i])lost.push(i)}
  for(let h=0;h<N;h++){const s=src[h];if(s<0||!OPEN(T[h]))continue;if(W.a0[s]&&id[W.a0[s]]>=0)A[h]=id[W.a0[s]]}
  // 중심을 잃은 거점의 건물 자국은 땅으로
  for(let h=0;h<N;h++)if(T[h]>=15&&T[h]<=18&&!(places.some(p=>p.c===h||(p.k===CITY||p.k===GATE)&&A[h]===id[p.o])))T[h]=T[h]===PORT?14:1;
  // 이웃에 이민족 성만 있는 것도 원작 그대로 둔다
  let sample=0,town=0,port=0,pass=0,named=0;
  if(!orig){
    // 갇힌 주머니(주 덩어리와 끊긴 20칸 미만)는 닫는다
    const kc=new Set(places.map(p=>p.c));pass=join(T,h=>kc.has(h),h=>{const x=h%S+ox,y=(h/S|0)+oy;return W.e[(y-W.Y0)*W.W+x-W.X0]===0});for(let h=0;h<N;h++)if(!OPEN(T[h]))A[h]=-1;
    const used=new Set(),room=()=>343-places.length;
    // 이름난 자리: 큰 성부터. 원작 영역 안이면 그 영역을 나눠 갖는다. 다른 성과 7칸은 떨어지게 조금 비켜 세우고, 자리가 없으면 이름을 살려 마을로 둔다
    const gap=(c,g=11)=>!places.some(q=>q.k===CITY&&q.c!==c&&hexDist(q.c,c)<g);
    const nw=W.nw.filter(p=>!p.e||p.e===(opt.era||3)).sort((a,b)=>(b.isl||0)-(a.isl||0)||(b.as?1:0)-(a.as?1:0)||b.s-a.s);
    const LL=places.filter(q=>q.k===CITY).map(q=>({x:q.c%S,y:q.c/S|0,fix:1}));for(const p of nw)if(!p.as&&p.k===CITY){const x=p.x-ox,y=p.y-oy;if(x>=4&&x<S-4&&y>=4&&y<S-4)LL.push(p.mv={x,y,fix:!!p.isl})}relax(LL,14,18,(x,y)=>{const h=Math.round(y)*S+Math.round(x);return WALK(T[h])});
    for(const p0 of nw){const p=p0.mv?{...p0,x:Math.round(p0.mv.x)+ox,y:Math.round(p0.mv.y)+oy}:p0;delete p0.mv;
      if(p.as){const q=places.find(q=>q.n===p.as&&q.o);if(q&&!(q.k===TOWN&&p.s>1&&!gap(q.c,10))){q.n=p.n;q.name=1;if(q.k===TOWN&&ringOk(T,q.c)&&gap(q.c,10)){q.k=CITY;q.s=p.s;q.up=1;stampCity(T,q.c);sample++}else if(q.k===CITY)q.s=p.s;else named++;continue}if(!q)continue}
      const x=p.x-ox,y=p.y-oy;if(x<4||x>=S-4||y<4||y>=S-4)continue;
      if(p.isl){island(T,places,p,y*S+x);sample++;continue}
      const c=nearest(y*S+x,h=>T[h]>=1&&T[h]<=11&&ringOk(T,h)&&!places.some(q=>hexDist(q.c,h)<4),9);if(c<0)continue;
      if(A[c]>=0){const a=A[c];for(let h=0;h<N;h++)if(A[h]===a)A[h]=-1}
      if(p.k===GATE){T[c]=GATE;places.push({n:p.n,c,k:GATE,nw:1,name:1});continue}
      let c1=-1;if(places.filter(q=>q.k===CITY).length<CAP)for(const g of p.s>1?[11,10,9,8]:[11,10])if(c1<0)c1=nearest(y*S+x,h=>T[h]>=1&&T[h]<=11&&ringOk(T,h)&&gap(h,g)&&!places.some(q=>hexDist(q.c,h)<4),p.s>1?14:9);
      if(c1<0){T[c]=TOWN;places.push({n:p.n,c,k:TOWN,nw:1,name:1});named++;continue}
      stampCity(T,c1);places.push({n:p.n,c:c1,k:CITY,s:p.s,nw:1,name:1});sample++}
    // 원작 가장자리의 산이 실제 지형으로 바뀌어 원작 관문 곁이 뚫렸으면 그 관문에도 줄기를 세운다
    places.whole=1;{const gs=places.filter(p=>p.k===GATE),bad=new Set(gs.filter(p=>p.o&&detour(T,p.c,gs.filter(q=>q!==p).map(q=>q.c))<40));wings(T,places,p=>!p.o||bad.has(p))}for(let h=0;h<N;h++)if(!OPEN(T[h]))A[h]=-1;
    // 성이 모자라면(원작 간격 43칸보다 멀면) 이름 없는 성을 더 놓는다
    const sp=spread(T,places.map(p=>p.c),h=>OPEN(T[h]));
    port=addPorts(T,places,40,(c,i)=>{T[c]=PORT;return{n:"새 항구 "+(i+1),c,k:PORT,nw:1}});
    county(T,places,W,[opt.era===7||!opt.era||opt.era===3?"samguk":"imjin","liao"],(x,y)=>{x-=ox;y-=oy;return x<5||y<5||x>=S-5||y>=S-5?-1:y*S+x},CAP,GAP,h=>A[h]<0);
    const need=h=>A[h]<0;let area=0;for(let h=0;h<N;h++)if(A[h]<0&&WALK(T[h]))area++;
    town=fill(T,places,Math.max(84,area/Math.max(1,room())*1.15),room(),direct(T,places),ox*7+oy,need);
  }
  // 성이 없는 넓은 땅의 마을을 성으로 올린다
  let up=0;const cityNo=()=>places.filter(p=>p.k===CITY).length;
  if(!orig){const cs=places.filter(p=>p.k===CITY).map(p=>p.c);
    if(!cs.length){let b=null,bd=1e9;for(const p of places){const d=hexDist(p.c,110*S+110);if(p.k===TOWN&&ringOk(T,p.c)&&d<bd){bd=d;b=p}}if(b){b.k=CITY;b.s=1;b.up=1;stampCity(T,b.c);cs.push(b.c);up++}}
    const goal=Math.min(51,places.length>>2);   // 원작과 같은 수까지. 성 하나에 영역 4개는 있게 하고, 다른 성에서 13칸 넘게 떨어진 마을만 올린다
    for(let g=0;g<60&&cityNo()<goal;g++){let best=-1,bd=13;places.forEach((p,i)=>{if(p.k!==TOWN||!ringOk(T,p.c))return;let d=1e9;for(const c of cs)d=Math.min(d,hexDist(c,p.c));if(d>bd&&d<1e9){bd=d;best=i}});if(best<0)break;const p=places[best];p.k=CITY;p.s=1;p.up=1;stampCity(T,p.c);cs.push(p.c);up++}}
  if(!orig)roads(T,places,(a,b)=>!a.o||!b.o);
  const zone=Uint8Array.from({length:N},(_,h)=>jpBit(W,h%S+ox,(h/S|0)+oy));const R=settle(T,places,{A,zone});if(orig){R.base=Int32Array.from(places,p=>places.findIndex(q=>q.k===CITY&&q.b===p.b));}
  // 끊긴 연결: 원작 이웃 가운데 창 밖으로 나간 것
  let cutLinks=0;for(let i=1;i<=343;i++)if(id[i]>=0)for(const j of W.area[i][3])if(id[j]<0)cutLinks++;
  homes(R);R.jp=places.map(p=>jpBit(W,p.c%S+ox,(p.c/S|0)+oy));R.edge=border(R);R.src=src;R.stat={kept:places.filter(p=>p.o).length,keptCity:places.filter(p=>p.o&&p.k===CITY).length,lostCity:51-places.filter(p=>p.o&&p.k===CITY).length,sample,town,port,up,cutLinks,pass,named};return R}
// ── 2. 한 부분을 k배로 키운다 ─────────────────────────────────────────
// 이름난 지형을 새긴다. 자리는 「성 이름」이나 [성 이름,dx,dy], 숫자 둘이면 기본 배율 지도의 칸
//  강  [이름,"강",점들]            폭 2의 강   길 [이름,"길",점들] 산에서는 산길, 평지에서는 가도, 물에서는 여울
//  땅  [이름,"땅",지형,자리,rx,ry]  가장자리가 고르지 않은 타원   벼랑 [이름,"벼랑",자리,반지름] 물가를 절벽으로(나루 한 곳은 남김)
//  수역 [이름,"수역",자리,rx,ry,넓힐 칸,설명] 그 타원 안의 격류를 큰 강으로 바꾸고 강가를 넓힌다(해전). river에 적어 거점보다 먼저 판다
//  골  [이름,"골",자리,반지름]      산으로 둘러싸이고 한쪽만 열린 골짜기
// 포위점령 예외(원작 지역 표 flags 0x40): 지도 테두리 지역은 포위점령으로 넘어가지 않고, 남의 땅이면 빠져나갈 길이 된다.
// 지도가 바뀌면 다시 매긴다: 지도 끝에서 주인 없는 칸(과 거기 닿은 이민족 땅)만 지나 2칸 이상 닿는 지역. 이민족 땅은 늘 예외
// 바깥 땅: 지도 끝과 이어진, 일곱 칸이 모두 주인 없는 자리. 여기에 두 칸 안으로 닿은 지역만 포위점령 예외로 둔다(mapfix1230, 사용자 「포위점령 꺼짐 비트는 가급적이면 테두리 영역만 설정해서 직관성을 높여야해」).
// 한 칸 폭의 산줄기를 타고 안으로 새지 않는다. 원작의 예외 65곳 가운데 47곳이 이 규칙으로 나오고, 이 규칙에 드는 원작 지역은 모두 예외다
function outside(A){const six=h=>[0,1,2,3,4,5].map(j=>NB[h*6+j]).filter(n=>n>=0),none=h=>A[h]<0,rim=h=>Math.min(h%S,S-1-h%S,h/S|0,S-1-(h/S|0)),wide=h=>none(h)&&six(h).every(none),on=new Uint8Array(N),w=[];
  for(let h=0;h<N;h++)if(rim(h)<=1&&wide(h)){on[h]=1;w.push(h)}for(let i=0;i<w.length;i++)for(const n of six(w[i]))if(!on[n]&&wide(n)){on[n]=1;w.push(n)}
  let ring=w.slice();for(let r=0;r<2;r++){const next=[];for(const h of ring)for(const n of six(h))if(!on[n]){on[n]=1;next.push(n)}ring=next}const s=new Set();for(let h=0;h<N;h++)if(A[h]>=0&&(on[h]||rim(h)<=1))s.add(A[h]);return s}
function border(R){const{A,places}=R,tribe=i=>places[i].b>46&&places[i].b<52,O=outside(A);return places.map((p,i)=>O.has(i)&&!(places.inner&&places.inner.has(p.n))||tribe(i)||!!places.exit&&places.exit.has(p.n))}   // inner·exit = 전장이 손으로 적은 값(tune)
// 포위점령 점검(imjin1226-27, 사용자 「부산항 먹으면 왜 포위점령이지? … 이렇게 지역인접선을 정하면안돼」): 거점 하나가 넘어가면 밖(예외 지역)과 끊겨 저절로 넘어가는 지역.
// 규칙은 모드의 포위점령 도우미(src/encircle_core.h gain)와 같다. 같은 답인지는 encircle_audit.cpp로 본다. 원작 343지역에는 한 건(상용→석)뿐이다
function pockets(R){const n=R.places.length,out=[];for(let a=0;a<n;a++){const seen=new Uint8Array(n),q=[];seen[a]=1;for(let i=0;i<n;i++)if(R.edge[i]&&i!==a){seen[i]=1;q.push(i)}for(const i of q)for(const j of R.adj[i])if(!seen[j]){seen[j]=1;q.push(j)}
  const g=[];for(let i=0;i<n;i++)if(!seen[i])g.push(i);if(g.length)out.push([a,g])}return out}
const nearSet=(h,r)=>{const s=new Set([h]);let q=[h];for(let i=0;i<r;i++){const z=[];for(const c of q)for(let j=0;j<6;j++){const n=NB[c*6+j];if(n>=0&&!s.has(n)){s.add(n);z.push(n)}}q=z}return s};
// 격전지(map1225-24·25, 사용자 「삼국지14는 인접거점 싸움이야」 「중요한건 주요 전장 거점 테두리 수정이야」): field = {성:[[거점 이름,dx,dy,땅?],…]}. 성을 이름 있는 인접 거점으로 두른다.
// 원작은 싸우는 칸의 지역과 인접 지역(여덟까지)의 점령률을 더해 공격에 곱한다(2B2A90). 원작 성의 인접 지역은 3~5곳(많으면 7), 영역은 61~188칸(가운데 103)이다(대도서관 data_formats_game.md 7.1). 땅을 적으면 그 거점 둘레를 그 땅으로 만든다
function fields(T,places,B,said,last){for(const n in B.field||{}){const p=places.find(p=>p.n===n);if(!p){if(last)said.push('격전지가 없음 '+n);continue}
  const near=nearSet(p.c,4),reach=new Set([p.c]),z=[p.c];for(let i=0;i<z.length;i++)for(let j=0;j<6;j++){const u=NB[z[i]*6+j];if(u>=0&&!reach.has(u)&&hexDist(p.c,u)<18&&(WALK(T[u])||T[u]===12||T[u]===13)){reach.add(u);z.push(u)}}
  for(const[m,dx,dy,land,to]of B.field[n]){if(places.some(q=>q.n===m)){if(!last&&!places.find(q=>q.n===m).spot)said.push('이미 있는 거점 '+m);continue}const x=p.c%S+dx,y=(p.c/S|0)+dy;if(x<7||y<7||x>=S-7||y>=S-7){if(last)said.push('지도 밖 '+m);continue}
    const free=(h,g)=>!wallAt(T,h)&&!near.has(h)&&!places.some(q=>q!==p&&hexDist(q.c,h)<g),dry=(h,k)=>{let l=0;for(let j=0;j<6;j++)if(WALK(T[NB[h*6+j]]))l++;return l>=k};
    let c=-1;for(const[r,g,k]of last?[[4,5,4],[6,4,3],[7,4,2]]:[[4,5,4]])if((c=nearest(y*S+x,h=>T[h]>=1&&T[h]<=11&&T[h]!==2&&free(h,g)&&dry(h,k)&&reach.has(h),r))>=0)break;if(c<0){if(last)said.push('자리가 없음 '+n+'의 '+m);continue}
    if(land)for(const h of nearSet(c,1))if(!WATER(T[h])&&T[h]!==2&&T[h]!==11&&!wallAt(T,h)&&T[h]<15)T[h]=land;
    T[c]=TOWN;places.push({n:m,c,k:TOWN,s:2,hist:1,name:1,spot:n,to})}}}
// 격전지 거점의 영역을 성의 영역까지 걸어갈 수 있는 칸으로 잇는다. 사이에 낀 남의 칸은 그 거점의 땅이 된다
function fieldEdges(T,places,B,A){const go=h=>WALK(T[h])||T[h]===12||T[h]===13;for(const n in B.field||{}){const ci=places.findIndex(p=>p.n===n);if(ci<0)continue;
  const sib=new Set(B.field[n].map(([m])=>places.findIndex(p=>p.n===m)));
  for(const strict of[1,0])for(const[m]of B.field[n]){const si=places.findIndex(p=>p.n===m);if(si<0||places[si].k!==TOWN)continue;const touch=h=>{for(let j=0;j<6;j++){const u=NB[h*6+j];if(u>=0&&A[u]===ci)return true}return false};
    let have=0;for(let h=0;h<N;h++)if(A[h]===si&&touch(h))have++;if(have>=(strict?3:1))continue;
    const held=h=>places.some((q,i)=>i!==si&&i!==ci&&hexDist(q.c,h)<2),pv=new Map(),z=[];for(let h=0;h<N;h++)if(A[h]===si){pv.set(h,-1);z.push(h)}let hit=-1;
    for(let i=0;i<z.length&&hit<0;i++){if(touch(z[i])){hit=z[i];break}for(let j=0;j<6;j++){const u=NB[z[i]*6+j];if(u<0||pv.has(u)||!go(u)||held(u)||strict&&A[u]!==si&&sib.has(A[u])||hexDist(u,places[ci].c)<(strict?3:2)||hexDist(u,places[si].c)>13)continue;pv.set(u,z[i]);z.push(u)}}
    if(hit<0)continue;const add=[];for(let h=hit;h>=0;h=pv.get(h))add.push(h);for(const h of[...add])for(let j=0;j<6;j++){const u=NB[h*6+j];if(u>=0&&A[u]!==si&&A[u]>=0&&!sib.has(A[u])&&go(u)&&!held(u)&&(touch(u)||h===hit)&&hexDist(u,places[ci].c)>=3)add.push(u)}
    for(const h of add)A[h]=si}}
  // 떨어져 나간 조각은 맞닿은 영역에 준다
  for(let it=0;it<4;it++){let any=0;const seen=new Uint8Array(N);places.forEach((p,i)=>{const z=[p.c];if(A[p.c]!==i)return;seen[p.c]=1;for(let k=0;k<z.length;k++)for(let j=0;j<6;j++){const u=NB[z[k]*6+j];if(u>=0&&!seen[u]&&A[u]===i){seen[u]=1;z.push(u)}}});
    for(let h=0;h<N;h++)if(A[h]>=0&&!seen[h])for(let j=0;j<6;j++){const u=NB[h*6+j];if(u>=0&&seen[u]&&A[u]!==A[h]&&(places[A[u]].k!==CITY||hexDist(h,places[A[u]].c)<5)&&(places[A[u]].k===PORT)===BIGW(T[h])){A[h]=A[u];any++;break}}if(!any)break}
  return A}
function carve(T,places,B,k,F,marks,to,mv){const f=k/B.k,sm=smooth(B.seed+30,3),keep=new Set();places.forEach(p=>{keep.add(p.c);for(let j=0;j<6;j++)keep.add(NB[p.c*6+j])});
  const at=a=>{if(a.w)return to(a.w);if(typeof a==="string")a=[a,0,0];if(typeof a[0]==="string"){const p=places.find(p=>p.n===a[0]);return p?[p.c%S+a[1]*f,(p.c/S|0)+a[2]*f]:null}return mv?mv(a):[(a[0]-110)*f+110,(a[1]-110)*f+110]};
  const cell=(x,y)=>{x=Math.round(x);y=Math.round(y);return x>=0&&x<S&&y>=0&&y<S?y*S+x:-1};
  const walk=(pts,put)=>{let q=null,last=-1;for(const a of pts){const p=at(a);if(!p){q=null;last=-1;continue}if(q){const m=Math.ceil(Math.hypot(p[0]-q[0],p[1]-q[1])*2)||1;for(let i=0;i<=m;i++){const u=i/m,w=Math.sin(u*Math.PI)*1.6,x=q[0]+(p[0]-q[0])*u,y=q[1]+(p[1]-q[1])*u,h=cell(x+sm(Math.min(S-1,Math.max(0,x|0)),Math.min(S-1,Math.max(0,y|0)))*w,y+sm(Math.min(S-1,Math.max(0,y|0)),Math.min(S-1,Math.max(0,x|0)))*w);
        if(h<0)continue;if(last>=0&&hexDist(last,h)>1){let g=last;for(let z=0;z<9&&hexDist(g,h)>1;z++){let b=g,bd=1e9;for(let j=0;j<6;j++){const n=NB[g*6+j];if(n>=0&&hexDist(n,h)<bd){bd=hexDist(n,h);b=n}}g=b;put(g)}}put(h);last=h}}q=p}};
  const sea=t=>t===14||t===24,mark=(n,c,t)=>{if(c>=0&&n)marks.push({n,c,t})};
  const laid=T.laid=T.laid||[];let ink=null;   // land_check.js: 새긴 땅이 끝까지 남았는지 잰다
  for(const[n,op,a,b,rx,ry,note]of F){ink={n,at:typeof b==="object"?b:a,op,kind:op==="땅"||op==="뭍"?a:0,cells:[],pts:op==="길"?a:null,why:{}};laid.push(ink);
    if(op==="강"){walk(a,h=>{ink.cells.push(h);for(const g of[h,NB[h*6+1]])if(g>=0&&!sea(T[g])&&!keep.has(g)&&T[g]!==2&&T[g]!==11)T[g]=wallAt(T,g)?21:13});const m=a[a.length>>1],p=at(m);if(p)mark(n,cell(p[0],p[1]),b)}
    else if(op==="산"){walk(a,h=>{ink.cells.push(h);for(const g of nearSet(h,3)){const d=hexDist(g,h);if(!keep.has(g)&&!WATER(T[g])&&T[g]!==2&&T[g]!==11){if(d<=1)T[g]=19;else if(T[g]!==19)T[g]=d===2?10:T[g]===10?10:9}}});const p=at(a[a.length>>1]);if(p)mark(n,cell(p[0],p[1]),b)}
    else if(op==="길"){walk(a,h=>{ink.cells.push(h);if(places.off&&places.off.has(h)&&wallAt(T,h)){T.wall[h]=0;T[h]=8}if(keep.has(h)||wallAt(T,h)||sea(T[h])||T[h]===2||T[h]===11||T[h]===12)return;T[h]=WATER(T[h])?12:T[h]>=8?11:2});const p=at(a[a.length>>1]);if(p)mark(n,cell(p[0],p[1]),b)}
    else if(op==="땅"){const p=at(b);if(!p)continue;const X=rx*f,Y=ry*f;for(let y=Math.floor(p[1]-Y-2);y<=p[1]+Y+2;y++)for(let x=Math.floor(p[0]-X-2);x<=p[0]+X+2;x++){const h=cell(x,y);if(h>=0&&((x-p[0])/X)**2+((y-p[1])/Y)**2+sm(x,y)*.35<1){ink.cells.push(h);const w=keep.has(h)?"거점":wallAt(T,h)?"벽":a!==24&&WATER(T[h])?"물":T[h]===2||T[h]===11?"길":"";if(w)ink.why[w]=(ink.why[w]||0)+1}if(h<0||keep.has(h)||wallAt(T,h)||(a===24?T[h]!==14:WATER(T[h])||T[h]===2||T[h]===11))continue;const d=((x-p[0])/X)**2+((y-p[1])/Y)**2;if(d+sm(x,y)*.35<1)T[h]=a}mark(n,cell(p[0],p[1]),note)}
    // 뭍: 물이나 산을 걸을 수 있는 땅으로 바꾼다(작은 섬을 성 하나와 마을 넷이 설 만큼 키울 때)
    else if(op==="뭍"){const p=at(b);if(!p)continue;for(let h=0;h<N;h++){const x=h%S-p[0],y=(h/S|0)-p[1],d=(x/(rx*f))**2+(y/(ry*f))**2;if(!keep.has(h)&&d+sm(h%S,h/S|0)*.2<1&&ink.cells.push(h))T[h]=d>.75&&a!==14?1:a}mark(n,cell(p[0],p[1]),note)}
    else if(op==="벼랑"){const p=at(a);if(!p)continue;const c=cell(p[0],p[1]);let gate=-1,gd=1e9;const L=[];for(let h=0;h<N;h++)if(hexDist(h,c)<=b*f&&T[h]>=1&&T[h]<=11&&!keep.has(h)){let w=0;for(let j=0;j<6;j++){const g=NB[h*6+j];if(g>=0&&sea(T[g]))w=1}if(w){L.push(h);if(hexDist(h,c)<gd){gd=hexDist(h,c);gate=h}}}for(const h of L)if(hexDist(h,gate)>1)T[h]=20;if(L.length)mark(n,L[L.length>>2],rx)}
    else if(op==="수역"){const p=at(a);if(!p)continue;const X=b*f,Y=rx*f,d=Math.round(ry*f),In=h=>((h%S-p[0])/X)**2+(((h/S|0)-p[1])/Y)**2<1,big=[];
      // 싸움터의 물을 배가 다니는 물로 넓힌다: 격류는 큰 강으로, 강가는 d칸 물러난다(가운데일수록 넓다). 물에 둘러싸인 조각 땅은 물로
      for(let h=0;h<N;h++)if((T[h]===14||T[h]===24)&&In(h)){T[h]=14;big.push(h)}
      const dist=new Int32Array(N).fill(-1);for(const h of big)dist[h]=0;for(let i=0;i<big.length;i++){const h=big[i],lim=d*Math.min(1,1.6*(1-Math.sqrt(((h%S-p[0])/X)**2+(((h/S|0)-p[1])/Y)**2)))+sm(h%S,h/S|0)*1.5;if(dist[h]+1>lim)continue;for(let j=0;j<6;j++){const n=NB[h*6+j];if(n>=0&&dist[n]<0&&In(n)&&!keep.has(n)){dist[n]=dist[h]+1;T[n]=14;big.push(n)}}}
      const was=new Uint8Array(N);for(let h=0;h<N;h++)if(In(h)&&!sea(T[h])&&!was[h]){const c=[h];was[h]=1;let out=false;for(let i=0;i<c.length;i++)for(let j=0;j<6;j++){const n=NB[c[i]*6+j];if(n<0||!In(n)){out=true;continue}if(!sea(T[n])&&!was[n]){was[n]=1;c.push(n)}}if(!out&&c.length<40&&!c.some(q=>keep.has(q)))for(const q of c)T[q]=14}
      mark(n,cell(p[0],p[1]),note)}
    else if(op==="이름"){const p=at(a[a.length>>1]);if(p)mark(n,cell(p[0],p[1]),b)}
    else if(op==="골"){const p=at(a);if(!p)continue;const c=cell(p[0],p[1]),r=Math.max(3,Math.round(b*f));for(let h=0;h<N;h++){const d=hexDist(h,c);if(d>r||keep.has(h)||WATER(T[h]))continue;const up=h%S===c%S||h%S===c%S+1;T[h]=d<=r-2?1:up&&h<c?1:d===r?10:19}mark(n,c,rx)}
  }}
// 전체지도에서 원작 밖의 땅을 키울 때: 고른 자리의 실제 지형을 「원작 자리」처럼 만들어 넘긴다. 원작 거점은 자리를 직접 고를 때(free)만 옮겨 온다
// warp: 전장을 체험하는 게임이므로 거리와 방향은 적당히 바꾼다(사용자 2026-12-23 「한반도가 우하단으로 기울어져있잖아 이걸 직선으로 곧바로 세워서 일본 후쿠오카랑 쿄토 지역 조금 땡길 수 있나 게임적허용으로」).
// from = 창의 x, rows = [그린 y, from마다 그린 x](사이 줄은 섞는다), lift = 창의 x마다 위로 올리는 칸. fwd는 창 → 그린 자리, inv는 그 반대다
const seg=(P,Q,x)=>{let i=1;while(i<P.length-1&&x>P[i])i++;return Q[i-1]+(x-P[i-1])*(Q[i]-Q[i-1])/(P[i]-P[i-1])};
const rowAt=(M,y)=>{const[a,b]=M.rows,u=Math.max(0,Math.min(1,(y-a[0])/(b[0]-a[0])));return a[1].map((v,i)=>v+(b[1][i]-v)*u)},liftAt=(M,x)=>Math.max(0,Math.min(M.lift[2],(x-M.lift[0])/(M.lift[1]-M.lift[0])*M.lift[2]));
// tall = [옛 y, 새 y]: 한반도를 위아래로 늘린다(사용자 2026-12-23 「제주도는 살짝만 보여도 되니까 위아래로 쭉쭉」). 만주는 조금 줄이고 제주도는 맨 아래에 걸린다
const fwd=(M,x,y)=>{if(!M)return[x,y];y-=liftAt(M,x);return[seg(M.from,rowAt(M,y),x),M.tall?seg(M.tall[0],M.tall[1],y):y]},inv=(M,u,v)=>{if(!M)return[u,v];if(M.tall)v=seg(M.tall[1],M.tall[0],v);const x=seg(rowAt(M,v),M.from,u);return[Math.round(x),Math.round(v+liftAt(M,x))]};
const KR={from:[12,36,63,76,100,114,155,160,168,184,235,250],lift:[158,168,10],strait:[151,173],tall:[[48,92,157,167,185],[42,80.75,168.9,175,185]],
  rows:[[88,[0,24,60,67,80,109,196,200,206,216,260,275].map(x=>x/1.6+52)],[130,[3,26,48,55,60,68,156,166,179,190,211,222].map(x=>x/1.6+52)]]};
function windowWorld(W,ox,oy,id,lines,free,cut,M){const t=new Uint8Array(N),jp=new Uint8Array(N);for(let h=0;h<N;h++){let[x,y]=inv(M,h%S,h/S|0);if(cut&&x>=cut[0]&&x<=cut[2]&&y>=cut[1]&&y<=cut[3])t[h]=1;x+=ox;y+=oy;jp[h]=jpBit(W,x,y);const c=t[h];
    t[h]=x>=0&&x<S&&y>=0&&y<S&&W.rim[y*S+x]?W.rim[y*S+x]:x<W.X0||y<W.Y0||x>=W.X0+W.W||y>=W.Y0+W.H?23:W.t[(y-W.Y0)*W.W+x-W.X0];if(c&&(M?t[h]!==14&&t[h]!==24:WALK(t[h])))t[h]=23}
  // 넓히고 줄인 지도에서는 버려지는 바다가 없게 한다. 한반도 쪽 바다와 일본 쪽 바다는 대마도 둘레에서만 이어진다
  if(M){for(let h=0;h<N;h++)if(t[h]===23||t[h]===22)t[h]=14;for(let h=0;h<N;h++){const y=h/S|0;if(y>=M.strait[0]&&y<=M.strait[1]||t[h]!==14)continue;for(let j=0;j<6;j++){const n=NB[h*6+j];if(n>=0&&jp[n]!==jp[h]){t[h]=23;break}}}}
  const sh=L=>(L||[]).map(p=>{if(p.pts)return{...p,pts:p.pts.map(q=>fwd(M,q[0]-ox,q[1]-oy))};if(p.x===undefined)return{...p};const[x,y]=fwd(M,p.x-ox,p.y-oy);return{...p,x:Math.round(x),y:Math.round(y)}}).filter(p=>p.pts||p.x>=0&&p.x<S&&p.y>=0&&p.y<S);
  return{...W,t,jpw:jp,W:S,H:S,X0:0,Y0:0,area:W.area.map(a=>{if(!a||!free)return null;const x=a[2]%S-ox,y=(a[2]/S|0)-oy;return x>=0&&x<S&&y>=0&&y<S?[a[0],a[1],y*S+x,a[3]]:null}),hist:{[id]:free?sh(W.nw.filter(p=>!p.as&&(!p.e||p.e===3))).map(p=>({...p,s:p.s||1,f:""})):sh(W.hist[id]),line:sh(W.hist[lines])}}}
// 아무 자리나: 전체지도 칸 (cx,cy)를 가운데로 k배. 색은 원작에서 딸려 있던 성으로 나눈다
const PAL=["#4f7fd0","#d0533f","#3f9a5c","#e0b13a","#9a63c9","#3aa6a6","#c77b3b","#7a8791","#b04a86","#7f9a3a"];
function pickBattle(W,cx,cy,k){const w=Math.floor(S/k),cl=(v,a,b)=>Math.max(a,Math.min(b,v));cx=cl(cx,W.X0+w/2,W.X0+W.W-w/2);cy=cl(cy,W.Y0+w/2,W.Y0+W.H-w/2);
  const ox=cl(Math.round(cx-S/2),W.X0,W.X0+W.W-S)&~1,oy=cl(Math.round(cy-S/2),W.Y0,W.Y0+W.H-S),own={},side={};Object.values(W.city).forEach((n,i)=>{own[n]=n;side[n]=PAL[i%PAL.length]});
  return{id:"free",free:1,name:"내가 고른 자리",year:"",base:"고른 시나리오 그대로",view:[ox,oy],cx:cx-ox,cy:cy-oy,k,seed:77,own,side,land:[]}}
// focus = {x:[가운데 칸, 너비, 더 키우는 정도], y:…}: 싸움의 가운데를 돋보기처럼 더 키우고 가장자리를 줄인다(사용자 2026-12-23 「구도만 유지하고 위치는 게임적 허용으로 조금 퍼뜨려봐」).
// 가로와 세로를 따로, 늘 앞으로만 늘리므로 누가 누구의 위·옆인지는 바뀌지 않는다. to = 원작 칸 → 지도 칸, from = 그 반대
function lens(o,w,k,F){if(!F)return{to:v=>(v-o)*k,from:u=>o+u/k};const n=w*8,A=[0];for(let i=0;i<n;i++)A.push(A[i]+1+F[2]*Math.exp(-(((o+(i+.5)/8-F[0])/F[1])**2)));const q=w*k/A[n];
  return{to:v=>{const t=(v-o)*8;if(t<=0)return t/8*k;if(t>=n)return w*k+(t-n)/8*k;const i=t|0;return(A[i]+(A[Math.min(n,i+1)]-A[i])*(t-i))*q},from:u=>{const v=u/q;if(v<=0)return o+u/k;if(v>=A[n])return o+w+(u-w*k)/k;let a=0,b=n;while(b-a>1){const m=a+b>>1;if(A[m]<=v)a=m;else b=m}return o+(a+(v-A[a])/(A[b]-A[a]))/8}}}
// ── 성 배치 규칙 ── (사용자 2026-12-24 map1224-2) 성 간격 17칸 이상(원작 평원-남피·신야-양양을 hexDist로 재면 17), 성마다 마을 4곳 이상, 성-마을-마을-성
// 지역 번호는 원작 343개 가운데 이민족 본거지 5개를 뺀 것까지만 쓴다(344~499는 유저 몫)
const LAW={gap:17,town:4,areas:336};
const lawOn=B=>!B.free&&B.law!==0;
// 붙은 성을 떼어 놓는다: 덜 중요한 쪽부터 큰물을 건너지 않고 옮기고, 자리가 없으면 마을로 돌린다
function apart(T,places,rank){const note=[],inland=h=>Math.min(h%S,S-1-h%S,h/S|0,S-1-(h/S|0))>=10,cs=()=>places.filter(p=>p.k===CITY);
  const lift=p=>{const L=[p.c,...[0,1,2,3,4,5].map(j=>NB[p.c*6+j])];for(const h of L)T[h]=1},spot=(p,max,over,push)=>{const seen=new Set([p.c]),q=[[p.c,0]];for(let i=0;i<q.length;i++){const[c,d]=q[i];if(inland(c)&&ringOk(T,c)&&!wallAt(T,c)&&places.every(o=>o===p||hexDist(o.c,c)>=(o.k===CITY?push&&rank(o)<1?9:LAW.gap:5)))return c;if(d<max)for(let j=0;j<6;j++){const n=NB[c*6+j];if(n>=0&&!seen.has(n)&&(over||!BIGW(T[n])&&T[n]<21)){seen.add(n);q.push([n,d+1])}}}return -1};
  for(let it=0;it<200;it++){let w=null,wd=LAW.gap;const L=cs();for(let i=0;i<L.length;i++)for(let j=i+1;j<L.length;j++){if(L[i].stuck&&L[j].stuck)continue;const d=hexDist(L[i].c,L[j].c);if(d<wd){wd=d;w=[L[i],L[j]]}}
    if(!w)break;w.sort((a,b)=>rank(a)-rank(b));let done=false;
    for(const[over,push]of[[0,0],[0,1],[1,0],[1,1]])for(const p of w){if(rank(p)>=9||done||push&&rank(p)<1)continue;const c0=p.c;lift(p);const c=spot(p,rank(p)>=3?over?0:7:over?24:14,over,push);if(c>=0){p.c=c;stampCity(T,c);done=true;note.push(`${p.n} ${hexDist(c0,c)}칸`)}else stampCity(T,c0)}
    if(!done){const p=w[0];if(rank(p)<1){lift(p);p.k=TOWN;T[p.c]=TOWN;note.push(p.n+' 마을로')}else{w[0].stuck=w[1].stuck=1;note.push(`${w[0].n}-${w[1].n} ${wd}칸 남음`)}}}
  return note}
const lawCity=(T,places)=>{const cs=places.map((p,i)=>i).filter(i=>places[i].k===CITY),w=spread(T,cs.map(i=>places[i].c),h=>OPEN(T[h]));return{cs,own:w.own,d:w.d}};
// 성마다 마을을 채운다. 다른 거점에서 먼 자리부터, 길목을 조금 더 좋아한다
function villages(T,places,B,mk){const inland=h=>Math.min(h%S,S-1-h%S,h/S|0,S-1-(h/S|0))>=6,full=()=>places.length>=LAW.areas,add=c=>places.push(mk(c));let made=0;
  const dist=new Int32Array(N),far=()=>{dist.fill(-1);const q=[];for(const p of places){dist[p.c]=0;q.push(p.c)}for(let i=0;i<q.length;i++)for(let j=0;j<6;j++){const n=NB[q[i]*6+j];if(n>=0&&dist[n]<0){dist[n]=dist[q[i]]+1;q.push(n)}}};
  const TR=B.tribe||{},shun=h=>places.some(p=>p.k===CITY&&TR[p.n]&&hexDist(p.c,h)<=TR[p.n]&&L.own[h]>=0&&places[L.cs[L.own[h]]]===p),okT=h=>T[h]>=1&&T[h]<=10&&T[h]!==2&&inland(h)&&ringOk(T,h)&&!wallAt(T,h)&&!shun(h),cityD=h=>{let d=1e9;for(const p of places)if(p.k===CITY)d=Math.min(d,hexDist(p.c,h));return d};
  const pick=(cells,gap)=>{let b=-1,bs=-1;for(const h of cells){if(dist[h]<gap||!okT(h)||cityD(h)<Math.min(6,gap+1))continue;let road=0;for(let j=0;j<6;j++){const t=T[NB[h*6+j]];if(t===2||t===11||t===12)road=1}const v=Math.min(dist[h],10)+road*1.5+((h*7919>>>4)%16)/20-(T[h]>7?1:0);if(v>bs){bs=v;b=h}}return b};
  const L=lawCity(T,places),dom=L.cs.map(()=>[]);for(let h=0;h<N;h++)if(L.own[h]>=0&&!BIGW(T[h])&&L.d[h]<34)dom[L.own[h]].push(h);
  const count=()=>{const n=L.cs.map(()=>0);for(const p of places){if(p.k!==TOWN&&!(B.dock&&p.k===PORT))continue;const h=homeOf(p)?L.cs.findIndex(i=>places[i].n===homeOf(p)):-1,o=h>=0?h:L.own[p.c];if(o>=0)n[o]++}L.cs.forEach((c,i)=>{if(TR[places[c].n])n[i]=LAW.town});return n},dead=new Set();
  while(!full()){const n=count();let i=-1;n.forEach((v,j)=>{if(v<LAW.town&&!dead.has(j)&&(i<0||v<n[i]))i=j});if(i<0)break;far();let c=-1;for(const g of[7,6,5,4])if((c=pick(dom[i],g))>=0)break;if(c<0){dead.add(i);continue}add(c);made++}
  // 아직 성끼리 맞닿은 곳에 마을을 끼운다
  for(let it=0;it<12&&!full();it++){const R=settle(T,places,{}),seen=new Map();for(let h=0;h<N;h++)if(R.A[h]>=0&&places[R.A[h]].k===CITY)for(let j=0;j<6;j++){const n=NB[h*6+j];if(n>=0&&R.A[n]>=0&&R.A[n]!==R.A[h]&&places[R.A[n]].k===CITY){const k=Math.min(R.A[h],R.A[n])*4096+Math.max(R.A[h],R.A[n]);(seen.get(k)||seen.set(k,[]).get(k)).push(h)}}
    let any=0;for(const L of[...seen.values()].sort((a,b)=>b.length-a.length)){if(full())break;far();const z=new Set();for(const h of L)for(const n of nearSet(h,3))z.add(n);let c=-1;for(const g of[6,5,4])if((c=pick(z,g))>=0)break;if(c>=0){add(c);any++;made++}}if(!any)break}
  // 남은 번호로 가장 넓은 영역부터 쪼갠다. 바다를 닫아 항구가 줄면 번호가 많이 남으니, 성에서 가까운 땅부터 쓰고 마을이 여덟 곳인 성에는 더 붙이지 않는다(preset1227-5)
  for(const[lim,gap,wide]of[[17,7,100],[17,6,60],[22,6,60],[99,7,100]])for(let it=0;it<30&&!full();it++){const R=settle(T,places,{}),n=count(),cells=places.map(()=>[]);for(let h=0;h<N;h++)if(R.A[h]>=0&&!BIGW(T[h])&&(L.own[h]<0||n[L.own[h]]<6))cells[R.A[h]].push(h);const o=cells.map((c,i)=>i).filter(i=>cells[i].length>wide).sort((a,b)=>cells[b].length-cells[a].length).slice(0,12);let any=0;for(const i of o){if(full())break;far();const c=pick(lim<99?cells[i].filter(h=>cityD(h)<=lim):cells[i],gap);if(c>=0){add(c);any++;made++}}if(!any)break}
  return made}
// 영역 다듬기: 성 영역이 다른 성 영역에 닿은 칸은 옆 마을에 준다. 소속은 가까운 성을 따르되 마을이 모자란 성부터 채운다
function lawSettle(T,places,opt){opt={...opt,law:1};let R=settle(T,places,opt);const A=R.A,city=i=>i>=0&&places[i].k===CITY;
  for(let it=0;it<40;it++){const ch=[];for(let h=0;h<N;h++){const a=A[h];if(!city(a)||hexDist(h,places[a].c)<3)continue;let bad=false,to=-1;for(let j=0;j<6;j++){const n=NB[h*6+j];if(n<0||A[n]<0||A[n]===a)continue;if(city(A[n]))bad=true;else if(places[A[n]].k===TOWN||places[A[n]].k===PORT&&BIGW(T[h]))to=A[n]}if(bad&&to>=0)ch.push([h,to])}if(!ch.length)break;for(const[h,t]of ch)A[h]=t}
  R=lawBase(T,places,settle(T,places,{...opt,A}));
  // 성을 자기 마을로 감싼다: 남의 마을에 닿은 성 칸은 자기 마을에, 남의 마을이 내 성에 닿은 칸도 옆에 내 마을이 있으면 내 마을에 준다
  for(let pass=0;pass<3;pass++){const A=R.A,b=R.base;for(let it=0;it<14;it++){const ch=new Map();for(let h=0;h<N;h++){const a=A[h];if(a<0||places[a].k===PORT||BIGW(T[h]))continue;for(let j=0;j<6;j++){const m=NB[h*6+j],o=m<0?-1:A[m];if(o<0||o===a||b[o]===b[a])continue;const mine=city(a)&&places[o].k===TOWN&&hexDist(h,places[a].c)>=4,his=city(o)&&places[a].k===TOWN&&hexDist(h,places[a].c)>=2;if(!mine&&!his)continue;const c=mine?a:o;let to=-1;for(let i=0;i<6;i++){const x=NB[h*6+i];if(x>=0&&A[x]>=0&&A[x]!==a&&places[A[x]].k===TOWN&&b[A[x]]===c)to=A[x]}if(to>=0){ch.set(h,to);break}}}
      if(!ch.size)break;for(const[h,t]of ch)A[h]=t}R=lawBase(T,places,settle(T,places,{...opt,A}))}
  if(opt.B&&opt.B.field)R=lawBase(T,places,settle(T,places,{...opt,A:fieldEdges(T,places,opt.B,R.A)}));
  if(places.tribe){const A=R.A,L=lawCity(T,places);for(let h=0;h<N;h++){const a=A[h],o=L.own[h];if(a<0||o<0||BIGW(T[h])||places[a].k!==GATE||hexDist(h,places[a].c)<4||!places.tribe.has(places[L.cs[o]].n))continue;A[h]=L.cs[o]}R=lawBase(T,places,settle(T,places,{...opt,A}))}   // 관문 안쪽의 들은 이민족의 땅이다: 고갯길이 그 땅을 지난다
  // 맞닿았는데 이웃 표(8곳)에 못 들어간 영역은 닿은 칸을 셋째 영역에 주어 떼어 놓는다
  for(let pass=0;pass<8;pass++){const A=R.A,L=lawLoose(R);if(!L.length)break;const seen=new Set();for(const[h,m]of L){const a=A[h],b=A[m];if(a===b||a<0||b<0||R.adj[a].includes(b))continue;for(const[c,o,x]of[[h,a,b],[m,b,a]]){if(seen.has(c)||hexDist(c,places[o].c)<2)continue;let to=-1,bd=1e9;for(let j=0;j<6;j++){const n=NB[c*6+j],t=n<0?-1:A[n];if(t<0||t===o||t===x||!R.adj[t].includes(x)||!R.adj[t].includes(o)||city(t)||(places[t].k===PORT)!==BIGW(T[c]))continue;const d=hexDist(c,places[t].c);if(d<bd){bd=d;to=t}}if(to>=0){A[c]=to;seen.add(c);break}}}
    if(!seen.size)break;R=lawBase(T,places,settle(T,places,{...opt,A}))}
  return R}
// 이웃을 원작만큼 줄인다(preset1227-4, 사용자 「지금처럼 막 모든 지역이 6-7개인게 아니라 테두리를 잘 조절해서」). 원작은 칸이 닿으면 거의 늘 이웃이고(837쌍 가운데 824쌍),
// 안쪽의 못 지나는 산과 벼랑(4,600칸)이 지역 경계를 막아 이웃 평균이 4.8이다. 경계 칸을 셋째 지역에 넘기면 그 옆의 두 지역이 새로 닿아 평균이 그대로이므로, 원작처럼 경계에 짧은 산줄기(험산)를 놓는다.
// 산지의 짧은 경계부터 쓴다. 큰길·물·거점 둘레·격전지·touch는 건드리지 않고, 갇히는 자리나 배치 규칙을 어기거나 끊기는 곳이 생기면 되돌린다. B.six = 이웃이 여섯 넘는 지역의 비율(없으면 .29, 원작). B.trim===0이면 하지 않는다. B.cut:[[거점,거점]] = 꼭 끊을 먼 이웃: 이웃 수와 막는 칸의 한도만 풀고, 갇힘·길 끊김 검사는 그대로 한다. 거점 없는 자투리 땅은 함께 메운다. 못 끊으면 R.uncut이고 preset_plan.js가 「어김」으로 알린다
// 항구가 하나도 없는 큰 물 가운데 닫은 바다(21)에 닿은 것은 함께 닫는다: 배가 없는 물칸이 뭍 거점에 딸린다(원작은 큰 물의 99%가 항구의 것)
function closeIdle(T,places,B){if(B.sea===0)return 0;const own=new Set(places.filter(p=>p.k===PORT).flatMap(p=>[0,1,2,3,4,5].map(j=>NB[p.c*6+j])));let n=0;
  for(const L of comps(h=>BIGW(T[h])).list)if(!L.some(h=>own.has(h))&&L.some(h=>L.length>=60||[0,1,2,3,4,5].some(j=>{const m=NB[h*6+j];return m<0||T[m]===21||T[m]===23})))for(const h of L){T[h]=21;n++}return n}
// 뭍길만 센 덩어리의 수(60칸 넘는 것)
const landParts=T=>comps(h=>WALK(T[h])||T[h]===12).list.filter(L=>L.length>=60).length;
function trimLinks(R,B,opt){if(B.trim===0)return R;const{places}=R,n=places.length,goal=(B.six||.29)*n,left=R.left,field=new Set(places.map((p,i)=>(B.field||{})[p.n]||p.spot?i:-1)),seat=new Set(),open0=places.off||new Set();
  for(const p of places)for(const h of nearSet(p.c,p.k===CITY?3:2))seat.add(h);const ko=new Set(),six=R=>R.adj.reduce((k,a)=>k+(a.length>5),0),view=R=>{R.edge=border(R);return pockets(R).length},far=(R,h,m)=>hexDist(places[R.A[h]].c,places[R.A[m]].c);
  const PV=typeof require!=='undefined'?require('./battle_provinces.js'):null,torn=R=>PV?PV.apart(B.id,R):0,torn0=torn(R);
  const HARD=t=>t===2||t>=11,fee=t=>t===10?0:t===9?.4:t===8?.9:t===5||t===6?1.6:2.2,base0=view(R),bad0=lawCheck(R).bad.length,parts0=comps(h=>OPEN(R.T[h])).list.length,dry0=landParts(R.T);let cut=0,wall=0;const ridge=new Set(),want=(a,b)=>(B.cut||[]).some(([x,y])=>x===places[a].n&&y===places[b].n||y===places[a].n&&x===places[b].n);
  const copy=T=>{const Z=Uint8Array.from(T);for(const k of['wall','laid','holed'])if(T[k]!==undefined)Z[k]=k==='wall'?Uint8Array.from(T[k]):T[k];return Z},again=(T,A)=>{const Q=lawBase(T,places,settle(T,places,{...opt,law:1,A}));homes(Q);Q.left=left;return Q};
  for(let pass=0;pass<30;pass++){const A=R.A,T=R.T,L=new Map();for(let h=0;h<N;h++)if(A[h]>=0)for(let j=0;j<6;j++){const m=NB[h*6+j];if(m<0||A[m]<0||A[m]<=A[h])continue;const k=A[h]*4096+A[m];(L.get(k)||L.set(k,[]).get(k)).push([h,m])}
    const d=R.adj.map(a=>a.length),need=six(R)-goal,C=[];for(const[k,E]of L){if(ko.has(k))continue;const a=k>>12,b=k&4095,g=[a,b].some(i=>places[i].k===GATE&&d[i]>3),top=Math.max(d[a],d[b]),long=hexDist(places[a].c,places[b].c)>=26,must=want(a,b);if(!must&&!g&&!long&&(need<=0||top<6))continue;
      if(!must&&[a,b].some(i=>field.has(i)||d[i]<4)||places.touch&&places.touch.has(places[a].n+"|"+places[b].n))continue;
      // 한쪽의 닿은 칸을 막는다. 값이 싼 쪽을 고른다
      let bs=1e9,bw=null;for(const z of[0,1]){const W=[...new Set(E.map(e=>e[z]))];if(W.length>(must?14:9)||W.some(h=>seat.has(h)||open0.has(h)||HARD(T[h])))continue;const v=W.reduce((x,h)=>x+.35+fee(T[h]),0);if(v<bs){bs=v;bw=W}}if(!bw)continue;C.push([bs-(g?4:0)-(long?5:0)-(d[a]>5&&d[b]>5?3:0)-(top>6?1.5:0)-(must?50:0),k,bw])}
    if(!C.length)break;C.sort((x,y)=>x[0]-y[0]||x[1]-y[1]);const busy=new Set(),pick=[],most=Math.max(4,Math.min(12,need>>1));for(const c of C){const a=c[1]>>12,b=c[1]&4095;if(busy.has(a)||busy.has(b))continue;busy.add(a);busy.add(b);pick.push(c);if(pick.length>=most)break}
    const go=K=>{const Z=copy(R.T),Y=Int32Array.from(R.A);for(const[,,W]of K)for(const h of W){Z[h]=19;Y[h]=-1;for(let j=0;j<6;j++){const m=NB[h*6+j];if(m>=0&&!seat.has(m)&&(Z[m]===1||Z[m]===3||Z[m]===5&&(m*7919>>>3)%2))Z[m]=(m*7919>>>4)%3?8:9}}
      if(K.some(([,k])=>want(k>>12,k&4095))){const own=new Set(places.map(p=>p.c));for(const L of comps(h=>OPEN(Z[h])).list)if(L.length<=8&&!L.some(h=>own.has(h)))for(const h of L){Z[h]=19;Y[h]=-1}}   // 산줄기 옆에 남은 자투리
      const Q=again(Z,Y),bad=comps(h=>OPEN(Z[h])).list.length>parts0||landParts(Z)>dry0||view(Q)>base0||lawCheck(Q).bad.length>bad0||Q.adj.some((a,i)=>a.length<2&&a.length<R.adj[i].length)||checks(Q).islands>0||torn(Q)>torn0;if(!bad){R=Q;for(const[,k,W]of K){wall+=W.length;for(const h of W)ridge.add(h);if(Q.adj[k>>12].includes(k&4095))ko.add(k);else cut++}return}
      if(K.length===1){ko.add(K[0][1]);return}const m=K.length>>1;go(K.slice(0,m));go(K.slice(m))};go(pick)}
  R.trim=[cut,wall];R.uncut=(B.cut||[]).filter(([x,y])=>{const a=places.findIndex(p=>p.n===x),b=places.findIndex(p=>p.n===y);return a<0||b<0||R.adj[a].includes(b)});R.T.ridge=ridge;return R}
const lawLoose=R=>{const L=[];for(let h=0;h<N;h++)if(R.A[h]>=0)for(let j=0;j<3;j++){const m=NB[h*6+j];if(m>=0&&R.A[m]>=0&&R.A[m]!==R.A[h]&&!R.adj[R.A[h]].includes(R.A[m]))L.push([h,m])}return L};
function lawBase(T,places,R){const tribal=i=>i>=0&&places.tribe&&places.tribe.has(places[i].n),L=lawCity(T,places),n=new Map(L.cs.map(i=>[i,0]));
  // 성에서 이웃을 따라 이어지는 소속만 남긴다
  const base=new Int32Array(places.length).fill(-1),dist=places.map(p=>p.k===CITY?0:1e9),q=[...L.cs];for(const i of L.cs)base[i]=i;for(let i=0;i<q.length;i++)for(const m of R.adj[q[i]])if(places[m].k!==CITY){const w=L.own[places[m].c],mine=w>=0&&L.cs[w]===base[q[i]];if(base[m]<0){base[m]=base[q[i]];dist[m]=dist[q[i]]+1;q.push(m)}else if(mine&&dist[m]===dist[q[i]]+1)base[m]=base[q[i]]}
  const count=()=>{for(const i of L.cs)n.set(i,0);base.forEach((b,i)=>{if((places[i].k===TOWN||places.dock&&places[i].k===PORT)&&b>=0)n.set(b,n.get(b)+1)});for(const i of L.cs)if(tribal(i))n.set(i,99)},linked=c=>{const s=new Set([c]),z=[c];for(const x of z)for(const m of R.adj[x])if(base[m]===c&&!s.has(m)){s.add(m);z.push(m)}return s},whole=c=>linked(c).size===base.reduce((k,b)=>k+(b===c),0);
  // 섬처럼 끊긴 소속은 이어진 성으로
  for(let it=0;it<6;it++){let any=0;for(const c of L.cs){const s=linked(c);base.forEach((b,i)=>{if(b===c&&!s.has(i)){const m=R.adj[i].find(m=>base[m]>=0&&base[m]!==c&&linked(base[m]).has(m));if(m!==undefined){base[i]=base[m];any++}}})}if(!any)break}
  // 격전지 거점은 격전지의 성에, 다섯째 값이 있으면 맞은편 성에 딸린다(map1225-24). 이어져 있고, 내주는 성이 끊기거나 마을이 모자라지 않을 때만 바꾼다
  const pin=new Set();places.forEach((p,i)=>{const w=p.k!==CITY&&homeOf(p)?L.cs.findIndex(c=>places[c].n===homeOf(p)):-1;if(w>=0){base[i]=L.cs[w];pin.add(i)}});for(let it=0;it<3;it++)places.forEach((p,i)=>{const w=p.spot&&L.cs.find(c=>places[c].n===(p.to||p.spot));if(w===undefined||w===""||w===false||pin.has(i))return;if(base[i]===w){pin.add(i);return}const o=base[i];if(!R.adj[i].some(m=>linked(w).has(m)))return;base[i]=w;count();if(o>=0&&(!whole(o)||p.to&&n.get(o)<LAW.town)){base[i]=o;return}pin.add(i)});
  // 모자란 성은 이웃에서 넘겨받는다. 바로 못 받으면 한 성을 거쳐 받는다
  for(let it=0;it<200;it++){count();let did=false;for(const c of[...L.cs].sort((a,b)=>n.get(a)-n.get(b))){if(n.get(c)>=LAW.town)break;const prev=new Map([[c,null]]),z=[c];let hit=null;for(const x of z){for(const i of linked(x))for(const m of R.adj[i]){const o=base[m];if(places[m].k!==TOWN||o<0||o===x||prev.has(o)||pin.has(m))continue;base[m]=x;const ok=whole(o);base[m]=o;if(!ok)continue;prev.set(o,[m,x]);z.push(o);if(n.get(o)>LAW.town){hit=o;break}}if(hit!==null)break}
      if(hit===null)continue;for(let o=hit;prev.get(o);o=prev.get(o)[1]){const[m,x]=prev.get(o);base[m]=x}did=true;break}if(!did)break}
  // 마을이 여덟 곳을 넘는 성은 이웃 성에 넘긴다(원작 90%가 여덟 곳까지)
  const level=()=>{for(let it=0;it<60;it++){count();let did=false;for(const o of L.cs){if(tribal(o)||n.get(o)<=8)continue;let b=null;base.forEach((v,m)=>{if(v!==o||places[m].k!==TOWN||pin.has(m))return;for(const y of R.adj[m]){const x=base[y];if(x<0||x===o||tribal(x)||n.get(x)>=8||!linked(x).has(y))continue;base[m]=x;const ok=whole(o);base[m]=o;const v=n.get(x)+hexDist(places[m].c,places[x].c)/8;if(ok&&(!b||v<b[0]))b=[v,m,x]}});if(b){base[b[1]]=b[2];did=true;break}}if(!did)break}};level();
  base.forEach((b,i)=>{if(b<0)base[i]=R.base[i]});
  // 이민족은 지역 하나뿐이라 딸린 거점을 이웃 성에 넘긴다(원작 규칙, battle_ops와 같다)
  if(places.tribe)for(let it=0;it<12;it++){let left=0;const to=[];base.forEach((b,i)=>{if(i===b||!tribal(b))return;const m=R.adj[i].find(m=>base[m]>=0&&!tribal(base[m]));if(m===undefined)left++;else to.push([i,base[m]])});for(const[i,b]of to)base[i]=b;if(!left)break}
  if(places.tribe)level();   // 이민족의 마을을 받은 성이 여덟 곳을 넘으면 다시 이웃에 넘긴다(mapfix1229-5 고구려 중원정복의 유성·정양)
  R.base=base;return R}
// 규칙 검사. bad = 어긴 것, 게임에 넣기 전에 비어 있어야 한다
// 넓은 평지의 성 경계에 낮은 언덕·숲·늪을 군데군데 놓는다. 길과 물, 성 둘레는 비우고 막지 않는다(모두 지나갈 수 있는 땅)
function borderLand(T,places,seed){const L=lawCity(T,places),a=smooth(seed+50,9),b=smooth(seed+51,4),wetD=spread(T,Array.from({length:N},(_,h)=>h).filter(h=>BIGW(T[h])),h=>OPEN(T[h]),9).d,ring=new Set();let made=0;for(const p of places)for(const h of nearSet(p.c,p.k===CITY?5:3))ring.add(h);
  const line=[];for(let h=0;h<N;h++)if(L.own[h]>=0&&!BIGW(T[h]))for(let j=0;j<3;j++){const n=NB[h*6+j];if(n>=0&&L.own[n]>=0&&L.own[n]!==L.own[h]&&!BIGW(T[n])){line.push(h);break}}
  for(const h of line){const x=h%S,y=h/S|0;if(a(x,y)<-.12)continue;for(const n of nearSet(h,b(x,y)>.15?2:1)){if(ring.has(n)||T[n]!==1&&T[n]!==3&&T[n]!==5||wallAt(T,n))continue;T[n]=wetD[n]<8?(b(x,y)>0?4:5):hexDist(n,h)===0||b(x,y)>.2?8:5;made++}}
  return made}
function lawCheck(R){const{T,A,places,base}=R,cs=places.map((p,i)=>i).filter(i=>places[i].k===CITY),bad=[],adj=places.map(()=>new Set()),nm=i=>places[i].n;
  for(let h=0;h<N;h++)if(A[h]>=0)for(let j=0;j<6;j++){const n=NB[h*6+j];if(n>=0&&A[n]>=0&&A[n]!==A[h])adj[A[h]].add(A[n])}
  let near=1e9;for(const a of cs)for(const b of cs)if(a<b){const d=hexDist(places[a].c,places[b].c);near=Math.min(near,d);if(d<LAW.gap)bad.push(`간격 ${nm(a)}-${nm(b)} ${d}칸`)}
  const town=new Map(cs.map(i=>[i,0]));places.forEach((p,i)=>{if(p.k===TOWN)town.set(base[i],(town.get(base[i])||0)+1)});const free=i=>places.tribe&&places.tribe.has(nm(i));for(const i of cs)if(free(i))town.delete(i);if(places.dock){for(const[i,v]of town)if(v<1)bad.push(`마을 ${nm(i)} ${v}곳`);places.forEach((p,i)=>{if(p.k===PORT&&town.has(base[i]))town.set(base[i],town.get(base[i])+1)})}for(const[i,v]of town)if(v<LAW.town)bad.push(`마을 ${nm(i)} ${v}곳`);
  const hop=[0,0,0,0];for(const c of cs){const d=new Map([[c,0]]),q=[c];let b=9;for(const x of q){if(x!==c&&places[x].k===CITY){b=d.get(x);break}for(const m of adj[x])if(!d.has(m)){d.set(m,d.get(x)+1);q.push(m)}}hop[Math.min(b,3)]++;const by=[...adj[c]].filter(m=>places[m].k===CITY&&!free(m));if(b<2&&!free(c)&&by.length)bad.push(`맞닿음 ${nm(c)}-${by.map(nm)}`)}
  const size=places.map(()=>0);for(let h=0;h<N;h++)if(A[h]>=0)size[A[h]]++;const mid=k=>{const a=size.filter((_,i)=>places[i].k===k).sort((x,y)=>x-y);return a[a.length>>1]||0};
  const loose=new Set(lawLoose(R).map(([h,m])=>[nm(A[h]),nm(A[m])].sort().join('-')));return{bad,loose:[...loose],line:`성 ${cs.length} 마을 ${places.filter(p=>p.k===TOWN).length} 항구 ${places.filter(p=>p.k===PORT).length} 관문 ${places.filter(p=>p.k===GATE).length} 합 ${places.length} | 최소 간격 ${near} | 마을 수 ${Math.min(...town.values())}~${Math.max(...town.values())} | 이웃 성까지 1걸음 ${hop[1]} 2걸음 ${hop[2]} 3걸음+ ${hop[3]} | 영역 성 ${mid(CITY)} 마을 ${mid(TOWN)} 항구 ${mid(PORT)} | 닿았으나 이웃 아님 ${loose.size}`}}
const TOOLS=()=>({settle,lawBase,lawCheck,homes,checks,comps,landParts,border,pockets,nearSet});   // battle_tidy.js가 쓴다
// 이미 만든 땅(imjin2_land.py가 칸까지 그린 임진왜란 2): 키우지 않고 그대로 쓴다. 관문을 산줄기에 앉히고 마을을 채운 뒤 영역과 소속만 정한다
// 전장이 손으로 적은 이웃·포위점령 값(imjin1226-27~31). late = 늦게 퍼져 땅이 작아지는 거점(이웃이 줄어드니 작은 섬에는 쓰지 않는다), touch = 한 칸만 닿아도 이웃으로 치는 두 거점, exit = 포위점령 예외를 더 주는 거점, inner = 테두리 규칙이 잘못 켠 한복판
function tune(places,B,own=true){   // own = 전장 자신의 배율. 다른 배율로 키워 볼 때(check.js)는 없는 거점이 있어 그 이름만 건너뛴다(imjin1226-32)
  const at=(n,w)=>{const p=places.find(p=>p.n===n);if(!p&&own)throw Error(w+'에 적은 거점이 없음 '+n);return p};
  if(B.exit)places.exit=new Set(B.exit.filter(n=>at(n,'exit')));if(B.inner)places.inner=new Set(B.inner.filter(n=>at(n,'inner')));
  if(B.touch)places.touch=new Set(B.touch.filter(([x,y])=>at(x,'touch')&&at(y,'touch')).flatMap(([x,y])=>[x+"|"+y,y+"|"+x]));
  if(B.late)for(const n in B.late){const p=at(n,'late');if(p)p.late=B.late[n]}}
function made(W,B){W=W[B.made];const T=Uint8Array.from(W.t),places=[];let H=W.hist[B.id]||W.hist[B.made];   // 한 땅을 두 전장이 함께 쓴다(하북쟁란·역경): 거점은 땅 id의 것, 세력은 lords = {세력:[성]}로 바꾼다
  if(B.lords){const f=new Map(Object.entries(B.lords).flatMap(([n,L])=>L.map(c=>[c,n])));for(const c of f.keys())if(!H.some(p=>p.n===c&&p.k===CITY))throw Error('lords에 적은 성이 없음 '+c);H=H.map(p=>p.k===CITY&&f.has(p.n)?{...p,f:f.get(p.n)}:p)}
  // town = 마을로 낮추는 성(mapfix1229-4 관도). 그 성에 딸렸던 마을과 나루는 소속을 비워 가장 가까운 성이 새로 맡는다
  if(B.town){const low=new Set(B.town);for(const n of low)if(!H.some(p=>p.n===n&&p.k===CITY))throw Error('town에 적은 성이 없음 '+n);H=H.map(p=>low.has(p.n)&&p.k===CITY?{...p,k:TOWN,s:1,f:"",r:""}:low.has(p.r)?{...p,r:""}:p)}
  T.wall=typeof W.wall==="string"?new Uint8Array(Buffer.from(W.wall,"base64")):Uint8Array.from(W.wall);
  for(const q0 of H){const mv=B.shift&&B.shift[q0.n],q=mv?{...q0,c:mv[1]*S+mv[0]}:q0,p={n:q.n,c:q.c,k:q.k,s:q.s,hist:1,name:1,t:(B.tell||{})[q.n]||"",f:q.f,home:"",...(q.o?{o:q.o}:{})};if(q.th!==undefined)p.th=q.th;if(q.k===TOWN)p.spot=p.to=q.r;if(q.k!==CITY)p.home=q.r;places.push(p);if(q.k===CITY)stampCity(T,q.c);else T[q.c]=q.k}
  // names가 있는 전장(real_land.py가 그린 여섯 땅): 격전지와 새긴 땅을 여기서 얹고, 나루와 섬 나루를 더하고, 마을을 가까운 옛 고을 이름으로 부른다
  const said=[],marks=[],real=!!W.names;if(!real)tune(places,B);
  places.shore=1;if(real){places.meet=1;places.off=new Set();for(const[c,r]of W.off||[])for(const h of nearSet(c,r))places.off.add(h);fields(T,places,B,said)}if(B.dock)places.dock=1;if(B.off){places.off=places.off||new Set();for(const[n,dx,dy,r]of B.off){const p=places.find(p=>p.n===n);for(const h of nearSet(p.c+dy*S+dx,r))places.off.add(h)}}if(B.tribe)places.tribe=new Set(Object.keys(B.tribe));if(real)carve(T,places,B,1,B.land||[],marks);wings(T,places,()=>true);if(real)fields(T,places,B,said,1);const keep=new Set();places.forEach(p=>{keep.add(p.c);for(let j=0;j<6;j++)keep.add(NB[p.c*6+j])});closeEdge(T,h=>keep.has(h));
  const cc=comps(h=>OPEN(T[h]));for(const L of cc.list)if(!L.some(h=>keep.has(h)))for(const h of L)T[h]=19;   // 거점이 없는 외딴 땅은 험산으로 닫는다(검은 칸으로 버리지 않는다)
  const shutSea=closeSea(T,places,B);
  let named=direct(T,places),port=0,isle=0;if(real){port=addPorts(T,places,Math.max(0,(B.ports||10)-places.filter(p=>p.k===PORT).length),(c,i)=>{T[c]=PORT;return{n:"새 항구 "+(i+1),c,k:PORT,nw:1}});closeIdle(T,places,B);let water=0;for(let h=0;h<N;h++)if(BIGW(T[h]))water++;const wt=Math.max(250,water/40);isle=isles(T,places,wt,Math.max(0,Math.round(water/wt)-places.filter(p=>p.k===PORT).length),(c,i)=>({n:"섬 나루 "+(i+1),c,k:PORT,nw:1,isle:1}));
    const plain=named,used=new Set();named=c=>{let b=null,bd=16;for(const g of W.names)if(!used.has(g[0])&&!places.some(p=>p.n===g[0])){const d=hexDist(g[1],c);if(d<bd){bd=d;b=g}}if(!b)return plain(c);used.add(b[0]);T[c]=TOWN;return{n:b[0],c,k:TOWN,nw:1,name:1,gz:1}}}
  const town=villages(T,places,B,named);roads(T,places,()=>true);
  const zone=Uint8Array.from({length:N},(_,h)=>jpBit(W,h%S,h/S|0)),zoneR=()=>{const R=lawSettle(T,places,{B});homes(R);return R};let R=zoneR();callPlaces(R,B);if(real){tune(places,B);if(B.late||B.touch){const left=R.left;R=zoneR();R.left=left}}
  {const j=R.jp;R=trimLinks(R,B,{zone,B});if(typeof require!=='undefined')R=require('./battle_tidy.js').tidy(R,B,{zone,B},TOOLS());R.jp=j;if(typeof require!=='undefined'){require('./battle_roads.js').pave(R,B);require('./battle_tidy.js').yard(R,{zone,B},TOOLS())}if(typeof require!=='undefined')R.gaps=require('./battle_block.js').gaps(R,B);for(let h=0;h<N;h++)if(R.A[h]<0&&OPEN(R.T[h]))R.T[h]=19}   // 닫은 바다에 둘러싸인 섬 조각(아래 enlarge와 같은 규칙)
  const one=lens(0,S,1);R.said=said;R.laid=T.laid||[];R.jp=places.map(p=>zone[p.c]);R.edge=border(R);R.marks=marks.filter(m=>m.c>=0&&m.t);{const u=W.src&&new Uint16Array(new Uint8Array(Buffer.from(W.src,"base64")).buffer);R.src=Int32Array.from({length:N},(_,h)=>u?u[h]:h)}R.win=[0,0,S];R.map=[one,one];R.stat={holed:0,from:H.length,up:0,hist:H.length,town,port,isle,wide:0,gz:0,shutSea};
  R.force=places.map((p,i)=>p.k===CITY?p.f:places[R.base[i]].f);return R}
function enlarge(W,B,k){if(B.made)return made(W,B);const law=lawOn(B),said=[];if(B.eu)W=W.eu;else if(!B.free&&W.fl)W=W.fl;   // 전장 프리셋은 늘리지 않은 땅에서 스스로 늘린다
  const J0=W;if(B.view)W=windowWorld(W,B.view[0],B.view[1],B.id,B.lines,B.free,B.cut,B.warp);if(B.none)W={...W,hist:{...W.hist,[B.id]:W.hist[B.id].filter(p=>!B.none.includes(p.n))}};if(B.town)W={...W,hist:{...W.hist,[B.id]:W.hist[B.id].map(p=>B.town.includes(p.n)?{...p,k:TOWN,s:1}:p)}};if(B.isle)W={...W,hist:{...W.hist,[B.id]:W.hist[B.id].map(p=>B.isle.includes(p.n)?{...p,isl:1}:p)}};if(B.more)W={...W,hist:{...W.hist,[B.id]:[...W.hist[B.id],...B.more]}};   // none = 이 전장에 두지 않는 이름난 곳(map1225-29). isle = 뭍이 아니라 바다 가운데에 섬으로 세울 항구. more = 자료에 없는 이름난 자리(at에 자리를 적는다). town = 이웃 큰 성에 바짝 붙어 마을로 두는 이름난 곳(map1224-36)
  const w=Math.floor(S/k),T=new Uint8Array(N),src=new Int32Array(N),SX=S;T.wall=new Uint8Array(N);let t0=s=>W.t[((s/S|0)-W.Y0)*W.W+s%S-W.X0];
  const x0=Math.max(0,Math.min(S-w-1,Math.round(B.cx-w/2)))&~1,y0=Math.max(0,Math.min(S-w-1,Math.round(B.cy-w/2)));
  const GX=lens(x0,w,k,B.focus&&B.focus.x),GY=lens(y0,w,k,B.focus&&B.focus.y);
  const j1=smooth(B.seed,k*2.2),j2=smooth(B.seed+1,k*2.2),d1=smooth(B.seed+2,5),d2=smooth(B.seed+3,2.4),d3=smooth(B.seed+4,11),e1=smooth(B.seed+5,1.9),e2=smooth(B.seed+6,1.9);
  const at=(px,py)=>{let b=0,bd=1e9;const xi=Math.round(px);for(let x=xi-1;x<=xi+1;x++){const o=x&1?.5:0,y=Math.round(py+o);for(let yy=y-1;yy<=y+1;yy++){const dx=(px-x)*.866,dy=py-(yy-o),d=dx*dx+dy*dy;if(d<bd){bd=d;b=Math.min(S-1,Math.max(0,yy))*S+Math.min(S-1,Math.max(0,x))}}}return b};
  const orig=!B.view&&!B.eu,calm=orig?.7:1,ragged=orig?1:2.6;   // 원작을 키운 전장은 원작의 숲·산 덩어리를 그대로 남긴다(사용자 2026-12-23 「확대맵이란 느낌이 들어야지」)
  const wet0=t0;const dry=B.dry;if(dry)t0=s=>{const t=wet0(s),x=s%S,y=s/S|0;return(t===12||t===13)&&x>=dry[0]&&x<=dry[2]&&y>=dry[1]&&y<=dry[3]?1:t};
  const LINE=t=>t===2||t===11||t===13||t===12;
  // 선(길·강)과 건물은 둘레 땅으로 바꿔 놓고 면만 키운다
  const face=new Uint8Array(N);for(let s=0;s<N;s++){let t=t0(s);if(LINE(t)||t>=15&&t<=18){const c={};let best=0;const seen=[s],lv=new Set(seen);for(let i=0;i<seen.length&&i<60;i++)for(let j=0;j<6;j++){const n=NB[seen[i]*6+j];if(n<0||lv.has(n))continue;lv.add(n);seen.push(n);const u=t0(n);if(!LINE(u)&&!(u>=15&&u<=18)&&u!==14&&u!==23&&u!==22&&u!==20&&u!==19)c[u]=(c[u]||0)+1/(1+hexDist(n,s))}
      t=+Object.keys(c).sort((a,b)=>c[b]-c[a])[0]||1}face[s]=t}
  for(let h=0;h<N;h++){const x=h%S,y=h/S|0,px=GX.from(x),py=GY.from(y-(x&1?.5:0)),s=at(px+j1(x,y)*.55,py+j2(x,y)*.55);src[h]=s;let t=face[s];const HARD=t=>t===14||t===24||t>=19&&t<=23;if(!HARD(t)){const u=face[at(px+j1(x,y)*.55+e1(x,y)*ragged,py+j2(x,y)*.55+e2(x,y)*ragged)];if(!HARD(u))t=u}const a=d1(x,y)*calm,b=d2(x,y)*calm,c=d3(x,y)*calm;
    // 넓어진 면에 원작에 있는 만큼의 작은 땅을 다시 넣는다
    if(t===1||t===3){if(a+b*.4>.62)t=5;else if(c+b*.3>.72)t=4;else if(a*.6+c*.6<-.62)t=8}
    else if(t===5){if(a>.45)t=1;else if(c<-.6)t=8}else if(t===4){if(a>.4)t=1}
    else if(t===8){if(a>.5)t=5;else if(a<-.5)t=1;else if(c>.6)t=9}else if(t===9){if(a>.5)t=8;else if(a<-.55)t=10}
    else if(t===10){if(a>.5)t=9;else if(c<-.6)t=19}else if(t===19||t===20){if(a+b*.5>.55)t=10}
    T[h]=t}
  // 직접 고른 자리에 대마도 해협이 없으면 한반도 쪽과 일본 쪽 바다가 끊겨 있다. 억지로 잇지 않고 작은 쪽을 먼바다로 막는다(독도를 일본과 잇지 않는다)
  if(B.free&&J0.jp){const sd=h=>jpBit(J0,src[h]%S+B.view[0],(src[h]/S|0)+B.view[1]),id=new Int32Array(N).fill(-1),C=[];for(let h=0;h<N;h++)if(id[h]<0&&OPEN(T[h])){const z=[h];id[h]=C.length;let j1=0;for(const q of z){j1+=sd(q);for(let j=0;j<6;j++){const n=NB[q*6+j];if(n>=0&&id[n]<0&&OPEN(T[n])){id[n]=C.length;z.push(n)}}}C.push([z.length,j1*2>z.length])}
    if(C.length>1){const m=C.reduce((a,b)=>b[0]>a[0]?b:a);for(let h=0;h<N;h++)if(id[h]>=0&&C[id[h]][1]!==m[1])T[h]=23}}
  const wide=widen(T,k,Math.max(1,Math.round(k*.8)));
  const to=s=>{const x=s%S,y=(s/S|0)-(x&1?.5:0),X=Math.round(GX.to(x)),Y=Math.round(GY.to(y)+(X&1?.5:0));return X>=0&&X<S&&Y>=0&&Y<S?Y*S+X:-1};
  // 선은 이어진 채로 가늘게 다시 그린다
  const draw=(s,n,put)=>{const p=s=>{const x=s%S;return[GX.to(x),GY.to((s/S|0)-(x&1?.5:0))]},[ax,ay]=p(s),[bx,by]=p(n),m=Math.ceil(k*(B.focus?6:3));let last=-1;
    for(let i=0;i<=m;i++){const u=i/m,X=Math.round(ax+(bx-ax)*u+j1(ax+(bx-ax)*u,ay)*k*.35),Y=Math.round(ay+(by-ay)*u+j2(ax,ay+(by-ay)*u)*k*.35+(X&1?.5:0));if(X<0||X>=S||Y<0||Y>=S)continue;const h=Y*S+X;put(h);if(last>=0&&last!==h&&hexDist(last,h)>1){const q=[...Array(6).keys()].map(j=>NB[last*6+j]).find(n=>n>=0&&hexDist(n,h)===1);if(q>=0)put(q)}last=h}};
  const isW=t=>t===12||t===13,big=t=>t===14||t===21||t===24,isR=t=>t===2||t===11;
  const lines=(f,g,put)=>{for(let s=0;s<N;s++){const x=s%S,y=s/S|0;if(x<x0-1||x>x0+w+1||y<y0-1||y>y0+w+1||!f(t0(s)))continue;for(let j=0;j<3;j++){const n=NB[s*6+j];if(n>=0&&(f(t0(n))||g(t0(n))))draw(s,n,put(t0(s)))}for(let j=3;j<6;j++){const n=NB[s*6+j];if(n>=0&&!f(t0(n))&&g(t0(n)))draw(s,n,put(t0(s)))}}};
  lines(isW,big,t=>h=>{if(!big(T[h])){T[h]=t;const n=NB[h*6+1];if(k>2&&n>=0&&!big(T[n])&&t===13&&!isW(T[n]))T[n]=13}});
  lines(isR,t=>t>=15&&t<=17||isR(t),t=>h=>{if(!big(T[h]))T[h]=isW(T[h])?12:t});   // 길이 강을 건너는 자리는 여울
  // 숫자로 적은 땅의 자리는 곧게 B.k배 한 지도의 칸이다. 돋보기를 쓰는 전장에서는 원작 칸으로 되돌린 뒤 같은 돋보기로 옮긴다
  const w1=Math.min(S,Math.ceil(S/B.k)),b0=[Math.max(0,Math.min(S-w1-1,Math.round(B.cx-w1/2)))&~1,Math.max(0,Math.min(S-w1-1,Math.round(B.cy-w1/2)))],mv=B.focus?q=>[GX.to(b0[0]+q[0]/B.k),GY.to(b0[1]+q[1]/B.k)]:null;
  const marks=[];if(B.river)carve(T,[],B,k,B.river,marks,null,mv);
  if(W.hist.line)carve(T,[],B,k,[...W.hist.line].sort((a,b)=>(a.op==="강")-(b.op==="강")).map(l=>[l.n,l.op,l.pts.map(w=>({w})),l.t]),marks,q=>[GX.to(q[0]),GY.to(q[1])]);
  // 방과 문: 관문은 산으로 닫힌 방의 문이다(사용자 2026-12-23 사진). rooms = 방을 둘러싼 두꺼운 산줄기, doors = 산줄기를 뚫고 앉힌 관문 [칸 x, 칸 y, 굴 길이]
  // rooms의 점은 원작 칸이거나 관문 이름이다. 이름이면 그 관문이 산줄기의 문이 되고, 길은 산줄기와 직각으로 난다
  const doorAt=new Map(),spot=n=>{if(typeof n!=="string")return fwd(B.warp,n[0],n[1]);const q=W.hist[B.id].find(q=>q.n===n&&q.x!==undefined);const g=(J0.gaz&&J0.gaz[B.id]||[]).find(g=>g[0].replace("!","")===n),v=B.view||[0,0];return B.at&&B.at[n]||(q?[q.x,q.y]:g?fwd(B.warp,g[1]-v[0],g[2]-v[1]).map(Math.round):null)},doors={...B.doors};
  if(B.rooms){const rn=smooth(B.seed+40,6),f=Math.max(.8,k/2.4);for(const L0 of B.rooms){const L=L0.map(n=>({n,p:spot(n)})).filter(q=>q.p).map(q=>({n:q.n,x:GX.to(q.p[0]),y:GY.to(q.p[1]),p:q.p}));for(let i=1;i<L.length;i++){const ax=L[i-1].x,ay=L[i-1].y,bx=L[i].x,by=L[i].y,m=Math.ceil(Math.hypot(bx-ax,by-ay));
      for(let u=0;u<=m;u++){const X=ax+(bx-ax)*u/m,Y=ay+(by-ay)*u/m;for(let y=Math.floor(Y-9*f);y<=Y+9*f;y++)for(let x=Math.floor(X-9*f);x<=X+9*f;x++){if(x<0||y<0||x>=S||y>=S)continue;const h=y*S+x,d=Math.hypot((x-X)*.866,y-Y)/f+rn(x,y)*1.2;if(BIGW(T[h])||T[h]===22||T[h]===23)continue;if(d<2.6){T[h]=T[h]===12||T[h]===13||T[h]===21?21:19;T.wall[h]=1}else if(T.wall[h]||T[h]===12||T[h]===13)continue;else if(d<4&&T[h]!==19)T[h]=10;else if(d<5.4&&T[h]!==19&&T[h]!==10)T[h]=9}}}
    L.forEach((q,i)=>{if(typeof q.n!=="string")return;const a=L[Math.max(0,i-1)],b=L[Math.min(L.length-1,i+1)],n=(Math.atan2(b.y-a.y,(b.x-a.x)*.866)*180/Math.PI+90+360)%180;let th=0,bd=999;for(const t of[0,30,90,150]){const d=Math.min(Math.abs(t-n),180-Math.abs(t-n));if(d<bd){bd=d;th=t}}doors[q.n]=[q.p[0],q.p[1],Math.max(2.6,6.4/k),th]})}}
  for(const n in doors){const[dx,dy,len,th0]=doors[n],c=to(dy*S+dx);if(c<0)continue;const x=c%S,y=c/S|0;if(Math.min(x,y,S-1-x,S-1-y)<8)continue;const deg=th0===undefined?PASS[n]||0:th0;if(!(B.open||[]).includes(n))doorAt.set(n,{c,th:deg});const th=deg*Math.PI/180,ux=Math.cos(th),uy=Math.sin(th),R=Math.ceil(len*k);
    for(let v=-R;v<=R;v++)for(let q=-1;q<=1;q++){const X=Math.round(x+(ux*v-uy*q)/.866),Y=Math.round(y-(x&1?.5:0)+uy*v+ux*q+(X&1?.5:0));if(X<0||Y<0||X>=S||Y>=S)continue;const h=Y*S+X;if(T[h]>=19&&T[h]!==24||T[h]===10)T[h]=T.wall[h]&&q?8:11;T.wall[h]=0}}
  // 거점: 원작 거점은 모두 키운다. 마을은 성으로, 관문·항구는 그대로
  const places=[],free=h=>T[h]>=1&&T[h]<=11&&ringOk(T,h)&&!places.some(p=>hexDist(p.c,h)<7);const inA=[];
  for(let i=1;i<=343;i++){const a=W.area[i];if(!a)continue;const c=to(a[2]);if(c<0)continue;const x=c%S,y=c/S|0;if(Math.min(x,y,S-1-x,S-1-y)<10)continue;const kk=t0(a[2]);inA.push([i,c,kk===CITY&&a[1]>46?TOWN:kk])}
  inA.sort((a,b)=>(b[2]===CITY)-(a[2]===CITY));let up=0;const cityCap=46-W.hist[B.id].filter(p=>p.k===CITY).length,far=c=>!places.some(p=>p.k===CITY&&hexDist(p.c,c)<(orig&&p.s===3?20:law?LAW.gap:14));let cn=0;
  // 큰 성끼리 서로 민다. 싸움의 차례를 정해 둔 자리(at)와 섬은 그대로 둔다
  const HL=W.hist[B.id],shift=new Map(),wetc=h=>BIGW(T[h])||T[h]>=22,LL=[],seenN=new Set();
  for(const[i,c0,kd]of inA)if(kd===CITY||HL.some(p=>p.n===W.area[i][0]&&p.k===CITY)){LL.push({n:W.area[i][0],x:c0%S,y:c0/S|0,fix:orig&&kd===CITY});seenN.add(W.area[i][0])}
  for(const p of HL)if(p.k===CITY&&!seenN.has(p.n)&&p.x!==undefined){const q=B.at&&B.at[p.n],c=to((q?q[1]:p.y)*S+(q?q[0]:p.x));if(c>=0)LL.push({n:p.n,x:c%S,y:c/S|0,fix:!!(q||p.isl)})}
  const D=B.gap||20;relax(LL,D,B.push||(B.lines==='kr'?22:34),(x,y)=>!wetc((Math.round(y)*S+Math.round(x))));for(const p of LL)shift.set(p.n,Math.round(p.y)*S+Math.round(p.x));
  for(let[i,c0,kd]of inA){const a=W.area[i];if(shift.has(a[0]))c0=shift.get(a[0]);if(B.move&&B.move[a[0]]){const[x,y]=B.move[a[0]],c=to(y*S+x);if(c>=0)c0=c}
    if(kd===PORT){const c=nearest(c0,h=>{if(!(T[h]>=1&&T[h]<=11))return false;let u=0,l=0;for(let j=0;j<6;j++){const n=NB[h*6+j];if(n>=0){if(T[n]===14)u++;else if(WALK(T[n]))l++}}return u>0&&l>0&&!places.some(p=>hexDist(p.c,h)<5)},12);if(c>=0){T[c]=PORT;places.push({n:a[0],c,k:PORT,o:i})}continue}
    if(kd===GATE){const c=nearest(c0,free,8);if(c>=0){T[c]=GATE;places.push({n:a[0],c,k:GATE,o:i})}continue}
    const c=nearest(c0,h=>free(h)&&(kd!==CITY||!places.some(p=>p.k===CITY&&hexDist(p.c,h)<10)),12);if(c<0)continue;if(kd===CITY||cn<cityCap&&far(c)){stampCity(T,c);cn++;places.push({n:a[0],c,k:CITY,s:kd===CITY?3:1,o:i,up:kd===TOWN});if(kd===TOWN)up++}else{T[c]=TOWN;places.push({n:a[0],c,k:TOWN,o:i})}}
  // 역사에 이름이 남은 자리(옛터 경위도). 강의 남북을 지킨다
  let hist=0;const H=W.hist[B.id],river=B.id==="wuzhang"||B.id==="qishan"?t=>WATER(t)&&t!==PORT:t=>t===14||t===24;
  const bank=(h,r)=>{if(!r)return true;if(r==="E"||r==="W"){const x=h%S,q=h-x,see=d=>{for(let i=1;i<=30;i++){const u=x+d*i;if(u<0||u>=S)return 99;if(river(T[q+u]))return i}return 99},e=see(1),w=see(-1);return r==="W"?e<=8&&e<w:w<=8&&w<e}if(B.view){const x=h%S,y=h/S|0;for(let i=1;i<=30;i++)for(const d of[1,-1]){const v=y+d*i;if(v>=0&&v<S&&(T[v*S+x]===13||T[v*S+x]===12))return(d>0)===(r==="N")}return true}const dir=r==="N"?1:-1;for(let i=1,y=h/S|0;i<=60;i++){const v=y+dir*i;if(v<0||v>=S)break;if(river(T[v*S+h%S]))return true}
    for(let i=1,y=h/S|0;i<=60;i++){const v=y-dir*i;if(v<0||v>=S)break;if(river(T[v*S+h%S]))return false}return true};
  const jpOf=s=>W.jpw?W.jpw[s]:jpBit(J0,s%S,s/S|0),side=h=>jpOf(src[h]);   // 밀려난 거점이 한반도 쪽과 일본 쪽 경계를 넘지 않는다
  const lower=c=>{for(const q of places)if(q.k===CITY&&!q.hist&&q.s!==3&&hexDist(q.c,c)<11){for(let j=0;j<6;j++)T[NB[q.c*6+j]]=1;q.k=TOWN;T[q.c]=TOWN;cn--}};
  const place=p=>{const dd=doorAt.get(p.n);if(dd){const dc=dd.c;for(const h of nearSet(dc,1))if(!WALK(T[h]))T[h]=8;T[dc]=GATE;places.push({n:p.n,c:dc,k:GATE,s:2,hist:1,t:p.t,th:dd.th});hist++;return}const old=places.find(q=>q.n===p.n);
    if(old){old.hist=1;old.t=p.t;if(old.k===CITY)old.s=2;else if(old.k===TOWN&&p.k===CITY&&ringOk(T,old.c)){lower(old.c);old.k=CITY;old.s=2;stampCity(T,old.c);cn++}hist++;return}
    const q=B.at&&B.at[p.n];if(q)p={...p,x:q[0],y:q[1],r:""};if(p.x===undefined)return;const c0=!p.isl&&shift.has(p.n)?shift.get(p.n):to(p.y*S+p.x);if(c0<0)return;
    if(p.isl){const x=c0%S,y=c0/S|0;if(Math.min(x,y,S-1-x,S-1-y)<5)return;for(const h of nearSet(c0,4))if(T[h]===23)T[h]=14;island(T,places,p,c0);hist++;if(p.k===CITY)cn++;return}const wet=h=>{let u=0,l=0;for(let j=0;j<6;j++){const n=NB[h*6+j];if(n>=0){if(T[n]===14)u++;else if(WALK(T[n]))l++}}return u>0&&l>0};
    const rough=t=>t>=1&&t<=11||t===19||t===20,site=h=>{if(!B.view||p.k===PORT)return p.k===PORT?wet(h):ringOk(T,h);for(let j=0;j<6;j++){const n=NB[h*6+j];if(n<0||!rough(T[n])||wallAt(T,n))return false}return !wallAt(T,h)};   // 산이 막은 이름난 자리는 땅을 골라 제자리에 세운다
    const home=to(p.y*S+p.x),js=home<0?-1:side(home);let c=-1;for(const[cg,far]of[...(q&&B.pin?[[LAW.gap,6]]:[]),[D-1,9],[D-3,9],[10,9],[10,34]]){c=nearest(c0,h=>(B.view&&p.k!==PORT?rough(T[h]):T[h]>=1&&T[h]<=11)&&(js<0||side(h)===js)&&site(h)&&bank(h,p.r)&&!places.some(q=>hexDist(q.c,h)<(p.k===CITY&&q.k===CITY?(q.hist||q.s===3?cg:5):5)),far);if(c>=0||p.k!==CITY)break}if(c<0&&p.k!==CITY)c=-1;if(c<0)return;
    // 바짝 붙은 이름 없는(원작) 작은 성은 마을로 돌린다
    if(p.k===CITY)lower(c);
    if(B.view&&p.k!==PORT)for(let j=0;j<6;j++){const n=NB[c*6+j];if(T[n]>=19)T[n]=8}
    hist++;if(p.k===CITY){stampCity(T,c);cn++}else T[c]=p.k;places.push({n:p.n,c,k:p.k,s:2,hist:1,t:p.t})};
  for(const n of doorAt.keys())place(H.find(p=>p.n===n)||{n,k:GATE});H.filter(p=>p.x===undefined).forEach(place);H.filter(p=>p.x!==undefined&&!doorAt.has(p.n)).sort((a,b)=>(b.isl||0)-(a.isl||0)||b.s-a.s).forEach(place);
  const vital=new Set([...Object.keys(B.field||{}),...(B.keep||[]),...(B.flow||[]),...(B.routes||[]).flat()]),rank=p=>p.isl?9:B.pin&&B.at[p.n]?5:p.s===3?4:B.at&&B.at[p.n]?3:p.hist||vital.has(p.n)?2:0;
  if(law)said.push(...apart(T,places,rank));fields(T,places,B,said);
  // off = 관문의 산줄기가 지나가면 안 되는 자리 [거점,dx,dy,반지름]. 산관의 줄기가 오장원 앞을 가로막아 위수로 못 나갔다(map1225-24)
  places.shore=B.shore;if(B.off){places.off=new Set();for(const[n,dx,dy,r]of B.off){const p=places.find(p=>p.n===n);if(p)for(const h of nearSet(p.c+dx+dy*S,r))places.off.add(h)}}
  carve(T,places,B,k,B.land,marks,null,mv);wings(T,places,()=>true);fields(T,places,B,said,1);
  const keep=new Set();places.forEach(p=>{keep.add(p.c);for(let j=0;j<6;j++)keep.add(NB[p.c*6+j])});closeEdge(T,h=>keep.has(h));
  join(T,h=>keep.has(h),()=>false);
  const shutSea=closeSea(T,places,B);
  let port=addPorts(T,places,Math.max(0,(B.ports||10)-places.filter(p=>p.k===PORT).length),(c,i)=>{T[c]=PORT;return{n:"새 항구 "+(i+1),c,k:PORT,nw:1}});closeIdle(T,places,B);
  let water=0;for(let h=0;h<N;h++)if(BIGW(T[h]))water++;const wt=Math.max(250,water/40),isle=isles(T,places,wt,Math.max(0,Math.round(water/wt)-places.filter(p=>p.k===PORT).length),(c,i)=>({n:"섬 나루 "+(i+1),c,k:PORT,nw:1,isle:1}));
  let open=0;for(let h=0;h<N;h++)if(WALK(T[h]))open++;const room=343-places.length;
  // 빈 땅: 옛 고을(gazetteer.txt)을 제자리에 세운다. 다른 성에서 먼 곳부터 성으로, 성이 46개가 차면 마을로. 그래도 넓게 비는 곳에만 마을을 더 두고, 가까운 이름난 곳의 방향으로 부른다
  const vx=B.view?B.view[0]:0,vy=B.view?B.view[1]:0,cap=law?Math.min(B.cap||58,Math.floor((LAW.areas-places.filter(p=>p.k===PORT||p.k===GATE).length)/(LAW.town+1.35))):B.cap||CAP,gz=county(T,places,J0,B.gaz||(B.lines==="kr"?[B.id]:["han"]),(x,y)=>{[x,y]=fwd(B.warp,x-vx,y-vy);x=Math.round(x);y=Math.round(y);return x<0||y<0||x>=S||y>=S?-1:to(y*S+x)},cap,GAP,()=>true,law&&{vital,rank});
  // 원작의 큰 성 둘레는 원작처럼 비워 둔다: 바짝 선 옛 고을은 이름 붙은 마을로
  if(orig&&!law)for(const q of places)if(q.gz&&q.k===CITY&&places.some(p=>p.s===3&&p.k===CITY&&hexDist(p.c,q.c)<18)){for(let j=0;j<6;j++)T[NB[q.c*6+j]]=1;q.k=TOWN;T[q.c]=TOWN}
  if(law){said.push(...apart(T,places,rank));if(orig)said.push(`경계 땅 ${borderLand(T,places,B.seed)}칸`);roads(T,places,()=>true)}
  // 마을 이름: 아직 쓰지 않은 땅이름 가운데 가까운 것(배율맵에서 22칸 안), 없으면 가까운 곳의 방향
  const names=law&&!B.view?["han","hanv"].flatMap(k=>J0.gaz&&J0.gaz[k]||[]).map(g=>({n:g[0].replace("!",""),c:to(g[2]*S+g[1])})).filter(g=>g.c>=0):[],plain=direct(T,places),named=c=>{let b=null,bd=23;for(const g of names)if(!g.used&&!places.some(p=>p.n===g.n)){const d=hexDist(g.c,c);if(d<bd){bd=d;b=g}}if(!b)return plain(c);b.used=1;T[c]=TOWN;return{n:b.n,c,k:TOWN,nw:1,name:1,gz:1}};
  const town=law?villages(T,places,B,named):fill(T,places,250,Math.min(room,343-places.length),direct(T,places),B.seed+9);
  if(B.free){const goal=Math.min(46,places.length>>3);let have=places.filter(p=>p.k===CITY);while(have.length<goal||!have.length){let b=null,bd=-1;for(const p of places)if(p.k===TOWN&&ringOk(T,p.c)){let d=1e9;for(const c of have)d=Math.min(d,hexDist(c.c,p.c));if(!have.length)d=300-hexDist(p.c,110*S+110);if(d>bd){bd=d;b=p}}if(!b||have.length&&bd<13)break;b.k=CITY;b.s=1;b.up=1;up++;stampCity(T,b.c);have.push(b)}}
  // 길이 새 거점까지 닿게 한다: 성마다 가장 가까운 두 성으로 가도를 잇는다
  roads(T,places,()=>true);
  const zone=Uint8Array.from(src,jpOf);let R=(law?lawSettle:settle)(T,places,{zone,reach:12*k,B});homes(R);
  // 다른 이름으로 부를 거점: call = [옛 이름,새 이름,칸 x,칸 y]. 그 이름을 딴 방향 마을도 함께 바뀐다
  for(const[was,now,x,y]of B.call||[]){let b=null,bd=1e9;for(const p of places)if(p.n===was){const d=x===undefined?0:hexDist(p.c,y*S+x);if(d<bd){bd=d;b=p}}if(!b)continue;b.n=now;if(!places.some(p=>p.n===was))for(const p of places)if(p.dir&&p.n.startsWith(was+" "))p.n=now+p.n.slice(was.length)}
  callPlaces(R,B);tune(places,B,k===B.k);if(B.late||B.touch){const left=R.left;R=(law?lawSettle:settle)(T,places,{zone,reach:12*k,B});R.left=left;homes(R)}   // 마을 이름은 여기서야 정해지므로 다시 나눈다
  if(law){R=trimLinks(R,B,{zone,reach:12*k,B});if(typeof require!=='undefined'&&k===B.k){R=require('./battle_tidy.js').tidy(R,B,{zone,reach:12*k,B},TOOLS());require('./battle_roads.js').pave(R,B);require('./battle_tidy.js').yard(R,{zone,reach:12*k,B},TOOLS())}if(typeof require!=='undefined')R.gaps=require('./battle_block.js').gaps(R,B);
    for(let h=0;h<N;h++)if(R.A[h]<0&&OPEN(R.T[h]))R.T[h]=19}   // 닫은 바다에 둘러싸여 거점이 없는 섬 조각은 산으로 닫는다(임자 없는 땅은 편집기가 받지 않는다)
  R.said=said;R.laid=T.laid||[];R.jp=places.map(p=>zone[p.c]);R.edge=border(R);R.marks=marks.filter(m=>m.c>=0&&m.t);R.src=src;R.win=[x0,y0,w];R.map=[GX,GY];R.stat={holed:T.holed||0,from:inA.length,up,hist,town,port,isle,wide,gz,shutSea};
  // 세력: 원작에서 딸려 있던 성의 주인을 그대로 따른다. 새 거점은 가장 가까운 원작 거점을 따르고, 이름난 자리는 역사대로 정한다
  const lord=i=>B.own[W.city[W.area[i][1]]]||"",old=B.view&&!B.free?places.filter(p=>p.hist&&!p.isl&&p.k===CITY):places.filter(p=>p.o);
  places.forEach(p=>{const h=W.hist[B.id].find(q=>q.n===p.n);if(h)p.f=h.f||(p.o?lord(p.o):"");else if(p.o)p.f=lord(p.o);else{let b=null,bd=1e9;for(const q of old){const d=hexDist(q.c,p.c);if(d<bd){bd=d;b=q}}p.f=b?b.o?lord(b.o):(W.hist[B.id].find(q=>q.n===b.n)||{}).f||"":""}});
  if(B.hold)for(const f in B.hold)for(const p of places)if(B.hold[f].includes(p.n))p.f=f;
  R.force=places.map((p,i)=>p.k===CITY||p.k===GATE?p.f:places[R.base[i]]?places[R.base[i]].f:"");
  return R}
const HEBEI_SAY=[["사릉진",5,50],["미직",15,92],["광녕",72,25],["도창",202,152],["고랑",13,102],["평성",32,54],["부려",201,6],["거용",83,32],["청형",145,37],["망평",213,8],["성평",131,99],["유현",82,57],["하밀",213,159],["분양",27,106],["정양",54,98],["무주",17,72],["마성",66,50],["자현",158,14],["고밀",193,186],["제혜",122,36],["하락",64,27],["반현",67,34],["정릉",138,26],["음관",26,78],["극양",36,62],["양락",178,53],["우성",37,106],["교려",193,7],["극성",181,11],["광천",107,133],["무읍",111,116],["여기",92,28],["인현",19,108],["난성",66,116],["신창",128,77],["구문",82,107],["누현",169,67],["독항",92,59],["중읍",125,110],["안시",213,40],["영수",71,98],["동평서",135,94],["문현",213,46],["군도",100,47],["고성",135,86],["고죽성",164,55],["염산",154,126],["섭현",59,136],["낙안",173,124],["이현",163,130],["박창",174,137],["습옥",156,139],["당리",207,140],["이안",206,168],["신안평",151,76],["주현",80,63],["언사",14,207],["동군",89,199],["무덕",54,198],["급현",55,191],["공현",26,211],["기수",60,194]];
const HEBEI=[
   ["조조의 큰길","길",["형양","호뢰관","낙양"],"형양에서 호뢰관을 지나 낙양에 닿는 길. 서쪽 병주가 움직이면 이 길로 막으러 간다"],["","길",["업","여양"]],["","길",["업","한단"]],
   ["원소가 내려온 길","길",["백마","관도"],"황하를 건넌 군사가 백마를 지나 관도로 가는 길. 관도대전 때 원소가 내려온 길이다"],
   ["역경을 에워싼 길","길",["중산","장성문","탁"],"중산에서 장성의 서쪽 문을 지나 탁으로 드는 길목. 원소는 이 문을 깨지 못해 여러 해를 보냈다"],
   ["노룡새 길","길",["북평","노룡새","평강","유성"],"바닷가 길이 물에 잠기자 전주가 알려 준 옛길. 조조는 돌아오는 길에 물과 군량이 떨어져 말 수천 마리를 잡았다"],
   ["유주로 도는 길","길",["안문","대","거용관","계"],"병주에서 대를 지나 거용관으로 드는 길. 멀지만 역경의 성벽을 만나지 않는다"],
   ["정형 길","길",["진양","정형관","상산"],"병주에서 태행산을 넘어 기주로 나오는 고갯길"]];
const BATTLES=[
 // 전장은 경위도가 아니라 싸움의 흐름으로 짠다(사용자 2026-12-23). flow = 큰 싸움이 지나가는 차례이고 지도 전체를 써야 한다. at = 거점을 세울 원작 칸(경위도보다 먼저)
 {id:"guandu",town:["범","안읍","맹현","신식","양하","성보","노","제북","평지","축양","용항","옹구"],mid:1,cut:[["석현","민지"],["광성관","석현"]],sea:0,say:[["평원진",156,22],["지주",9,93],["임장",143,21],["발간",149,15],["합비",207,201],["양아",172,48],["고당",193,20],["치평",195,28],["하양",27,76],["회현",59,63],["공현",39,92],["낙구",50,92],["권현",62,82]],shift:{평원:[160,12]},made:"guandu",han:1,names:"han",cx:110,cy:110,k:1,seed:101,ports:14,name:"관도대전",year:"200년 2월",base:"원작 101번 「관도대전」",note:"원소는 황하 북쪽에서 백마·연진·양무·관도를 차례로 밀고 내려와 허창을 누른다. 조조는 허창을 등지고 관도에서 버틴다. 그 뒤로 여남의 유비와 회남의 손책이 허창을 노린다. 손책이 죽은 4월과 유비가 여남에서 움직인 7월을 한 장면에 모았다.",own:{},side:{"원소":"#e0b13a","조조":"#4f7fd0","유비":"#3f9a5c","손책":"#d0533f"},flow:["업","백마","관도","허창","여남"],routes:[["여남","허창"],["수춘","허창"],["업","허창"]],choke:[["광성관","완","구씨",1.15],["호뢰관","형양","낙양",1.2]],land:[
   ["","길",["업","여양"]],
   ["원소가 내려온 길","길",["백마","오소","양무","관도","중모","허창"],"백마에서 관도를 지나 허창까지. 원소가 내려올수록 허창이 눌리고 보급 길은 길어진다"],
   ["오소 가는 길","길",["오소","백마"],"원소의 군량이 오가던 길. 이 길이 끊기면 앞선 군대가 굶는다"],
   ["조조의 기습 길","길",["관도","박랑사","남연","오소"],"조조가 밤에 오천 군사로 오소를 불태우러 간 샛길"],
   ["오소택","땅",4,["오소",7,-3],10,5,"오소를 둘러싼 늪. 들어가는 길이 좁다"],
   ["","땅",5,["오소",-5,5],4,3],
   ["포전택","땅",4,["관도",-13,3],6,6,"관도 서쪽의 큰 늪"],
   ["유비가 치고 올라온 길","길",["여남","은강","허창"],"조조가 관도에 묶인 사이 유비가 허창 아래를 휩쓴 길"],
   ["손책이 노린 길","길",["여강","수춘","허창"],"강동의 손책이 허창을 치려던 길. 허창 동남쪽이 비어 있다"],
   ["","길",["완","양적","허창"]],
   ["","길",["낙양","형양","관도"]],
   ["대야택","땅",4,["범",-6,8],9,6,"정도와 동아 사이의 큰 늪. 청주로 가는 군대를 북쪽과 남쪽으로 가른다"],
   ["여남 숲","땅",5,["여남",-9,-15],10,3.5,"유벽의 무리가 숨던 숲"],
   ["","길",["여남","은강","허창"]],
   ["","길",["곤양","허창"]]]},
 {id:"luoyang",touch:[["포전","고성채"]],town:["평여","합양","척구","위현","동혼","양","순양","신급","외황","상","어","지현"],skip:["풍릉도","대우도","맹주","백구"],say:[["지주",77,83],["분음",47,21],["북망산",126,82],["활대",200,57]],cut:[["운양관","의양성"],["의양성","영보"]],sea:0,made:"luoyang",han:1,names:"han",cx:110,cy:110,k:1,seed:190,ports:14,name:"반동탁 연합과 낙양의 관문",year:"190년 1월",base:"원작 「반동탁연합」 무렵의 무장",note:"낙양은 산으로 닫힌 방이고 관문은 그 방의 문이다. 동쪽은 호뢰관 하나, 서쪽은 함곡관과 동관이 차례로 막는다. 남쪽은 두 겹이다. 광성관을 넘어도 이궐관이나 육혼관이 또 있다. 원소는 북쪽 강 건너, 조조는 동쪽, 손견은 남쪽에서 문을 두드린다. 한 문을 열면 다른 문의 수비가 갇힌다.",own:{},side:{"동탁":"#7a4fa3","원소":"#e0b13a","조조":"#4f7fd0","손견":"#d0533f","원술":"#c77b3b"},flow:["노양","광성관","이궐관","낙양"],routes:[["장안","낙양"],["산조","낙양"],["노양","낙양"]],choke:[["광성관","노양","낙양",1.3],["호뢰관","산조","낙양",1.2],["함곡관","홍농","낙양",1.3],["동관","신풍","홍농",1.3]],land:[
   ["손견의 길","길",["노양","광성관","이궐관","낙양"],"양인에서 이긴 손견이 낙양으로 들어간 길"],
   ["서쪽 길","길",["장안","동관","홍농","함곡관","낙양"],"동탁이 장안으로 물러난 길"],
   ["동쪽 길","길",["산조","형양","호뢰관","낙양"],"연합군이 모인 산조에서 호뢰관까지"],
   ["","길",["육혼관","광성관"]],
   ["","길",["낙양","육혼관"]],
   ["포전택","땅",4,["형양",19,8],7,5,"형양 동쪽의 큰 늪. 큰길을 벗어나면 돌아가야 한다"],
   ["","길",["산조","형양","호뢰관"]],
   ["","길",["이궐관","구씨","낙양"]],
   ["양인 언덕","땅",8,["양인",3,5],9,4,"손견이 화웅을 벤 낮은 언덕"],
   ["","땅",8,["광성관",-8,2],7,4]]},
// 관도대전 확대2(mapfix1229-7, 사용자 2026-12-29 「관도대전 확대 v2로 하북중심으로 관도 -허창 -여남 - 손책 까지 다시 구상할까?」): 원소의 네 주를 지도 안에 넣어 땅의 크기로 강약을 보인다
//<hebei>
//<hefei>
// 합비 공방전(215년 8월, mapfix1229-18). 근거: legacy_sc/합비-공방전-215년-역사-지리-조사.md
 {id:"hefei215",mid:1,lane:4,seaDeep:9,made:"hefei215",names:"han",say:[["천당채",35,98],["소하",116,12],["노자산",142,59],["백수당",163,47],["야산",155,69],["방산",157,106],["여량",98,14],["무원",115,6],["숙예",131,25],["사오",131,8],["건릉",141,6],["마릉산",144,14],["술양",155,16],["연수",166,23],["구현",171,6],["이로",182,13],["부녕",182,26],["운제관",189,27],["임회",112,53],["사홍",134,43],["귀인",140,34],["성자호",146,39],["각성",150,33],["홍택",158,52],["보응",178,43],["흥화",186,52],["건호",188,37],["동대",197,59],["대풍",207,53],["와부호",78,75],["낙간",90,74],["횡간산",104,71],["호량",115,60],["사퇴산",119,84],["황보산",123,77],["가산",126,69],["내안",140,72],["저주",144,81],["천장",150,61],["과보산",155,82],["의징",160,73],["소백",181,74],["태흥",200,80],["자호",151,105],["횡산",156,112],["탕산",162,98],["적산",170,110],["단도",173,101],["모산",175,106],["금단",180,117],["격호",187,116],["강음",188,101],["매리",195,114],["남릉",144,142],["고숙",147,122],["경정산",151,138],["고순",163,122],["광덕",171,139],["막간산",179,148],["국산",185,126],["마적산",192,122],["남심",200,144],["송릉",211,132],["곤산",212,123],["정덕",141,156],["회안",156,162],["고령",90,197],["난계",161,204],["포강",193,189],["신창",206,195]],han:1,cx:110,cy:110,k:1,seed:215,ports:23,name:"합비 공방전",year:"215년 8월",base:"원작 14번(215년)의 무장",note:"조조의 본대가 한중에 가 있는 여름, 손권이 십만이라 부른 군사로 합비에 나아간다. 장강과 유수, 소호, 합비는 한 물길이다. 수춘의 구원군은 회수를 건너 뭍으로 와야 한다.",own:{},tribe:{산월:49},side:{"조조":"#4f7fd0","손권":"#d0533f"},flow:["건업","거소","합비","수춘"],routes:[["합비","수춘"],["서현","여강"],["건업","오"]],choke:[["협석관","서현","여강",1.1]],land:[
   ["손권의 진군로","길",["거소","소요진","합비"],"소호의 북쪽 기슭을 따라 합비로 가는 길. 손권은 돌아가는 길에 소요진의 끊긴 다리를 말로 뛰어넘었다"],
   ["합비의 뒷길","길",["합비","성덕","수춘"],"수춘에서 합비로 가는 구원군의 길"],
   ["조휴의 길","길",["합비","서현","협석관","석정","여강"],"호수를 등지고 강을 낀 좁은 길. 들어가기는 쉽고 나오기는 어렵다. 228년 조휴가 이 길에서 크게 졌다"],
   ["조비의 광릉 길","길",["회음","광릉"],"조비가 두 해 거푸 장강까지 내려온 길"],
   ["단양의 산길","길",["완릉","천추관","신도"],"하제가 산월을 치러 들어간 산속 길"],
   ["","길",["수춘","육안"]],["","길",["건업","경구","비릉","오"]],["","길",["전당","회계"]]]},
//</hefei>
 // 하북쟁란(202년)과 역경(199년): 같은 땅(mapfix1229-9~14). 구도는 원작 지도의 거점 자리를 따른다(real_tables.py frame)
 {id:"hebei202",mid:1,lane:3,seaDeep:10,shift:{임치:[171,156],북해:[194,161],음안:[99,185]},made:"hebei202",names:"han",say:HEBEI_SAY,han:1,cx:110,cy:110,k:1,seed:202,ports:12,name:"하북쟁란",year:"202년 6월",base:"원작 13번(202년)의 무장",note:"원소가 죽고 원씨는 셋으로 갈렸다. 원상은 업과 유주를, 원담은 청주를, 고간은 병주를 쥐었다. 조조는 황하 남쪽의 성 다섯 곳에서 올라온다. 원상의 마지막 성은 노룡새 너머에 있다.",own:{},tribe:{유성:46,탄한산:47,평양:48},side:{"원상":"#e0b13a","원담":"#d6783c","고간":"#9a63c9","조조":"#4f7fd0","공손도":"#3f9a5c","장연":"#7a8791"},flow:["형양","백마","여양","업"],routes:[["업","한단"],["평원","남피"],["상당","업"],["계","북평"]],choke:[["장성문","중산","탁",1.1],["노룡새","북평","평강",1.1]],land:HEBEI},
 {id:"hebei199",mid:1,lane:3,seaDeep:10,shift:{임치:[171,156],북해:[194,161],음안:[99,185]},made:"hebei202",names:"han",say:HEBEI_SAY,han:1,cx:110,cy:110,k:1,seed:202,ports:12,lords:{"원소": ["업", "한단", "여양", "내황", "거록", "신도", "청하", "중산", "하간", "낙성", "장무", "남피", "평원", "역성", "임치", "북해", "진양", "상당", "계휴", "낙평", "상산"], "공손찬": ["역경", "탁", "계", "어양", "북평", "비여", "평강", "상곡"], "조조": ["형양", "백마", "복양", "낙양", "하내"]},name:"역경 공방전",year:"199년 1월",base:"원작 12번(198년)의 무장",note:"공손찬은 역경에 높은 누대를 쌓고 곡식 삼백만 섬을 쟁였다. 원소가 기주와 병주의 군사를 몰아 에워싼다. 계와 북평의 산출이 등 뒤에서 역경을 먹인다. 상산의 장연이 구원하러 오고, 조조는 황하 남쪽에서 때를 기다린다.",own:{},tribe:{유성:46,탄한산:47,평양:48},side:{"공손찬":"#e8e4da","원소":"#e0b13a","조조":"#4f7fd0","공손도":"#3f9a5c","장연":"#7a8791","선우보":"#3aa6a6","수고":"#a06e46"},flow:["중산","탁","계"],routes:[["업","한단"],["하간","중산"],["계","북평"],["형양","낙양"]],choke:[["장성문","중산","탁",1.1],["노룡새","북평","평강",1.1]],land:HEBEI},
//</hebei>
 {id:"guandu2",mid:1,sea:0,made:"guandu2",names:"han",say:[["해양항",213,31],["낙안",211,46],["저양",117,7],["평형",95,16],["고도",23,88],["요양",37,54],["고류",97,8],["비여",211,19],["반지",112,12]],han:1,cx:110,cy:110,k:1,seed:200,ports:16,name:"관도대전 확대2",year:"200년 2월",base:"원작 4번(200년)의 무장",note:"원소는 기주·유주·병주·청주를 모두 쥐고 황하를 건넌다. 조조는 관도에서 길목 하나로 버틴다. 여남의 유비와 회남의 손책이 허창의 뒤를, 태산의 장패와 상산의 장연이 원소의 옆을 노린다.",own:{},side:{"원소":"#e0b13a","조조":"#4f7fd0","유비":"#3f9a5c","손책":"#d0533f"},flow:["업","여양","오소","관도","허창"],routes:[["여남","허창"],["수춘","허창"],["태산","임치"],["신도","업"]],choke:[["호뢰관","형양","낙양",1.1]],land:[
   ["","길",["업","여양"]],
   ["원소가 내려온 길","길",["오소","관도","허창"],"오소에서 관도를 지나 허창까지. 원소가 내려올수록 보급 길은 길어진다"],
   ["조조의 기습 길","길",["관도","관도대","남연","오소"],"조조가 밤에 오천 군사로 오소를 불태우러 간 샛길"],
   ["오소택","땅",4,["오소",7,-3],8,4,"오소를 둘러싼 늪. 들어가는 길이 좁다"],
   ["하북의 군량길","길",["계","역경","낙성","신도","업"],"유주와 기주의 곡식이 업으로 모이는 길"],
   ["유비가 치고 올라온 길","길",["여남","은강","허창"],"조조가 관도에 묶인 사이 유비가 허창 아래를 휩쓴 길"],
   ["정형 길","길",["진양","정형관","상산"],"병주에서 태행산을 넘어 기주로 나오는 고갯길"]]},
 {id:"yiling",mid:1,sea:0,made:"yiling",names:"yiling",say:[["건창",188,188],["한천",159,119],["적벽",165,174],["무현",74,114],["백제성",64,105],["구당협",57,127],["융중",99,79],["습가지",109,96]],han:1,cx:110,cy:110,k:1,seed:219,ports:24,name:"이릉과 양번",year:"219년 겨울",base:"원작 23번(219년)의 무장",note:"관우는 번성을 에워싼 채 강릉을 잃었다. 유비는 삼협을 내려와 자귀를 두드린다. 장강이 이릉에서 넓어지면 두 기슭은 배가 있어야 이어진다. 강 남쪽의 유비와 강 북쪽의 황권, 한수를 사이에 둔 언성과 의성이 저마다 강 하나를 두고 갈린다.",own:{},side:{"유비":"#3f9a5c","조조":"#4f7fd0","손권":"#d0533f"},flow:["영안","자귀","이릉","강릉"],routes:[["완","번성"],["의성","강릉"],["상용","의성"]],land:[
   ["","길",["영안","무현","건평","자귀"]],
   ["","길",["완","신야","번성"]],
   ["","길",["언성","번성"]],["무관 길","길",["상락","무관","남향"],"장안과 남양을 잇는 산길"],["순양 길","길",["서성",[54,47],[62,46],[70,45],[80,41],[88,37],[96,38],"남향"],"한수 북쪽 기슭을 따라 난 길"],
   ["","길",["양양","의성","당양","강릉"]],
   ["효정 숲","땅",5,["이도",-4,-4],4,2.4,"유비가 마른 숲을 따라 진영을 이어 세운 곳. 불이 번지기 쉽다"],
   ["마안산","땅",9,["이도",-9,2],3,3,"진영이 불탄 뒤 유비가 군사를 모아 버틴 산"]]},
 {id:"chibi",town:["여릉","교양","평춘","서평","여음","유현","여간","잠현","애현","임여"],say:[["파하",150,97],["단풍",144,91],["현산",16,64],["등새",42,53],["파구",72,153],["동정",56,142]],shift:{번구:[123,111],악:[138,122]},sea:0,made:"chibi",han:1,names:"han",cx:110,cy:110,k:1,seed:102,ports:14,name:"적벽대전",year:"208년 9월",base:"원작 102번 「적벽대전」",note:undefined,own:{},side:{"조조":"#4f7fd0","유비":"#3f9a5c","손권":"#d0533f"},flow:["양양","강릉","오림","적벽","시상"],routes:undefined,land:[["","강",[[38,46],[37,49],[36,52]]],
   ["화용도","땅",4,["오림",-8,-1],9,6,"조조가 달아난 진창길. 늪 사이에 좁은 길 하나뿐이다"],
   ["","땅",7,["오림",-7,-3],4,1.6],
   ["","땅",7,["화용",6,4],4,1.6],
   ["","길",["오림","화용","강릉"]],
   ["오림 숲","땅",5,["오림",-5,-4],4,3,"조조 진영 뒤의 숲. 불이 번지기 쉽다"],
   ["","땅",5,["오림",-6,6],5,2.5],
   ["적벽 벼랑","벼랑","적벽",9,"배를 댈 곳이 한 군데뿐인 강가 절벽"],
   ["남병산","땅",9,["적벽",9,4],5,4,"적벽 뒤의 산"],
   ["이릉 협곡","땅",10,["이릉",4,-9],7,5,"장강이 산을 빠져나오는 목"]]},
 {id:"wuzhang",say:[["역성",32,118]],town:["의거","방거","부시","순양","환도","조나","임경","신양","현친","순고","지양","농현","운양"],made:"wuzhang",late:{월지:9,니양:4,보계:8},inner:["약양","장가천"],han:1,names:"han",cx:110,cy:110,k:1,seed:104,ports:-1,name:"오장원 전투",year:"233년 10월",base:"원작 104번 「오장원 전투」",note:undefined,own:{},side:{"위":"#4f7fd0","촉":"#3f9a5c"},flow:["한중","오장원","장안"],routes:undefined,choke:[["양평관","기산","한중",1.2]],off:[["오장원",0,-7,13],["오장원",4,3,4],["오장원",7,5,2],["오장원",-3,5,3]],land:[
   ["오장원 대지","땅",8,["오장원",-3,0],8,5,"앞은 위수, 뒤는 진령인 높은 벌판"],
   ["오장원 벼랑","땅",20,["오장원",0,-3],2.2,1.1,"앞이 깎아지른 벌판. 위수로 내려가는 비탈은 몇 곳뿐이다"],
   ["","땅",20,["오장원",-8,-3],2.8,1.1],
   ["","땅",20,["오장원",9,-3],1.8,1.1],
   ["","땅",8,["오장원",-3,-5],2.4,3],
   ["둔전벌","땅",1,["오장원",9,-3],3,2.4,"제갈량이 군사를 나누어 밭을 갈게 한 곳"],
   ["북원 언덕","땅",8,["북원",-1,-2],5,3,"곽회가 먼저 차지한 위수 북쪽의 언덕"],
   ["","땅",20,["오장원",-13,1],1.2,3],
   ["","땅",20,["오장원",7,2],1.2,2.6],
   ["","땅",8,["기곡",-1,0],9,5],
   ["야수","강",[["사곡관",1,-2],["오장원",8,3],["오장원",9,-6]],"사곡에서 나와 위수로 드는 물"],
   ["호로곡","골",["오장원",-14,-1],5,"입구가 하나뿐인 골짜기. 사마의가 갇힌 곳으로 전한다"],
   ["목문도","길",["노성","목문"],"장합이 화살을 맞은 좁은 골짜기"],
   ["","땅",19,["목문",-6,-3],2.5,4],
   ["","땅",19,["목문",6,2],2.5,4],
   ["포사도","길",["포중","사곡관","오장원"],"한중에서 오장원으로 나오는 산길"],
   ["진창도","길",["무도","산관"],"산관을 지나 진창으로 나오는 산길"],
   ["자오곡","길",["낙성","장안"],"위연이 장안을 바로 치자고 한 산길"],
   ["","길",["양평관","포중"]],
   ["","길",["기산","양평관"]],
   ["북원 여울","길",["활락성","북원"],"곽회가 북원을 먼저 차지해 막은 여울. 건너면 농서로 가는 길이 끊긴다"]]},
 {id:"imjin",say:[["강화",93,100],["수안",95,80],["안악",87,85],["벽란도",104,89],["풍덕",107,96],["장단",116,84],["부평",106,111],["김포",97,113]],exit:["갑산"],inner:["죽령","황주","안변","춘천","원주","계명산","철령관","자비령","회양","봉화","옹진","봉산","중화","북청","안악","행산","이인","수안","양구","치악산","문막","진부"],touch:[["대관령","횡성"]],dry:0,cap:57,shore:1,hold:{조선:["위원"]},more:[{n:"서생포",k:18,s:1,f:"일본",t:"가토 기요마사가 왜성을 쌓고 머문 울산 남쪽의 포구"},{n:"합천",k:16,s:2,f:"의병",t:"곽재우와 정인홍, 김면의 의병이 모인 낙동강 서쪽 고을"},{n:"노량",k:18,s:2,f:"조선",isl:1,t:"남해도와 하동 사이의 좁은 바다. 이순신이 마지막으로 싸운 곳"},{n:"칠천도",k:18,s:2,f:"조선",isl:1,t:"거제도 북쪽의 섬. 조선 수군이 한 번 크게 무너진 바다"},{n:"거제",k:15,s:2,f:"조선",isl:1,t:"이순신이 첫 승리를 거둔 옥포가 있는 큰 섬"},{n:"당포",k:18,s:2,f:"조선",isl:1,t:"미륵도의 포구. 이순신이 거북선을 앞세워 이긴 곳"},{n:"가덕도",k:18,s:2,f:"",isl:1,t:"부산 앞바다의 섬. 조선 수군이 여기 모여 부산포를 쳤다"},{n:"절이도",k:18,s:1,f:"조선",isl:1,t:"고흥 앞의 섬. 이순신이 명의 진린과 함께 이긴 바다"},{n:"고금도",k:18,s:2,f:"조선",isl:1,t:"이순신이 마지막으로 수군 본영을 둔 섬"},{n:"벽파진",k:18,s:2,f:"조선",isl:1,t:"진도의 나루. 이순신이 명량 싸움을 앞두고 머문 곳"},{n:"와니우라",k:18,s:1,f:"일본",t:"대마도 북쪽 끝의 포구. 조선으로 건너가는 배가 여기서 바람을 기다렸다"}],choke:[["작원관","동래성","대구",1.25]],call:[["김해","바꿀 곳"],["양산","김해"],["바꿀 곳","양산"]],none:["제주도"],town:["소패"],isle:["한산도","옥포"],at:{서생포:[151,149],동래성:[148,157],한산도:[134,163],노량:[129,167],칠천도:[138,160],옥포:[143,163],거제:[140,165],당포:[133,169],가덕도:[144,158],절이도:[122,171],고금도:[112,173],벽파진:[103,167],와니우라:[149,161],진주성:[134,154],합천:[127,145],산해관:[67,58],의주:[99,70],봉황성:[92,65],한성:[124,103],행주산성:[113,105],원주:[141,110],독산성:[123,119],연안:[112,102],개성:[116,93],평양성:[119,83],안주:[108,76],영변:[112,67],황주:[105,91],금산:[120,137],강릉:[152,109],충주:[134,121]},rooms:[[[34,86],[35,76],"산해관",[35,58],[36,38]],[[147,113],"죽령","조령관","추풍령","팔량치",[137,145],[139,149]]],name:"임진왜란",year:"1592년 4월",base:"원작에 없음. 새로 만든다",view:[138,-61],warp:KR,lines:"kr",ports:14,cx:120,cy:110,k:1.6,seed:1592,own:{},side:{조선:"#4f7fd0",일본:"#d0533f",명:"#e0b13a",여진:"#7a8791"},dry:[0,0,219,219],
  land:[["영남대로","길",["동래성","작원관","청도","대구","선산","상주","조령관","충주","한성"],"일본군이 한성으로 올라온 길. 군량도 이 길로 올라와야 하지만 고을마다 의병이 끊었다"],["","뭍",14,[100,213],9,5],["","뭍",3,"울릉도",9,8],["성인봉","땅",9,["울릉도",-4,-1],3.2,3.2,"울릉도 한가운데 솟은 산"],["","땅",10,["울릉도",-4,-1],1.3,1.3],["","뭍",3,["대마 부중",1,1],7,8],["","땅",8,["히로시마",4,4],6,6],["","땅",8,"합천",7,8],["","땅",8,["진주성",0,0],9,6],["","땅",8,"강릉",6,15],["","땅",8,"구마모토",10,8],["","땅",8,"나고야성",10,7],["","뭍",3,["구마모토",0,-1],8,7],["","땅",8,"순천",10,7],["요택","땅",4,["요양",-11,5],7,12,"요하 하류 서쪽의 늪. 명과 조선의 사신도 이 진창길을 두려워했다"],["의주대로","길",["한성","개성","황주","평양성","안주","의주","봉황성","요양"],"선조가 피란하고 명군이 내려온 길"],["","길",["경주","영천","안동","죽령","충주"]],["","길",["김해","정암진","합천","거창","추풍령","청주","한성"]],["남해","뭍",14,["진주성",7,13],18,7.5,"이순신의 배가 일본의 군량길을 끊은 바다"],["거제도","뭍",3,"거제",5,4.5,"이순신이 첫 승리를 거둔 옥포가 이 섬에 있다"],["","땅",8,["거제",0,2],2.4,1.6],["진도","뭍",3,["벽파진",-3,4],5,4,"이 섬과 해남 사이가 울돌목이다"],["","땅",8,["벽파진",-3,5],2,1.6],["영남알프스","산",[["금정산",-4,-3],["금정산",-6,-9],["청도",7,2],["청도",7,-4]],"밀양과 울산 사이를 막아선 높은 산줄기. 큰길은 그 양옆으로만 난다"],["","길",["동래성","금정산","울산","경주"]],["전라도 길","길",["진주성","단성","팔량치","남원","전주","공주","한성"],"일본군이 끝내 다 차지하지 못한 곡창으로 가는 길"],["함경도 길","길",["한성","안변","함흥","길주","경성"],"가토 기요마사가 북으로 간 길"],["울돌목","땅",24,["명량",-1,3],4,2.6,"물살이 울며 돈다는 좁은 물목. 이순신이 열세 척으로 막은 곳"],["견내량","땅",24,["한산도",-1,-5],4,1.8,"거제도와 육지 사이의 좁고 거센 물길. 여기서 적을 넓은 바다로 끌어냈다"],["탄금대 앞들","땅",4,["충주",-6,-1],4,3,"강을 등진 무른 땅. 신립의 기병이 갇혔다"]]}];
BATTLES.push(
 {id:"liao238",town:["임황","경주","소리부","오주","평강","저가부"],skip:["의무려"],lanes:[[[99,147],[181,175]]],say:[["전소",59,143],["대방",200,200],["석구타",40,191],["광록도",106,199],["보리도",17,190],["남포",190,199],["웅도",152,206],["월타",18,205],["타산도",58,206],["왕가도",134,175],["장흥도",85,183],["장자도",118,210],["백사만",94,158],["대화도",164,182],["여순",84,209],["지주도",71,167],["장산도",115,188],["북대하",62,186],["필가산",90,138],["운무도",144,189],["유림포",39,208],["오도",86,153],["청양도",172,197],["대왕가도",128,197],["해양도",135,210],["신도",152,170],["살수구",181,175],["청양진",69,197],["대련만",99,210],["석다도",158,192],["덕도",168,210],["웅악항",99,147]],made:"liao238",late:{남포:5,창무:3},view:[0,0],names:"liao",cx:110,cy:110,k:1,seed:238,ports:14,name:"사마의의 요동 정벌",year:"238년 6월",base:"원작 24번 「요동정벌」의 무장과 해. 지도는 새로 만든다",note:"사마의의 사만 군사가 고죽과 갈석을 지나 대요수에 이른다. 공손연은 요대에 참호를 길게 파고 막는다. 요대를 치지 않고 북쪽으로 돌아 양평을 바로 찌르는 것이 역사의 길이다. 장마가 들면 물길로 군량선이 올라온다.",own:{},side:{"위":"#4f7fd0","공손연":"#9a63c9","고구려":"#b8413a"},flow:["우북평","임유","요대","양평"],routes:[["우북평","양평"],["현도","양평"],["환도성","양평"]],land:[
   ["요서의 바닷길","길",["우북평","고죽","임유","양락","도하","요대"],"사마의가 온 길. 산과 바다 사이가 좁다"],
   ["비켜 간 길","길",["도하","무려","험독","양평"],"요대를 남겨 두고 양평으로 곧장 간 길"],
   ["요택","땅",4,["요대",-9,-8],9,10,"대요수 아래쪽의 넓은 늪. 큰길을 벗어나면 발이 빠진다"],
   ["","땅",4,["험독",-9,2],8,8],
   ["","땅",4,["요대",-8,4],6,6],
   ["수산","땅",9,["양평",-7,6],3.5,2.5,"양평 서남쪽의 산. 위의 군대가 여기서 이기고 성을 둘러쌌다"],
   ["","길",["유성","양락"]],
   ["","길",["현도","양평","서안평"]],
   ["","길",["환도성","졸본","현도"]],
   ["","길",["평곽","신창","양평"]],
   ["양평 앞 진창","땅",4,["양평",-9,0],5,3.5,"비가 한 달을 내려 배가 요수에서 성 밑까지 들어왔다"],
   ["","땅",4,["양평",3,-6],6,2],
   ["북쪽 여울","길",["험독",["양평",-11,-10],["양평",-5,-7],"양평"],"사마의가 요대를 비켜 돌아간 여울 길"]]},
 {id:"liao246",town:["숙신","부령","행인","무차","함자","자몽","거취"],skip:["봉황산","태평초","북한산"],say:[["용천",67,147],["선천",77,151],["홍천",173,206],["장산도",26,170],["요구",15,100],["대초도",210,75],["신미도",79,141],["능라도",99,175],["강화도",134,200],["구월포",89,209],["석다도",75,176],["성진",198,128],["저도",184,180],["광록도",14,182],["초도",46,209],["통천섬",210,210],["마양도",210,157],["전진도",170,150],["녹도",40,160],["어대진",208,102],["운무도",48,182],["국섬",210,180],["장자도",20,204],["가도",64,157],["총석정",196,195],["초도항",63,196],["신포",191,145],["형제도",186,161],["몽금포",70,210],["차호",210,139],["해양도",30,191],["양도",208,116],["대화도",55,169],["남포",116,210],["필가산",9,126],["살수구",81,162],["여도",169,165],["국도",202,168],["소장산도",9,194],["웅도",48,194],["대왕가도",40,171]],made:"liao246",late:{영원:4,창도:4},view:[0,0],names:"liao",cx:110,cy:110,k:1,seed:246,ports:14,name:"관구검의 고구려 침공",year:"246년 8월",base:"원작에 없음. 새로 만든다",note:"관구검의 만 명이 현도에서 나온다. 동천왕은 보병과 기병 이만으로 비류수와 양맥에서 두 번 이겼지만 세 번째 싸움에서 크게 졌다. 환도성을 잃어도 끝이 아니다. 왕은 남옥저로 물러나 다시 일어섰다.",own:{},side:{"위":"#4f7fd0","고구려":"#b8413a","부여":"#7a8791","백제":"#3f9a5c"},flow:["현도","양맥","환도성","죽령","남옥저"],routes:[["현도","환도성"],["환도성","남옥저"],["낙랑","남옥저"]],choke:[["죽령","개마","남옥저",1.2]],land:[
   ["요택","땅",4,["요대",-2,-9],10,10,"대요수 아래쪽의 넓은 늪"],
   ["","땅",4,["요양",-8,-9],8,8],
   ["관구검의 길","길",["양평","현도","고구려현","졸본","환도성"],"현도에서 환도성까지"],
   ["양맥 골짜기","길",["현도","양맥","졸본"],"산 사이의 좁은 길. 큰 군대가 펼치지 못한다"],
   ["동천왕의 길","길",["환도성","국내성","죽령","남옥저"],"환도성을 잃은 왕이 물러난 길"],
   ["환도산","땅",19,["환도성",-7,-5],4,3,"성을 둘러싼 험한 산"],
   ["","땅",10,["환도성",-7,2],3,4],
   ["","길",["서안평","압록원","국내성"]],
   ["","길",["낙랑","서안평","양평"]],
   ["","길",["대방","낙랑","불내예","남옥저"]],
   ["","길",["부여","현도"]],
   ["환도산성 벼랑","땅",20,["환도성",6,0],1.5,5,"평지성을 잃어도 왕이 버티던 산성. 남쪽 문과 서쪽 산길로만 오른다"],
   ["","땅",20,["환도성",-6,-2],1.5,3],
   ["","땅",20,["환도성",-3,5],3,1.5],
   ["국내벌","땅",1,["국내성",-1,-1],9,3.5,"압록강가의 들. 고구려의 평지 도읍"],
   ["","길",["현도","양맥","졸본"]],
   ["","길",["환도성","국내성"]]]});
{const wz=BATTLES.find(b=>b.id==="wuzhang"),i=wz.land.findIndex(l=>l[0]==="가정 북쪽 산");
BATTLES.splice(BATTLES.indexOf(wz),0,{id:"qishan",say:[["양무",24,45],["포한",6,102],["백석",6,121],["감송",7,139],["조성",19,149],["면제",72,122]],town:["오지","음반","아양","유중","하지","신양","현친","망원","의거","방거","조려"],shift:{정군산:[115,193]},made:"qishan",late:{산단:9,견수:4,제가파:4},inner:["오영","장가천","단산","서길현"],han:1,names:"han",cx:110,cy:110,k:1,seed:228,ports:-1,name:"제갈량의 1차 북벌",year:"228년 1월",base:"원작 7번 「출사표」(227년 2월)의 무장",note:"제갈량은 미현을 친다고 소문내고 조운을 기곡에 세워 조진을 묶는다. 자신은 서쪽으로 크게 돌아 기산으로 나온다. 남안·천수·안정 세 군이 돌아선다. 농서태수 유초는 위에 남아 버티고, 둘레 고을은 어느 쪽이 이기는지 지켜본다. 장안에서 온 장합이 농산을 넘기 전에 가정을 막아야 농서까지 넘어온다. 가정이 뚫리면 세 군도 모두 떨어진다.",own:{},side:{"위":"#4f7fd0","촉":"#3f9a5c"},flow:["한중","기산","천수","가정"],routes:[["한중","기산"],["장안","가정"],["천수","가정"]],choke:[[["가정","가천정","오영"],"장안","천수",1.2],["양평관","기산","한중",1.2]],off:[["가정",7,-1,5],["가정",-4,0,5],["가정",-11,2,5],["가정",-18,4,5],["가정",14,0,5],["가정",20,1,5],["가정",10,11,7]],land:[["","강",[[78,197],[81,198],[84,198]]],["","길",[[80,193],[81,197],[80,202]]],
   ["가정 북쪽 산","땅",10,["가정",0,-10],13,5],
   ["","땅",10,["가정",-1,11],11,5],
   ["","땅",19,["가정",0,-9],8,2.4],
   ["","땅",19,["가정",-1,9],8,2.6],
   ["가정 길목","길",[["농관",-4,1],["가정",12,1],"가정",["가정",-12,3],"천수"],"관중에서 천수로 가는 길이 산 사이로 좁아지는 곳. 막으면 뒤가 산다"],
   ["","땅",8,["가정",5,-1],3,2.6],
   ["","길",["장안",["농관",4,1]]],
   ["가정 길목","길",[["농관",-4,1],["가정",12,1],"가정",["가정",-12,3],"천수"],"장합이 달려온 길. 산 사이로 좁아지는 가정을 막으면 뒤가 산다"],
   ["남산","땅",9,["가정",7,5],3.2,2.2,"마속이 올라간 산. 물길이 끊겨 무너졌다"],
   ["기산으로 도는 길","길",["한중","무도","서현","기산","천수"],"멀지만 평탄해 군량을 나르기 쉬운 길. 제갈량이 고른 길이다"],
   ["","길",["천수","남안"]],
   ["","길",["천수","상규","가정"]],
   ["","길",["안정",["농관",4,1]]],
   ["포사도","길",["포중","기곡","사곡관","사곡구"],"조운이 소문을 내며 나간 산길"],
   ["진창도","길",["무도","산관"],"산관을 지나 진창으로 나오는 산길"],
   ["자오곡","길",["성고","장안"],"위연이 정예 오천으로 열흘 안에 장안을 치자고 한 산길"],
   ["","길",["정군산","양평관","포중"]],
   ["강가 길","길",["기산","양평관"],"서한수를 따라 난 좁은 길. 가깝지만 산과 물 사이라 대군이 펼치지 못한다"],
   ["기산 앞들","땅",8,["기산",5,3],8,5,"기산 보루 아래의 낮은 언덕과 들"]]})}
BATTLES.push({id:"europe",say:[["민덴",109,63],["괴팅겐",108,70],["레판토",168,181],["할름스타드",131,24],["피사",108,158],["비에스테",151,169]],lanes:[["제노바항",[99,160],[100,172],"오스티아"]],eu:1,name:"유럽 삼국지(가상)",year:"가상",base:"원작 「군웅할거」의 무장. 역사 재현이 아닌 이벤트용 지도",view:[0,0],lines:"euline",gaz:["europe"],ports:27,seaDeep:5,lane:3,late:{헬싱보리:4,바리:4},exit:["클루지"],cap:56,off:[["소피아",4,2,4],["빈",-5,2,5],["빈",-2,6,4]],more:[{n:"리가",k:16,s:2,f:"공손도",t:"다우가바강 어귀의 한자동맹 항구 도시"},{n:"빌뉴스",k:16,s:2,f:"공손찬",t:"리투아니아 대공의 도읍. 폴란드와 한 왕을 섬겼다"},{n:"민스크",k:16,s:1,f:"",t:"베레지나강 서쪽의 교역 도시"},{n:"르비우",k:16,s:2,f:"",t:"할리치 공국의 도읍. 초원으로 나가는 길목"}],
  pin:1,town:["랭스","루앙","톨레도","디종","포즈난"],
  // 큰 성은 경위도 자리에 먼저 박고(파리는 센강 가), 17칸이 안 되는 이웃만 조금 옮긴다(사용자 2026-12-24 「파리가 좀 너무 멀어보이던데」)
  at:{파리:[62,95],낭트:[32,107],보르도:[41,133],디종:[80,109],리옹:[78,127],스트라스부르:[97,102],프랑크푸르트:[107,88],쾰른:[95,77],암스테르담:[82,59],브뤼셀:[76,77],베른:[98,120],밀라노:[104,137],베네치아:[129,136],피렌체:[118,153],로마:[123,176],나폴리:[139,187],팔레르모:[133,206],베를린:[133,65],하노버:[111,67],함부르크:[112,50],라이프치히:[126,82],뉘른베르크:[121,98],프라하:[139,92],빈:[147,108],부다페스트:[164,112],데브레첸:[181,110],클루지:[198,118],포즈난:[151,65],바르샤바:[171,66],크라쿠프:[163,88],그단스크:[157,46],리가:[180,28],빌뉴스:[191,46],민스크:[209,53],르비우:[184,88],마드리드:[23,172],사라고사:[40,163],발렌시아:[47,176],세비야:[19,205],런던:[54,67],브리스틀:[34,65],요크:[54,43],에든버러:[38,24],베오그라드:[166,132],사라예보:[149,145],소피아:[180,148],테살로니키:[174,166],아테네:[181,190],이스탄불:[198,159],스미르나:[195,180],앙카라:[211,171],톨레도:[27,190],리스본:[10,186]},keep:["파리","런던","베를린","로마","마드리드","빈","부다페스트","바르샤바","이스탄불","아테네","스미르나","앙카라","밀라노","베네치아","프라하","베오그라드","낭트","암스테르담","브뤼셀","베른","코펜하겐","스톡홀름","키이우","리스본","나폴리","소피아","쾰른","리옹","보르도","에든버러","더블린","사라예보","라이프치히","테살로니키","리가","빌뉴스","민스크","르비우"],cx:110,cy:110,k:1,seed:1492,own:{},
  side:{조조:"#4f7fd0",원소:"#e0b13a",유비:"#3f9a5c",손책:"#d0533f",유표:"#3aa6a6",원술:"#c77b3b",유장:"#7f9a3a",장로:"#e8e0c0",여포:"#8b2f2f",마등:"#b04a86",공손찬:"#9fb8d8",이각:"#7a8791",도겸:"#9a63c9",사섭:"#5f8f7a",공손도:"#5a5f9a"},
  note:"중원의 군웅이 유럽에 자리를 잡았다. 프랑스의 조조와 독일의 원소가 라인강에서 맞서고, 손책은 바다 건너 영국에서 대륙을 엿본다. 유장은 피레네 뒤의 이베리아, 장로는 알프스 산속, 마등은 헝가리 초원에서 시작한다.",
  routes:[["파리","베를린"],["파리","마드리드"],["밀라노","로마"],["부다페스트","이스탄불"]],
  land:[["라인강 길목","길",["파리","스트라스부르","프랑크푸르트","라이프치히","베를린"],"배 없이 라인강을 건너는 길. 조조와 원소가 맞부딪친다"],["","길",["파리","랭스","쾰른","하노버","베를린","포즈난","바르샤바"]],["","길",["파리","오를레앙","보르도","론세스바예스","사라고사","마드리드","세비야"]],["","길",["리옹","베른","빈","부다페스트","베오그라드","소피아","이스탄불"]],["","길",["밀라노","피렌체","로마","나폴리","바리"]],["플라미니아 가도","길",["로마",["로마",4,-13],["로마",13,-21]],"로마에서 아펜니노산맥을 넘어 동쪽 바다로 나가는 옛길. 산을 넘는 몇 안 되는 고개이다"],["","길",["뉘른베르크","브렌너","베네치아"]],["","길",["리옹","생베르나르","밀라노"]],["","길",["이스탄불","앙카라"]],["","길",["이스탄불","스미르나"]],["","길",["요크","런던","브리스틀"]],["","길",["베오그라드","테살로니키","아테네"]],["다우가바강","강",[["리가",-3,-3],["리가",6,2],["리가",14,6],["민스크",6,-12],["민스크",12,-10]],"리가에서 바다로 드는 큰 물"],["베레지나강","강",[["민스크",9,-6],["민스크",8,1],["민스크",9,9],["키이우",0,-16],["키이우",2,-5]],"1812년 겨울 나폴레옹의 군대가 얼음물을 건너다 무너진 강"],["프리퍄티 늪","땅",4,["민스크",-7,14],13,4.5,"폴란드와 초원 사이를 가르는 넓은 늪. 큰 군대는 이 늪의 남쪽과 북쪽으로만 다닌다"],["비아워비에자 숲","땅",5,["빌뉴스",-11,10],6,4,"큰 나무가 빽빽한 옛 숲"],["","뭍",8,["빈",-4,3],4.5,3.6],["","땅",8,["데브레첸",0,7],8,5],["","길",["바르샤바","빌뉴스","리가"]],["","길",["바르샤바","민스크"]],["","길",["크라쿠프","르비우","키이우"]]]});
BATTLES.push({id:"hannibal",dry:0,made:"hannibal",names:"hannibal",name:"한니발 전쟁",year:"기원전 218년 11월",base:"원작에 없음. 새로 만든다",view:[0,0],cx:110,cy:110,k:1,seed:218,dock:1,ports:51,own:{},
 off:[["루켄툼",-4,-5,6],["루켄툼",-13,-5,6]],
 lanes:[["오스티아","루나","사보","안티폴리스","타우로이스","아가테","로데","바르키노","데르토사","디아니움","루켄툼","섹시","카르테이아"],["오스티아","안티움","네아폴리스","파이스툼","메사나","히메라","드레파나"],["드레파나","우티카"],["드레파나","클루페아","타프수스"],["우티카","히포디아리투스","타브라카","루시카데","살다이","이코시움","카르텐나이","포르투스마그누스","루사디르","카르테이아"],["오스티아","아작키움"],["오스티아","투리스"],["타로스","마고항","에부수스","디아니움"],["마고항","바르키노"],["타로스","우티카"],["메사나","로크리","투리","메타폰툼","히드룬툼","브룬디시움","시폰툼","앙코나","세나갈리카","라벤나","아트리아"],["시폰툼","나로나"],["앙코나","이사","나로나"],["겔라","멜리타","클루페아"],["메사나","겔라","드레파나"],["사보","아작키움"]],
 choke:[["알프스고개","비엔나","타우리니",1.2],["페르투스","나르보","엠포리온",1.3],["파에술라이","보노니아","아레티움",1.2],["인테르키사","메타우루스","트라시메누스",1.4],["카우디움","카푸아","루케리아",1.2],["카스툴로고개","톨레툼","카스툴로",1.15]],
 side:{한니발:"#c83c32",포에니:"#e6823c",로마:"#5a50be",마살리아:"#5aaadc",시라쿠사이:"#3cb4aa",켈트:"#5aa046",베네티:"#9696dc",갈리아:"#96be5a",이베리아:"#be963c",시팍스:"#aa6e96",마실리:"#825a78"},land:[]});
BATTLES.push({id:"chuhan",dry:0,made:"chuhan",names:"chuhan",name:"초한지",year:"기원전 206년 8월",base:"원작에 없음. 새로 만든다",view:[0,0],cx:110,cy:110,k:1,seed:206,dock:1,ports:29,own:{},
 lanes:[["어복","이릉","파구","사이","하예","심양","환구","우저","오강정","단도","해릉"],["해릉","구현","낭야","황현"],["갈석","요안"],["구인","지현"]],
 late:{"작수":4},
 touch:[["소관","진원"],["소관","방거"]],
 choke:[["산관","남정","진창",1.2],["무관","완","함양",1.2],["함곡관","낙양","역양",1.2]],
 side:{유방:"#d2322d",장한:"#464650",사마흔:"#6e6e87",동예:"#8c87a0",신양:"#c8aa5a",정창:"#e6965a",왕릉:"#dc6e6e",위표:"#78aa46",사마앙:"#aac86e",장이:"#e682b4",진여:"#be5aaa",조헐:"#965096",장도:"#5aaadc",전영:"#3caa96",팽월:"#f0d246",항우:"#5046c8",영포:"#826ee6",오예:"#468cb4",공오:"#6478be"},land:[]});
BATTLES.push({id:"america",dry:0,made:"america",names:"america",name:"북아메리카 영걸집결",year:"251년 1월(가상)",base:"원작에 없음. 새로 만든다",view:[0,0],cx:110,cy:110,k:1,seed:1492,dock:1,ports:56,own:{},
 lanes:[["세인트존","케이프코드"],["케이프코드","뉴헤이븐","애틀랜틱시티","노퍽","윌밍턴","서배너","오거스틴","나소","키웨스트","탬파","펜서콜라","모빌","빌럭시","갤버스턴","코퍼스","탐피코","베라크루스","캄페체","코수멜","벨리즈"],["코수멜","포트로열","산티아고","포르토프랭스","산토도밍고"],["키웨스트","마탄사스"],["아카풀코","만사니요","마사틀란","라파스","샌디에이고","샌타바버라","멘도시노","유레카","애스토리아","빅토리아","밴쿠버"],["과이마스","라파스"],["덜루스","수세인트마리"],["밀워키","머스키건","매키낙"],["클리블랜드","버펄로"],["킹스턴","오스위고"],["카이로","빅스버그","내치즈"]],
 choke:[],
 side:{조조:"#465ac8",이세민:"#e6be3c",사마의:"#6e5a96",송강:"#3c9682",원소:"#dcaa5a",유방:"#d23c32",항우:"#5a3caa",원술:"#e6823c",손권:"#be3c50",여포:"#e65a96",유비:"#50aa50",칭기즈칸:"#78bee6",동탁:"#505050",주원장:"#fa7828",공손연:"#9696dc",영정:"#282832"},land:[]});
if(typeof module!=="undefined"){const D=require("./battle_fields.js"),G=require("./battle_terrain.js");for(const B of BATTLES){if(D[B.id])B.field=D[B.id];if(G[B.id])B.land=[...B.land||[],...G[B.id]]}}
BATTLES.push({id:"imjin2",dry:0,shut:["명량","벽파진"],exit:["한성","제물포","연안","철산","사누키"],inner:["안동","죽령","영월","대관령","예안","청송","경주","황초령"],touch:[["장문포","옥포"]],made:"im2",name:"임진왜란(남해)",year:"1592년 6월",base:"원작에 없음. 새로 만든다",view:[0,0],cx:110,cy:110,k:1,seed:1593,dock:1,own:{},tribe:{상주:20},off:[["원산",-2,-2,3],["사천",-1,-3,2]],late:{연안:4,풍덕:9,안덕원:8,금구:9,단바:13,심양위:9,수광:4,팔공산:4,곡성:4,안골포:4,화순:4,삼례:9,가덕도:5,칠천도:4,한산도:5,쓰쓰:3,개천:12,철산:4,평택:3,부산진:13,무안:9,선교:4,회령포:4,당진:6,신천:6,평양성:6,강계:6,영동:6,남양:6,고창:6,내주:6,"대마 부중":6,울릉도:6,송악산:6,석보:6,고모다:6,춘천:6,부여:6,봉황성:6,호계:6},side:{조선:"#4f7fd0",의병:"#6cc04a",일본:"#d0533f",명:"#e0b13a",여진:"#7a8791",도쿠가와:"#9a63c9",대마:"#c77b3b"},land:[]});
BATTLES.push({id:"samguk",town:["청하","연주","소패","운중","실위","숙신"],say:[["정선",173,143]],dry:0,late:{하슬라:4},touch:[["간성","비열홀"],["간성","덕원포"]],exit:["고량부"],choke:[["대야성","완산","대가야",1.3],["팔량치","완산","대가야",1.3],["추풍령","웅진","사벌",1.3],["계립령","국원","사벌",1.3],["죽령","국원","고타",1.15],["대관령","국원","하슬라"],["설한령","국내성","개마"],["마천령","요동성","박작성",1.2],["대현관","광고","낭야",1.3],[["거용관","노룡새","임유관"],"평성","계"],[["관마장","망파령"],"졸본","국내성",1.4]],made:"sg",name:"삼국과 가야",year:"391년(광개토왕 즉위)",base:"원작에 없음. 새로 만든다",view:[0,0],cx:110,cy:110,k:1,seed:391,dock:1,own:{},side:{고구려:"#b8413a",백제:"#3f9a5c",신라:"#e0b13a",대가야:"#9a63c9",금관가야:"#c58be0",탐라:"#5fc0b8",마한:"#7f9a3a",동부여:"#c77b3b",말갈:"#8b5a2f",후연:"#7a8791",북위:"#4f7fd0",적위:"#d98ab0",동진:"#3aa6a6"},land:[]});
BATTLES.push({id:"goguryeo",town:["위군","상당","북해","수춘","여강","단양"],dry:0,made:"goguryeo",names:"goguryeo",name:"고구려의 중원 정복",year:"617년 7월(가상)",base:"원작에 없음. 새로 만든다",view:[0,0],cx:110,cy:110,k:1,seed:617,dock:1,ports:35,exit:["기벌포"],own:{},tribe:{돌궐:46,거란:47,속말:48},lanes:[["봉래","도리진"],["도리진","박작구","패수진","장구진","당항진","기벌포","죽막동","회진"],["봉래","장구진"],["회진","산지포"],["봉래","발해구","갈석","망해진","요하구"],["봉래","낭야대"]],flow:undefined,
 choke:[["임유관","북평","유성",1.25],["마천령","요동성","오골성",1.2],["호뢰관","형양","낙양",1.3],["동관","홍농","장안",1.2],["죽령","국원","금성",1.15],["팔량치","완산","대야성",1.2]],side:{고구려:"#b8413a",백제:"#3f9a5c",신라:"#e0b13a",수:"#9a63c9",동도:"#c58be0",서도:"#7a6fa8",당:"#d6783c",위:"#4f7fd0",하:"#3aa6a6",탁군:"#7a8791",고개도:"#a06e46",유무주:"#7f9a3a",서원랑:"#cd6e96",두복위:"#5abe8c",주찬:"#8c3c5a"},land:[]});
if(typeof module!=="undefined")module.exports={LANDS:[...new Set(BATTLES.filter(b=>b.made).map(b=>b.made))],fwd,inv,lens,detour,wings,PASS,LAW,lawOn,lawCheck,pickBattle,pockets,outside,S,N,NB,crop,enlarge,settle,checks,BATTLES,OPEN,WALK,WATER,hexDist};
