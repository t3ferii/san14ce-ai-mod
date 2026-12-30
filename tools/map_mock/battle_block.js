// 토성·석벽(평지·가도·모래)과 철쇄(대하)를 이어 지어 성을 둘레와 완전히 끊을 수 있는지 잰다(preset1227-3, 사용자 2026-12-27
// 「토성과 철쇄로 모든 진군로가 막힐정도로 건설한도를 풀면안됌 … 여러개일때 1개로 좁힌다던지 이쪽으로 적을 유도한다던지 이런 기능정도로만」).
// 시설 칸은 이동불가가 되고 컴퓨터의 군세는 스스로 부수지 않는다. 지역마다 지을 수 있는 수가 상한이고, 이웃 지역의 상한을 합쳐 쓸 수 있다.
//   seal(S,T) = 성 S에서 성 T로 가는 모든 길을 상한 안에서 끊는 칸들, 없으면 null. 가장 적은 칸의 끊기(최소 절단)를 구하고, 상한을 넘는 지역은 값을 올려 몇 번 더 찾는다
const N=48400,S=220,a=require('./algo.js'),{NB,OPEN,hexDist}=a,CUT=t=>t>=1&&t<=3||t===14,INF=1e6;
function graph(T,A,cap,center){const fixed=new Uint8Array(N);for(const c of center){fixed[c]=1;for(let j=0;j<6;j++)if(T[NB[c*6+j]]===T[c]&&T[c]>=15)fixed[NB[c*6+j]]=1}
  const pass=Uint8Array.from(T,t=>OPEN(t)?1:0),cut=Uint8Array.from(T,(t,h)=>CUT(t)&&!fixed[h]&&A[h]>=0&&cap[A[h]]>0?1:0);return{T,A,cap,pass,cut}}
function flow(G,src,dst,w,most){   // 칸을 둘로 나눈 최소 절단: 상태 h = 들어옴, h+N = 나감
  const{pass,cut}=G,use=new Int32Array(N),ex=new Int32Array(N*6),end=new Uint8Array(N);for(const h of dst)end[h]=1;const q=new Int32Array(N*2),pv=new Int32Array(N*2);let total=0;
  for(;;){pv.fill(-2);let n=0,hit=-1;for(const h of src){pv[h+N]=-1;q[n++]=h+N}
    for(let i=0;i<n&&hit<0;i++){const s=q[i],h=s%N;if(s>=N){for(let j=0;j<6;j++){const m=NB[h*6+j];if(m<0||!pass[m]||pv[m]!==-2)continue;pv[m]=s;q[n++]=m;if(end[m]){hit=m;break}}if(hit<0&&use[h]>0&&pv[h]===-2){pv[h]=s;q[n++]=h}}
      else{if(use[h]<(cut[h]?w[A(G,h)]:INF)&&pv[h+N]===-2){pv[h+N]=s;q[n++]=h+N}for(let j=0;j<6;j++){const m=NB[h*6+j];if(m>=0&&ex[m*6+(j+3)%6]>0&&pv[m+N]===-2){pv[m+N]=s;q[n++]=m+N}}}}
    if(hit<0){const C=[];for(let h=0;h<N;h++)if(cut[h]&&pv[h]!==-2&&pv[h+N]===-2)C.push(h);return C}
    let f=INF;for(let s=hit;pv[s]!==-1;s=pv[s]){const p=pv[s],h=s%N,g=p%N;if(h===g){if(s>=N&&cut[h])f=Math.min(f,w[A(G,h)]-use[h]);else if(s<N)f=Math.min(f,use[h])}else if(s>=N){f=Math.min(f,ex[h*6+dir(h,g)])}}
    if(f>=INF)return null;
    for(let s=hit;pv[s]!==-1;s=pv[s]){const p=pv[s],h=s%N,g=p%N;if(h===g)use[h]+=s>=N?f:-f;else if(s<N)ex[g*6+dir(g,h)]+=f;else ex[h*6+dir(h,g)]-=f}
    total+=f;if(total>most)return null}}
const A=(G,h)=>G.A[h],dir=(g,h)=>{for(let j=0;j<6;j++)if(NB[g*6+j]===h)return j;return 0};
// NB의 방향 j의 반대가 (j+3)%6이 아니면 여기서 멈춘다
for(let j=0;j<6;j++){const h=110*S+110,m=NB[h*6+j];if(NB[m*6+(j+3)%6]!==h)throw Error('NB의 반대 방향이 다름')}
function seal(G,src,dst,tries=5){const w=G.cap.map(()=>4);let best=null;for(let k=0;k<tries;k++){const C=flow(G,src,dst,w,4*160);if(!C)return best;const n=new Map();for(const h of C)n.set(G.A[h],(n.get(G.A[h])||0)+1);const over=[...n].filter(([r,v])=>v>G.cap[r]);if(!over.length)return C;for(const[r,v]of over)w[r]=Math.min(4000,Math.ceil(w[r]*Math.min(4,1+v/G.cap[r])))}return best}
// 모든 묶음(세력마다, 성마다)을 재고, 완전히 막히는 곳이 없어질 때까지 상한을 낮춘다. groups = [[이름,[성 번호…]]]. 낮출 지역 = 막는 칸이 가장 많은 지역
function limit(R,T,cap,groups,low=()=>0){const c=R.places.map(p=>p.c),cities=R.places.map((p,i)=>i).filter(i=>R.places[i].k===16),said=[];
  for(const[name,own]of groups){const mine=new Set(own),S0=own.map(i=>c[i]),D=cities.filter(i=>!mine.has(i)).map(i=>c[i]);let first=null,k=0;for(;k<200;k++){const C=seal(graph(T,R.A,cap,c),S0,D);if(!C)break;first=first||C;const n=new Map();for(const h of C)n.set(R.A[h],(n.get(R.A[h])||0)+1);
      const L=[...n].filter(([r])=>cap[r]>low(r)).sort((x,y)=>y[1]-x[1]||cap[y[0]]-cap[x[0]]);if(!L.length){said.push([name,first,false]);break}const[r,v]=L[0];cap[r]=Math.max(low(r),v-1)}
    if(first&&(!said.length||said[said.length-1][0]!==name))said.push([name,first,true])}
  return said}
// 상한을 낮추기 전에, 적은 칸으로 막히는 성에 새 길을 낸다(preset1227-9, 사용자 「건설 상한 줄이기 전에 절벽같은곳을 이동가능하게 바꿔서 플레이어가 철쇄2개로 절벽처럼 이동불가칸 만들게 유도할수도 있어」).
// 막는 칸의 안쪽과 바깥쪽 사이가 절벽·험산·급류 세 칸 안으로 얇은 자리를 두 칸 폭으로 연다. 물가면 대하(철쇄 둘), 뭍이면 모래(토성 둘). 이웃 표가 바뀌지 않게 이미 이웃인 두 지역(또는 한 지역) 사이만 연다.
// 관문의 산줄기(T.wall)와 이웃을 줄이려고 놓은 산줄기(T.ridge), B.shut에 적은 거점의 둘레 14칸은 열지 않는다
function gaps(R,B){if(B.gaps===0)return[];const{T,A,places,adj}=R,c=places.map(p=>p.c),near=(h,r)=>{const L=[h],s=new Set(L),d=[0];for(let i=0;i<L.length;i++)if(d[i]<r)for(let j=0;j<6;j++){const n=NB[L[i]*6+j];if(n>=0&&!s.has(n)){s.add(n);L.push(n);d.push(d[i]+1)}}return L};
  const hold=new Uint8Array(N);places.forEach(p=>near(p.c,p.k===16||p.k===17?3:1).forEach(h=>hold[h]=1));for(const n of B.shut||[]){const p=places.find(p=>p.n===n);if(!p)throw Error('shut에 적은 거점이 없음 '+n);near(p.c,14).forEach(h=>hold[h]=1)}for(const p of places)if(p.k===17)near(p.c,9).forEach(h=>hold[h]=1);
  const closed=h=>T[h]>=19&&T[h]<=23&&!hold[h]&&!(T.wall&&T.wall[h])&&!(T.ridge&&T.ridge.has(h))&&Math.min(h%S,S-1-h%S,h/S|0,S-1-(h/S|0))>=5,made=[];let miss=0;const cities=places.map((p,i)=>i).filter(i=>places[i].k===16);
  const flat=places.map(()=>0),hill=places.map(()=>0);for(let h=0;h<N;h++)if(A[h]>=0){if(T[h]>=1&&T[h]<=3)flat[A[h]]++;else if(T[h]===8||T[h]===9)hill[A[h]]++}const cap=places.map((p,i)=>p.k===18?6:Math.min(p.k===16?20:p.k===17?14:23,Math.round(.195*flat[i]+.05*hill[i])));
  const open=(best,pv,name)=>{const L=[];for(let h=best.h;h!==best.g;h=pv.get(h))L.push(h);const wide=new Set(L),six=[0,1,2,3,4,5];
    for(const h of L){const m=six.map(j=>NB[h*6+j]).find(n=>n>=0&&closed(n)&&!wide.has(n)&&six.some(j=>{const v=NB[n*6+j];return v>=0&&OPEN(T[v])}));if(m!==undefined)wide.add(m)}
    const cells=[...wide],water=cells.some(h=>six.some(j=>T[NB[h*6+j]]===14));if(!water&&B.dry===0){for(const h of L)hold[h]=1;return false}   // dry:0 = 산줄기가 전장의 뼈대인 땅(소백산맥): 물길만 연다
    const was=cells.map(h=>[h,T[h],A[h]]),give=h=>{const by=[best.x,best.y].map(r=>six.filter(j=>A[NB[h*6+j]]===r).length);return by[0]>=by[1]?best.x:best.y};
    for(const h of cells){T[h]=water?14:3;A[h]=give(h)}
    // 이웃이 아닌 지역에 닿으면 도로 닫는다
    if(cells.some(h=>six.some(j=>{const n=NB[h*6+j];return n>=0&&A[n]>=0&&A[n]!==A[h]&&!adj[A[h]].includes(A[n])}))){for(const[h,t,r]of was){T[h]=t;A[h]=r}for(const h of L)hold[h]=1;return false}
    made.push([name,best.h%S,best.h/S|0,cells.length,water?'물':'뭍']);return true};
  for(const i of cities)for(let turn=0;turn<2;turn++){const D=cities.filter(j=>j!==i).map(j=>c[j]),C=seal(graph(T,A,cap,c),[c[i]],D,3);if(!C||C.length>14)break;const bar=new Set(C),side=new Uint8Array(N),q=[c[i]];side[c[i]]=1;for(const h of q)for(let j=0;j<6;j++){const n=NB[h*6+j];if(n>=0&&!side[n]&&OPEN(T[n])&&!bar.has(n)){side[n]=1;q.push(n)}}
      const away=h=>near(h,4).every(n=>!bar.has(n));let best=null;const pv=new Map(),d=new Map(),z=[];for(let h=0;h<N;h++)if(side[h]&&!hold[h])for(let j=0;j<6;j++){const n=NB[h*6+j];if(n>=0&&closed(n)&&!pv.has(n)){pv.set(n,h);d.set(n,1);z.push(n)}}
      for(let k=0;k<z.length&&!best;k++){const h=z[k];for(let j=0;j<6&&!best;j++){const n=NB[h*6+j];if(n<0)continue;if(OPEN(T[n])&&!side[n]&&!bar.has(n)&&!hold[n]){let g=h;while(pv.has(g)&&closed(g))g=pv.get(g);const x=A[g],y=A[n];if(x>=0&&y>=0&&(x===y||adj[x].includes(y))&&away(h))best={h,g,n,x,y}}else if(d.get(h)<3&&closed(n)&&!pv.has(n)){pv.set(n,h);d.set(n,d.get(h)+1);z.push(n)}}}
      if(!best)break;const got=open(best,pv,places[i].n);if(!got){turn--;if(++miss>200)break}}
  // 유도 길목: 얇은 절벽을 사이에 두고 12~60칸을 돌아가야 하는 두 자리를 두 칸 폭으로 잇는다. 플레이어가 시설 둘로 도로 막을 수 있다. 물길부터 고르고, 서로 25칸 넘게 띄운다. 관문을 지나야 하던 길은 잇지 않는다
  const most=B.doors===undefined?6:B.doors,cand=[],gate=new Uint8Array(N);for(const p of places)if(p.k===17)near(p.c,6).forEach(h=>gate[h]=1);
  for(let g=0;g<N&&most;g++)if(OPEN(T[g])&&!hold[g]&&A[g]>=0)for(let j=0;j<6;j++){const u=NB[g*6+j];if(u<0||!closed(u))continue;for(let k=0;k<6;k++){const v=NB[u*6+k];if(v<0)continue;if(OPEN(T[v])){if(!hold[v]&&A[v]>=0&&hexDist(g,v)===2&&g<v)cand.push({g,n:v,h:u,L:[u]})}else if(closed(v))for(let m=0;m<6;m++){const n=NB[v*6+m];if(n>=0&&OPEN(T[n])&&!hold[n]&&A[n]>=0&&hexDist(g,n)===3&&g<n)cand.push({g,n,h:v,L:[u,v]})}}}
  const wet=x=>T[x.g]===14||T[x.n]===14,put=[];let tried=0,doors=0;cand.sort((x,y)=>wet(y)-wet(x)||(x.g*7919%10007)-(y.g*7919%10007));
  for(const x of cand){if(doors>=most||tried>1500)break;if(put.some(h=>hexDist(h,x.g)<25)||x.L.some(h=>!closed(h)))continue;const a=A[x.g],b=A[x.n];if(a!==b&&!adj[a].includes(b))continue;tried++;
    const d=new Map([[x.g,0]]),q=[x.g],from=new Map();let len=0;for(let k=0;k<q.length&&!len;k++){const h=q[k],e=d.get(h);if(e>=60)break;for(let j=0;j<6;j++){const n=NB[h*6+j];if(n<0||d.has(n)||!OPEN(T[n]))continue;d.set(n,e+1);from.set(n,h);if(n===x.n){len=e+1;break}q.push(n)}}
    if(len<(B.far||12))continue;let h=x.n,by=false;while(h!==undefined){if(gate[h])by=true;h=from.get(h)}if(by)continue;const pv=new Map();let last=x.g;for(const u of x.L){pv.set(u,last);last=u}
    if(open({...x,x:a,y:b},pv,'유도 '+places[a].n)){put.push(x.g);doors++}}
  return made}
module.exports={graph,seal,limit,gaps,CUT};
