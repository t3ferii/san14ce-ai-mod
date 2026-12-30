// 배율맵의 칸마다 「원작 어느 칸을 보여 주나」를 고른다 → <id>.sheet (칸마다 t u8, place u16, source u16, sx u16, sz u16 (1/64 칸))
// node tools/map_mock/battle_sheet.js <world.json> <전장 id> <땅.sheet> <원작 지형.bin>
const fs=require('fs'),a=require('./algo.js'),[,,worldFile,id,sheetFile,baseFile]=process.argv,b64=s=>new Uint8Array(Buffer.from(s,'base64')),J=JSON.parse(fs.readFileSync(worldFile,'utf8')),open=J=>({...J,t:b64(J.t),rim:b64(J.rim),e:b64(J.e),a0:J.a0?new Uint16Array(b64(J.a0).buffer):new Uint16Array(48400),nw:J.new,jp:b64(J.jp||'')}),W=open(J);if(J.fl)W.fl=open(J.fl);if(J.eu)W.eu=open(J.eu);for(const k of a.LANDS)if(J[k])W[k]=open(J[k]);const B=a.BATTLES.find(b=>b.id===id),R=a.enlarge(W,B,B.k),{N,S,NB,hexDist}=a,T=R.T;
const t0=Uint8Array.from({length:N},(_,s)=>W.t[((s/S|0)-W.Y0)*W.W+s%S-W.X0]);
const water=t=>t>=12&&t<=14||t===21||t===24;
// 견주는 갈래: 0 물 1 평지류 2 산 3 숲 4 습지·늪 5 모래 6 거점 7 길 8 절벽 9 험산·막힌 땅
const C=t=>water(t)?0:t===8||t===9||t===10||t===11?2:t===19||t>=22&&t<=23?9:t===5||t===6?3:t===4||t===7?4:t===3?5:t>=15&&t<=18?6:t===2?7:t===20?8:1;
// 외톨이 칸(둘레 여섯이 모두 다른 갈래이거나 하나만 같음)은 둘레를 따른다. 길·거점·물·막힌 땅은 그대로
let lone=0;{const K=t=>t===8||t===9||t===10?2:t>=1&&t<=7&&t!==2?1:0,pl=new Set(R.places.map(p=>p.c));for(let turn=0;turn<3;turn++)for(let h=0;h<N;h++){const k=K(T[h]);if(!k||pl.has(h))continue;const m=new Map();let same=0,other=0;for(let j=0;j<6;j++){const n=NB[h*6+j];if(n<0)continue;const t=T[n],q=t===19||t>=22?2:K(t);if(q===k)same++;else if(q){other++;if(K(t))m.set(t,(m.get(t)||0)+1)}}
  if(same<=1&&other>=4&&m.size){T[h]=[...m].sort((x,y)=>y[1]-x[1])[0][0];lone++}}}
const c1=Uint8Array.from(T,C),c0=Uint8Array.from(t0,t=>t>=22&&t<=23?10:C(t)),BAD=Array.from({length:10},(_,i)=>Array.from({length:11},(_,j)=>{if(j===10)return 5;if(i===j)return 0;const m=x=>x===2||x===9,w=x=>x===0,f=x=>!w(x)&&!m(x)&&x!==8;if(m(i)&&m(j))return.35;if(w(i)||w(j))return 4;if(i===6||j===6||i===8||j===8)return 1.4;return f(i)&&f(j)?1:2.2}));
const edge=s=>{const x=s%S,y=s/S|0;return Math.min(x,y,S-1-x,S-1-y)};
const rnd=v=>{v=Math.imul(v^v>>>15,0x2c1b3c6d);v=Math.imul(v^v>>>12,0x297a2d39);return(v^v>>>15)>>>0};
const cube=h=>{const q=h%S;return[q,(h/S|0)-((q+(q&1))>>1)]},cell=(q,r)=>{if(q<0||q>=S)return-1;const y=r+((q+(q&1))>>1);return y<0||y>=S?-1:y*S+q};
const byC=Array.from({length:11},()=>[]),byT=Array.from({length:26},()=>[]);for(let s=0;s<N;s++)if(edge(s)>2){byC[c0[s]].push(s);byT[t0[s]].push(s)}
const src=new Int32Array(N).fill(-1),stat={};
// 한 켜: 지름 G칸의 흔든 조각마다 갈래가 가장 잘 맞는 원작 자리를 찾아 통째로 가져온다. 안 맞는 칸은 다음 켜로 넘긴다
function layer(G,tries,seedNo,max){const w=Math.ceil(S/G)+3,seed=[];for(let j=0;j<w;j++)for(let i=0;i<w;i++){const v=rnd(seedNo*7919+j*977+i*31+7);seed.push([(i-1+.15+.7*(v%1000)/1000)*G,(j-1+.15+.7*(v/1000%1000|0)/1000)*G])}
  const cells=new Map();for(let h=0;h<N;h++){if(src[h]>=0)continue;const x=h%S,y=h/S|0,i0=Math.floor(x/G)+1,j0=Math.floor(y/G)+1;let b=0,bd=1e9;for(let j=Math.max(0,j0-1);j<=Math.min(w-1,j0+1);j++)for(let i=Math.max(0,i0-1);i<=Math.min(w-1,i0+1);i++){const s=seed[j*w+i],d=(s[0]-x)**2*.75+(s[1]-y)**2;if(d<bd){bd=d;b=j*w+i}}(cells.get(b)||cells.set(b,[]).get(b)).push(h)}
  for(const[k,L]of cells){const m=L[L.length>>1],A=cube(m),q=L.map(h=>{const c=cube(h);return[h,c[0]-A[0],c[1]-A[1]]}),home=R.src[m];let best=1e9,bp=null;const L0=byC[c1[m]].length?byC[c1[m]]:byC[1];
    for(let i=0;i<tries;i++){const v=rnd(k*131+i*17+seedNo),x=home%S,y=home/S|0,s=i<tries*.45?Math.min(S-4,Math.max(3,y+(v>>>8)%25-12))*S+Math.min(S-4,Math.max(3,x+v%25-12)):L0[v%L0.length],Q=cube(s);let c=i<tries*.45?-.04*L.length:0;for(const[h,dq,dr]of q){const o=cell(Q[0]+dq,Q[1]+dr);c+=o<0||edge(o)<3?3:BAD[c1[h]][c0[o]]+(T[h]===t0[o]?0:.12);if(c>=best)break}if(c<best){best=c;bp=Q}}
    for(const[h,dq,dr]of q){const o=cell(bp[0]+dq,bp[1]+dr);if(o>=0&&edge(o)>2&&BAD[c1[h]][c0[o]]<=max){src[h]=o;stat[G]=(stat[G]||0)+1}}}}
layer(18,500,1,.4);layer(9,400,2,.4);layer(4.5,300,3,.4);
const sides=(c,h)=>{let o=0;for(let j=0;j<6;j++){const n=NB[h*6+j];o=o*10+(n<0?1:Math.min(9,c[n]))}return String(o).padStart(6,'0')},S1=Array.from({length:N},(_,s)=>sides(c0,s));
for(let h=0;h<N;h++)if(src[h]<0){const L=byC[c1[h]].length?byC[c1[h]]:byC[1],me=sides(c1,h);let b=-1,bs=1e9;for(let i=0;i<260;i++){const s=L[rnd(h*13+i)%L.length];let v=0;for(let j=0;j<6;j++)v+=BAD[+me[j]][+S1[s][j]];v+=(T[h]===t0[s]?0:.5);if(v<bs){bs=v;b=s}}src[h]=b;stat.one=(stat.one||0)+1}
// 급류와 격류는 원작의 같은 물에서만 본뜬다(preset1227-2). 물보라와 짙은 색은 본뜬 칸의 물 깊이에서 나오는데, 셋을 한 갈래로 고르면 잔잔한 바다의 깊이를 가져와 보통 바다로 보인다
let rapid=0;{const two=(h,ok)=>{for(let j=0;j<6;j++){const n=NB[h*6+j];if(n<0||!ok(n))return false;for(let k=0;k<6;k++){const m=NB[n*6+k];if(m<0||!ok(m))return false}}return true};for(const w of[21,24]){const deep=byT[w].filter(s=>two(s,n=>water(t0[n])));for(let h=0;h<N;h++)if(T[h]===w&&(t0[src[h]]!==w||!two(src[h],n=>water(t0[n])))){const L=deep.length&&two(h,n=>water(T[n]))?deep:byT[w];src[h]=L[rnd(h*29+w)%L.length];rapid++}}}   // 두 칸 안에 물가가 없는 자리여야 깊이가 그대로 온다(native_terrain_shape.inl carve_now, 10픽셀)
// 성터(mapfix1230): 성 7칸과 둘레 12칸(battle_tidy.js의 yard가 가도·산길로 해 둔 칸)은 원작 성 하나에서 통째로 본뜬다. 높이는 map_sheet.h가 편집기의 「평평하게」로 맞춘다
const disk=[];for(let q=-3;q<=3;q++)for(let r=-3;r<=3;r++){const d=Math.max(Math.abs(q),Math.abs(r),Math.abs(q+r));if(d<=3)disk.push([q,r,d])}
const seven=(t,h)=>{if(t[h]!==16)return false;for(let j=0;j<6;j++){const n=NB[h*6+j];if(n<0||t[n]!==16)return false}return true};
const forts=[];for(let s=0;s<N;s++)if(seven(t0,s)&&edge(s)>4)forts.push(s);const held=new Set(),spots=new Set(R.places.map(p=>p.c));let kept=0,laid=0;
for(const p of R.places)if(p.k===16){const A=cube(p.c);let b=-1,bs=1e9;for(const f of forts){const Q=cube(f);let v=0;for(const[q,r,d]of disk)if(d>=2){const h=cell(A[0]+q,A[1]+r),o=cell(Q[0]+q,Q[1]+r);if(h>=0&&o>=0)v+=BAD[C(T[h])][c0[o]]*(d===3?1:.3)}if(v<bs){bs=v;b=f}}
  const Q=cube(b);for(const[q,r,d]of disk){const h=cell(A[0]+q,A[1]+r),o=cell(Q[0]+q,Q[1]+r);if(h<0||o<0)continue;if(d<=1||d===2&&(T[h]===2||T[h]===11)){src[h]=o;held.add(h);laid+=d===2}else if(d===2)kept++;else if(BAD[C(T[h])][c0[o]]<=.4&&T[h]!==11&&T[h]!==2)src[h]=o}}
// 산길과 가도: 이어진 방향이 같은 원작의 길 칸을 본뜬다. 산길을 산과 한 갈래로 고르면 산비탈이 나와 길로 안 보인다
const road=t=>t===2||t===11||t>=15&&t<=17,way=(t,h)=>{let m=0;for(let j=0;j<6;j++){const n=NB[h*6+j];if(n>=0&&road(t[n]))m|=1<<j}return m},bits=v=>{let c=0;for(;v;v&=v-1)c++;return c};let turned=0,exactWay=0,trails=0;
for(const k of[11,2]){const pool=new Map();for(const s of byT[k]){const w=way(t0,s);(pool.get(w)||pool.set(w,[]).get(w)).push(s)}
  for(let h=0;h<N;h++)if(T[h]===k&&!held.has(h)&&!spots.has(h)){const w=way(T,h);trails+=k===11;if(t0[src[h]]===k&&way(t0,src[h])===w){exactWay+=k===11;continue}let L=null,best=99;for(const[v,l]of pool){const d=bits(v^w)*2+(bits(w&~v)>0?1:0)-(l.length>3?.5:0);if(d<best){best=d;L=l}}
    exactWay+=k===11&&best<=0;src[h]=L[rnd(h*37+k)%L.length];turned++}}
console.log('성터',laid,'그대로 둔 칸',kept,'길 본뜸',turned,'산길',trails,'방향까지 같음',exactWay);
// 산의 갈래(저산·중산·고산)는 보이는 산을 따른다. 막힌 산과 길은 그대로
let follow=0;for(let h=0;h<N;h++)if(T[h]>=8&&T[h]<=10){const t=t0[src[h]];const u=t>=8&&t<=10?t:t===19||t>=22?10:T[h];if(u!==T[h]){T[h]=u;follow++}}
const buf=Buffer.alloc(N*9);for(let h=0;h<N;h++){buf[h*9]=T[h];buf.writeUInt16LE(R.A[h]+1,h*9+1);buf.writeUInt16LE(src[h],h*9+3);const x=h%S,y=h/S|0;buf.writeUInt16LE(Math.round(R.map[0].from(x)*64),h*9+5);buf.writeUInt16LE(Math.round((R.map[1].from(y-(x&1?.5:0))+.5)*64),h*9+7)}
fs.writeFileSync(sheetFile,buf);fs.writeFileSync(baseFile,Buffer.from(t0));
let exact=0;for(let h=0;h<N;h++)exact+=T[h]===t0[src[h]];console.log('외톨이',lone,JSON.stringify(stat),'급류·격류 본뜸',rapid,'산 갈래 바뀜',follow,'지형까지 같음',exact);
