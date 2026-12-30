// 땅 나누기를 원작의 모양으로 다듬는다(mapfix1230, 사용자 2026-12-30 「대량이랑 하읍 이어진거봐라 지역인접선이 이렇게 난잡하면 안된다니까.. 수양이나 홍구가 저 타일을 점유하면 깔끔하게 정리되잖아」,
// 「이렇게 영역타일을 크게잡으면 점령률을 늘릴수가 없어.. 차라리 이동불가 험산을 하던지」). 원작의 값은 shape_check.js의 LAW에 있다.
//   tidy  trimLinks 다음, pave 앞. ① 350칸이나 먼 칸 40을 넘는 뭍 지역: 테두리의 먼 땅은 주인 없는 험산(강은 급류)으로 덮고, 안쪽은 이웃에게 나눠 준다
//         ② 남의 땅을 30 % 넘게 지나는 이웃 선: 두 지역이 맞닿은 칸을 가운데에 있는 셋째 거점에 준다
//   yard  pave 다음, battle_block.gaps 앞. 성 둘레 12칸을 가도(산이던 칸은 산길)로 한다. 원작은 성 51곳이 모두 그렇다
// 고칠 때마다 영역·이웃·소속을 다시 계산하고, 갇히는 자리·배치 규칙·끊긴 땅이 하나라도 늘면 되돌린다(trimLinks와 같은 조건)
const a=require('./algo.js'),{N,S,NB,hexDist,OPEN,outside}=a,CITY=16,GATE=17,PORT=18,BIG=350,FAR=40,THROUGH=.30;
const at=h=>{const x=h%S,y=h/S|0;return[x*.866,y+(x&1?0:.5)]},near=h=>[0,1,2,3,4,5].map(j=>NB[h*6+j]).filter(n=>n>=0);
const cell=(u,v)=>{const x=Math.round(u/.866);let best=-1,bd=9;for(const X of[x-1,x,x+1]){if(X<0||X>=S)continue;const y=Math.round(v-(X&1?0:.5));if(y<0||y>=S)continue;const d=(X*.866-u)**2+(y+(X&1?0:.5)-v)**2;if(d<bd){bd=d;best=y*S+X}}return best};
function line(p,q){const[x0,y0]=at(p),[x1,y1]=at(q),k=Math.max(2,Math.floor(Math.hypot(x0-x1,y0-y1)*2)),L=[];for(let s=0;s<=k;s++)L.push(cell(x0+(x1-x0)*s/k,y0+(y1-y0)*s/k));return L}
const through=(A,L,i,j)=>L.reduce((n,h)=>n+(h>=0&&A[h]>=0&&A[h]!==i&&A[h]!==j),0)/L.length;
function sizes(R){const n=R.places.length,size=new Int32Array(n),far=new Int32Array(n);for(let h=0;h<N;h++){const i=R.A[h];if(i>=0){size[i]++;far[i]=Math.max(far[i],hexDist(h,R.places[i].c))}}return{size,far}}
const tribal=p=>p.b>46&&p.b<52;
function tidy(R,B,opt,F){const{settle,lawBase,lawCheck,homes,checks,comps,landParts,border,pockets,nearSet}=F,{places}=R,left=R.left,n=places.length,say={cut:[],share:[],link:[0,0],moved:0,stay:[]};
  const PV=require('./battle_provinces.js'),torn=R=>PV.apart(B.id,R)+PV.split(B.id,R),tribe=i=>tribal(places[i])||!!places.tribe&&places.tribe.has(places[i].n);
  const copy=T=>{const Z=Uint8Array.from(T);for(const k of['wall','laid','holed','ridge'])if(T[k]!==undefined)Z[k]=k==='wall'?Uint8Array.from(T[k]):T[k];return Z},again=(T,A)=>{const Q=lawBase(T,places,settle(T,places,{...opt,law:1,A}));homes(Q);Q.left=left;return Q};
  const trapped=R=>{R.edge=border(R);return pockets(R).length},parts=T=>comps(h=>OPEN(T[h])).list.length,seat=new Set();for(const p of places)for(const h of nearSet(p.c,p.k===CITY?3:p.k===GATE?4:2))seat.add(h);
  const crowd=R=>{const n=new Map();places.forEach((p,i)=>{if(p.k===15)n.set(R.base[i],(n.get(R.base[i])||0)+1)});return[...n.values()].reduce((k,v)=>k+Math.max(0,v-8),0)};   // 한 성의 마을은 여덟까지(spread_check.js)
  // 두 성 사이에 거점이 하나뿐인 성. 원작은 51곳 가운데 12곳(24 %)이다. 선만 보고 다듬으면 가운데 거점이 두 성에 모두 붙어서 성끼리 가까워진다(1차 북벌 2 → 32곳). 원작의 비율이나 처음 수를 넘기지 않는다
  const cities=places.map((p,i)=>i).filter(i=>places[i].k===CITY),close=R=>cities.filter(i=>R.adj[i].some(j=>R.adj[j].some(m=>m!==i&&places[m].k===CITY))).length;let most=Math.max(close(R),Math.floor(cities.length*.24));
  const state=R=>({close:Math.max(0,close(R)-most),trap:trapped(R),bad:lawCheck(R).bad.length,part:parts(R.T),dry:landParts(R.T),isle:checks(R).islands,torn:torn(R),crowd:crowd(R),lone:R.adj.filter((x,i)=>x.length<2&&!R.edge[i]).length});
  let was=state(R);const worse=Q=>{const s=state(Q);return Object.keys(was).some(k=>s[k]>was[k])};
  const take=(T,A)=>{const Q=again(T,A);if(worse(Q))return false;R=Q;return true};
  const named=new Set();for(const l of R.T.laid||[])if(l.n&&(l.op==='땅'||l.op==='벼랑'||l.op==='골'))for(const h of l.cells)named.add(h);
  // 1) 큰 지역
  const isBig=(z,i)=>places[i].k!==PORT&&!tribe(i)&&(z.size[i]>BIG||z.far[i]>FAR);
  const cover=(i,r)=>{   // 거점에서 r칸 넘게 먼 칸. 이웃 거점으로 가는 길목은 두 칸 폭으로 남긴다
    const{T,A}=R,c=places[i].c,ok=h=>OPEN(T[h])&&(A[h]===i||R.adj[i].includes(A[h])),prev=new Map([[c,-1]]),q=[c],keep=new Set();for(const h of q)for(const m of near(h))if(!prev.has(m)&&ok(m)){prev.set(m,h);q.push(m)}
    for(const j of R.adj[i])for(let h=places[j].c;h>=0&&prev.has(h);h=prev.get(h))if(A[h]===i)for(const m of nearSet(h,2))keep.add(m);
    const Z=copy(T),Y=Int32Array.from(A);for(let h=0;h<N;h++)if(A[h]===i&&hexDist(h,c)>r&&!keep.has(h)&&!seat.has(h)&&!named.has(h)){Y[h]=-1;Z[h]=T[h]===12||T[h]===13?21:19}
    const on=new Set([c]),w=[c];for(const h of w)for(const m of near(h))if(Y[m]===i&&!on.has(m)){on.add(m);w.push(m)}for(let h=0;h<N;h++)if(Y[h]===i&&!on.has(h)&&!seat.has(h)){Y[h]=-1;Z[h]=T[h]===12||T[h]===13?21:19}
    return[Z,Y,on.size]};
  const share=(i,z)=>{   // 먼 칸부터 맞닿은 이웃 가운데 가장 가까운 거점에 준다. 받는 쪽도 큰 지역이 되지 않게 한다
    const Y=Int32Array.from(R.A),size=Int32Array.from(z.size),c=places[i].c;for(let turn=0;turn<60&&(size[i]>BIG-20);turn++){const L=[];for(let h=0;h<N;h++)if(Y[h]===i&&!seat.has(h)&&hexDist(h,c)>7){let to=-1,bd=1e9;for(const m of near(h)){const j=Y[m];if(j<0||j===i||places[j].k===PORT||places[j].k===GATE||tribe(j)||size[j]>=BIG-30)continue;const d=hexDist(h,places[j].c);if(d<bd){bd=d;to=j}}if(to>=0)L.push([bd-hexDist(h,c),h,to])}
      if(!L.length)break;L.sort((x,y)=>x[0]-y[0]);for(const[,h,to]of L.slice(0,Math.max(6,L.length>>2)))if(size[to]<BIG-30){Y[h]=to;size[i]--;size[to]++}}return[Y,size[i]]};
  for(let pass=0;pass<3;pass++){const z=sizes(R),O=outside(R.A),L=places.map((_,i)=>i).filter(i=>isBig(z,i)).sort((x,y)=>z.size[y]-z.size[x]);if(!L.length)break;let any=0;
    for(const i of L){const z=sizes(R);if(!isBig(z,i))continue;const was=z.size[i];let done=false;
      const covering=()=>{for(const r of[30,26,23,20,18,16,14,12,10]){const[Z,Y,left]=cover(i,r);if(left>BIG-10&&r>10)continue;if(left<was&&take(Z,Y)){say.cut.push([places[i].n,was,left]);return true}}return false},sharing=()=>{const[Y,left]=share(i,z);if(left<was&&take(copy(R.T),Y)){say.share.push([places[i].n,was,left]);return true}return false};
      done=O.has(i)?covering()||sharing():sharing()||covering();if(done)any++}
    if(!any)break}
  // 2) 남의 땅을 지나는 이웃 선
  const skip=new Set(),lines=new Map(),key=(i,j)=>Math.min(i,j)*4096+Math.max(i,j),path=(i,j)=>{const k=key(i,j);if(!lines.has(k))lines.set(k,line(places[Math.min(i,j)].c,places[Math.max(i,j)].c));return lines.get(k)};
  let limit=THROUGH;const bad=R=>{const L=[];R.adj.forEach((x,i)=>{for(const j of x)if(j>i&&places[i].k!==PORT&&places[j].k!==PORT){const v=through(R.A,path(i,j),i,j);if(v>limit)L.push([v,i,j])}});return L.sort((x,y)=>y[0]-x[0]||x[1]-y[1])};
  const pinned=(i,j)=>[i,j].some(x=>places[x].k===GATE||tribe(x)||(B.field||{})[places[x].n])||!!places.touch&&places.touch.has(places[i].n+'|'+places[j].n);
  const part=(Y,i,j)=>{   // 맞닿은 칸을 셋째 거점에. 되면 옮긴 칸의 수, 안 되면 0
    const C=[];for(let h=0;h<N;h++)if((Y[h]===i||Y[h]===j)&&near(h).some(m=>Y[m]===(Y[h]===i?j:i)))C.push(h);C.sort((x,y)=>hexDist(y,places[Y[y]].c)-hexDist(x,places[Y[x]].c));let k=0;
    for(let turn=0;turn<3;turn++)for(const h of C){const me=Y[h];if(me!==i&&me!==j||seat.has(h)||!near(h).some(m=>Y[m]===(me===i?j:i)))continue;let to=-1,bd=1e9;for(const m of near(h)){const t=Y[m];if(t<0||t===i||t===j||places[t].k===GATE||tribe(t)||(places[t].k===PORT)!==(R.T[h]===14||R.T[h]===24))continue;const d=hexDist(h,places[t].c);if(d<bd){bd=d;to=t}}if(to>=0){Y[h]=to;k++}}
    return C.some(h=>Y[h]===i&&near(h).some(m=>Y[m]===j)||Y[h]===j&&near(h).some(m=>Y[m]===i))?0:k};
  say.link[0]=bad(R).length;
  // 원작의 가장 심한 선은 50 %다. 그보다 심한 선은 성끼리 가까워지더라도 지운다
  // 그래도 남은 선이 4 %를 넘는 전장은 40 %, 35 %를 넘는 선까지 차례로 지운다(shape_check.js의 links)
  const share3=()=>{const k=limit;limit=THROUGH;const n=bad(R).length;limit=k;let all=0;R.adj.forEach((x,i)=>{for(const j of x)if(j>i&&places[i].k!==PORT&&places[j].k!==PORT)all++});return n/all>.04};
  for(const last of[0,.5,.4,.35]){if(last){if(last<.5&&!share3())break;limit=last;most=cities.length;skip.clear()}
  for(let pass=0;pass<14;pass++){const L=bad(R).filter(([,i,j])=>!skip.has(key(i,j))&&!pinned(i,j));if(!L.length)break;const busy=new Set(),pick=[];for(const[,i,j]of L)if(!busy.has(i)&&!busy.has(j)){pick.push([i,j]);for(const x of[i,j])busy.add(x)}
    const go=K=>{const Y=Int32Array.from(R.A),done=[];let k=0;for(const[i,j]of K){const Z=Int32Array.from(Y),m=part(Z,i,j);if(m){Y.set(Z);k+=m;done.push([i,j])}else skip.add(key(i,j))}if(!done.length)return;const before=bad(R).length,old=R;if(take(copy(R.T),Y)){if(bad(R).length<before){say.moved+=k;return}R=old}
      if(done.length===1){skip.add(key(...done[0]));return}const m=done.length>>1;go(done.slice(0,m));go(done.slice(m))};go(pick)}}
  limit=THROUGH;
  const rest=bad(R);say.link[1]=rest.length;say.stay=rest.map(([v,i,j])=>`${places[i].n}-${places[j].n} ${Math.round(v*100)}%`);R.edge=border(R);R.tidy=say;return R}
// 성 둘레 12칸은 모두 가도이거나 모두 산길이다. 원작의 성 51곳에 섞인 곳은 하나도 없다(가도 37곳, 산길 14곳). 물·거점·못 가는 칸과 관문의 산줄기는 그대로 둔다
// 그다음 산길과 가도를 한 줄로 다듬는다(원작: 성 둘레 밖 산길의 90 %, 가도의 87 %가 앞뒤 두 칸과만 이어진다): 빼도 앞뒤가 이어지는 군더더기 칸은 둘레의 땅으로, 옆에 산이 없는 산길은 가도로(원작 산길 494칸 가운데 480칸의 옆에 산이 있다)
const AROUND=[0,1,2,3,4,5];   // NB는 둘레를 도는 차례다
{const h=110*S+110,r=AROUND.map(j=>NB[h*6+j]);if(!r.every((m,i)=>near(m).includes(r[(i+1)%6])))throw Error('NB의 도는 차례가 다름')}
// 원작의 성 51곳은 둘레 12칸에 물이 하나도 없다. 강이 스치기만 하는 칸은 메운다: 물도 땅도 끊거나 새로 잇지 않는 칸(둘레를 돌 때 물 한 토막, 걷는 땅 한 토막)만 고르고, 이웃이 하나라도 달라지면 되돌린다. 그래서 강 건너는 곳과 뱃길은 그대로다
function dryYard(R,opt,F){const{places}=R,WET=t=>t>=12&&t<=14||t===21||t===24||t===18,GROUND=t=>t>=1&&t<=11||t>=15&&t<=17,cities=places.map((p,i)=>i).filter(i=>places[i].k===CITY),named=new Set((R.T.laid||[]).filter(l=>l.n).flatMap(l=>l.cells));   // 이름도 관문의 산줄기도 아닌 험산(19)도 같은 조건으로 메운다. 절벽(20)은 산성의 뜻이라 둔다
  const links=(T,A)=>F.settle(T,places,{...opt,law:1,A}).adj.map(L=>[...L].sort((x,y)=>x-y).join()).join('|'),copy=T=>{const Z=Uint8Array.from(T);for(const k of['wall','laid','holed','ridge'])if(T[k]!==undefined)Z[k]=T[k];return Z};
  const fill=(T,A,L)=>{let n=0;for(const i of L){const c=places[i].c,s=new Set([c,...near(c)]),two=[...new Set([...s].flatMap(near))].filter(h=>!s.has(h));for(let any=1;any;){any=0;for(const h of two){const rock=T[h]===19&&!named.has(h);if(!(rock||T[h]>=12&&T[h]<=14||T[h]===21||T[h]===24)||T.wall&&T.wall[h])continue;const r=AROUND.map(j=>NB[h*6+j]);if(r.some(m=>m<0||T[m]===18||T[m]===0))continue;
        const arcs=f=>r.filter((m,j)=>f(T[m])&&!f(T[r[(j+5)%6]])).length;if(arcs(WET)>(rock?0:1)||arcs(GROUND)!==1)continue;T[h]=1;if(A[h]<0||places[A[h]].k===PORT)A[h]=i;n++;any++}}}return n};
  const was=links(R.T,R.A),go=L=>{const T=copy(R.T),A=Int32Array.from(R.A),n=fill(T,A,L);if(!n)return 0;if(links(T,A)===was){R.T.set(T);R.A.set(A);return n}if(L.length===1)return 0;const m=L.length>>1;return go(L.slice(0,m))+go(L.slice(m))};
  return go(cities)}
function yard(R,opt,F){const dry=dryYard(R,opt,F);const{T,A,places}=R,HILL=t=>t===6||t>=8&&t<=10||t===19||t===20,ROAD=t=>t===2||t===11||t>=15&&t<=17,lock=new Uint8Array(N);let n=0,thin=0,flat=0,stub=0,slim=0;
  for(const p of places){lock[p.c]=1;if(p.k!==CITY)continue;const s=new Set([p.c,...near(p.c)]),L=[...new Set([...s].flatMap(near))].filter(h=>!s.has(h)),on=L.filter(h=>A[h]>=0&&T[h]>=1&&T[h]<=11&&!(T.wall&&T.wall[h])),t=L.filter(h=>HILL(T[h])||T[h]===11).length*2>L.length?11:2;for(const h of on){if(T[h]!==t){T[h]=t;n++}lock[h]=1}}
  for(const k of[11,2])for(let turn=0;turn<6;turn++){let any=0;for(let h=0;h<N;h++){if(T[h]!==k||lock[h]||T.wall&&T.wall[h])continue;const r=AROUND.map(j=>NB[h*6+j]),on=r.map(m=>m>=0&&ROAD(T[m])),near6=on.filter(Boolean).length;let arcs=0;for(let j=0;j<6;j++)if(on[j]&&!on[(j+5)%6])arcs++;
      if(arcs===1&&near6>=2&&!r.some(m=>m>=0&&T[m]===18)){const L=r.filter(m=>m>=0&&T[m]>=1&&T[m]<=10&&T[m]!==2).map(m=>T[m]).sort((x,y)=>x-y);T[h]=!L.length?1:k===2?L[0]:L[L.length>>1];if(k===2)slim++;else thin++;any++}}if(!any)break}
  // 산속에서 끊기는 부스러기: 끝에서부터 지워지는 칸이 두 칸 이하인 것만 산으로. 긴 토막은 둔다(원작에도 산속에서 끝나는 산길이 12곳 있다. 다 지웠더니 한니발의 고갯길 하나가 통째로 사라졌다)
  {const Z=Uint8Array.from(T),gone=new Map();for(let any=1;any;){any=0;for(let h=0;h<N;h++){if(Z[h]!==11||lock[h])continue;const r=near(h),k=r.filter(m=>ROAD(Z[m])).length;if(k>1||r.length<6||r.some(m=>!ROAD(Z[m])&&!HILL(Z[m])))continue;const L=r.filter(m=>Z[m]===6||Z[m]>=8&&Z[m]<=10).map(m=>Z[m]).sort((x,y)=>x-y);if(!L.length)continue;Z[h]=L[L.length>>1];gone.set(h,Z[h]);any++}}
    const seen=new Set();for(const h of gone.keys())if(!seen.has(h)){const q=[h];seen.add(h);for(const x of q)for(const m of near(x))if(gone.has(m)&&!seen.has(m)){seen.add(m);q.push(m)}if(q.length<=2)for(const x of q){T[x]=gone.get(x);stub++}}}
  for(let h=0;h<N;h++)if(T[h]===11&&!lock[h]&&!near(h).some(m=>HILL(T[m]))){T[h]=2;flat++}
  R.yard=n;R.thin=[thin,stub,flat,slim,dry];return n}
module.exports={tidy,yard,line,through,sizes,BIG,FAR,THROUGH};
