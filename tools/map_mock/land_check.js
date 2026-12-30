// node tools/map_mock/land_check.js <world.json> [--save 기준.json | --base 기준.json] [전장 id ...]
// 이름난 지형과 싸움터가 끝까지 남았는지 잰다(map1225-21). 새긴 땅은 벽·물·길·거점과 겹치면 조용히 사라진다. 가정의 남산이 그렇게 묻혔는데 정의만 보면 알 수 없었다.
//  땅: 이름 붙은 땅이 절반 넘게 제 지형으로 남아야 한다(이름 없는 줄은 마을 자리를 주는 보조 땅이라 세지 않는다)
//  길: 이은 거점 사이를 걸어갈 수 있어야 하고, 곧은 거리의 2.6배보다 돌지 않아야 한다
//  길목: BATTLES의 choke = [[막을 거점, 출발, 도착, 배수]]. 그 자리를 막으면 길이 끊기거나 배수만큼 멀어져야 한다
//  격전지: field의 성은 인접 거점이 5곳(물가·산골은 4곳) 넘고, 뜻 있는 이름이 넷 넘고, 영역이 110칸을 넘지 않아야 한다
//  성: --base를 주면 그때보다 옮겨지거나 없어진 성을 알려 준다
const fs=require('fs'),a=require('./algo.js'),av=process.argv.slice(2),opt=n=>{const i=av.indexOf(n);return i<0?null:av.splice(i,2)[1]},save=opt('--save'),base=opt('--base'),[file,...ids]=av;
const b=s=>new Uint8Array(Buffer.from(s,'base64')),J=JSON.parse(fs.readFileSync(file,'utf8')),open=J=>({...J,t:b(J.t),rim:b(J.rim),e:b(J.e),a0:J.a0?new Uint16Array(b(J.a0).buffer):undefined,...(J.jp?{jp:b(J.jp)}:{})});
const text=fs.readFileSync(__dirname+'/preset_plan.js','utf8'),W=new Function('require','process','__dirname',text.slice(0,text.indexOf('const B=')).replace(/^\/\/.*\n/,'')+';return W')(require,{argv:[0,0,file]},__dirname);
const NAME=["","평지","가도","모래","습지","숲","밀림","독늪","저산","중산","고산","산길","여울","강","대하","마을","성","관문","항구","험산","절벽","급류","불가","불가","격류"],land=t=>a.WALK(t)||t===12||t===13;
// 걷는 삯: 길 1, 평지 2, 숲·저산 3, 산 5 (순서를 보는 자이지 게임의 값은 아니다)
const fee=t=>t===2||t===16||t===15||t===17?1:t===11?2:t===1||t===3?2:t===10?6:t===9?5:t===13?5:3;
function reach(T,from,shut){const D=new Map([[from,0]]),B=[[from]];for(let d=0;d<B.length;d++)for(const h of B[d]||[]){if(D.get(h)!==d)continue;for(let j=0;j<6;j++){const n=a.NB[h*6+j];if(n<0||shut&&shut.has(n)||!land(T[n]))continue;const e=d+fee(T[n]);if(!D.has(n)||D.get(n)>e){D.set(n,e);(B[e]=B[e]||[]).push(n)}}}return D}
const ring=(h,r)=>{const s=new Set([h]);let q=[h];while(r-->0){const z=[];for(const c of q)for(let j=0;j<6;j++){const n=a.NB[c*6+j];if(n>=0&&!s.has(n)){s.add(n);z.push(n)}}q=z}return s};
const old=base?JSON.parse(fs.readFileSync(base,'utf8')):{},now={};let bad=0;const say=(x,s)=>{if(x)bad++;console.log((x?'  어김 ':'       ')+s)};
for(const B of a.BATTLES.filter(x=>x.id!=='free'&&(!ids.length||ids.includes(x.id)))){
  const R=a.enlarge(W,B,B.k),at=Object.create(null);for(const p of R.places)at[p.n]=p.c;const C=R.places.filter(p=>p.k===16||p.k===17);now[B.id]=Object.fromEntries(C.map(p=>[p.n,p.c]));console.log(`== ${B.id} 성 ${C.filter(p=>p.k===16).length}`);
  if(old[B.id]){const o=old[B.id],gone=Object.keys(o).filter(n=>!(n in now[B.id])),nw=Object.keys(now[B.id]).filter(n=>!(n in o)),mv=Object.keys(o).filter(n=>n in now[B.id]&&a.hexDist(o[n],now[B.id][n])>0).map(n=>n+' '+a.hexDist(o[n],now[B.id][n]));console.log(`  성·관문: 없어짐 ${gone.join('·')||0} / 새로 ${nw.join('·')||0} / 옮김 ${mv.join(', ')||0}`)}
  const nm=n=>{const c=(B.call||[]).find(c=>c[0]===n);return c&&!(n in at)?c[1]:n},far=(x,y)=>(B.far||[]).some(f=>f.includes(x)&&f.includes(y));
  for(const l of R.laid){let c=[...new Set(l.cells)];if(l.op==='땅'&&l.kind!==24){const d=c.filter(h=>!a.WATER(R.T[h]));if(d.length>=c.length*.35)c=d}const t=c.map(h=>R.T[h]);if(!l.n&&!process.env.ALL)continue;
    if(l.op==='땅'){const w=l.kind,left=c.length?t.filter(x=>x===w||w===8&&x===9||w>=9&&w<=10&&(x===9||x===10||x===19)).length/c.length:0,seen={};for(const x of t)seen[NAME[x]]=(seen[NAME[x]]||0)+1;say(l.n&&left<.5,`${l.n||'('+l.at+')'} ${NAME[w]} ${Math.round(left*100)}% / ${c.length}칸${left<.6?' · 지금 '+Object.entries(seen).sort((x,y)=>y[1]-x[1]).slice(0,4).map(x=>x.join(' ')).join(', ')+' · 새길 때 막힘 '+JSON.stringify(l.why):''}`)}
    if(l.op==='길'){const P=l.pts.filter(x=>typeof x==='string').map(nm);for(const n of P)if(!(n in at))say(1,`${l.n}: 없는 거점 ${n}`);const Q=P.filter(n=>n in at);for(let i=1;i<Q.length;i++){const d=reach(R.T,at[Q[i-1]]).get(at[Q[i]]),s=a.hexDist(at[Q[i-1]],at[Q[i]]);if(d===undefined)say(1,`${l.n}: ${Q[i-1]}-${Q[i]} 걸어갈 수 없음`);else if(d>s*2.6+6&&!far(Q[i-1],Q[i]))say(1,`${l.n}: ${Q[i-1]}-${Q[i]} 삯 ${d}, 곧은 거리 ${s}`)}}
    if(l.op==='강'&&c.length){const w=t.filter(x=>x===12||x===13||x===14||x===18||x===21||x===24||x===2||x===11).length/(c.length||1);say(w<.7,`${l.n} 강 ${Math.round(w*100)}% / ${c.length}칸`)}}
  for(const n in B.field||{}){const i=R.places.findIndex(p=>p.n===n);if(i<0){say(1,`격전지 ${n} 없음`);continue}const adj=R.adj[i].map(j=>R.places[j]),named=adj.filter(p=>!p.dir&&!p.isle&&!/^(새 항구|섬 나루)/.test(p.n)),size=R.A.reduce((s,a)=>s+(a===i),0),out=B.field[n].map(s=>s[0]).filter(m=>!adj.some(p=>p.n===m));
    let op=0,al=0;for(let h=0;h<a.N;h++)if(a.hexDist(h,R.places[i].c)<=8){al++;if(a.WALK(R.T[h]))op++}const want=op/al<.65?4:5;   // 산골과 물가는 거점이 설 자리가 적다
    say(adj.length<want||named.length<4||size>110,`격전지 ${n} 인접 ${adj.length}곳(이름 ${named.length}) 영역 ${size}칸: ${adj.map(p=>p.n).join(' ')}${out.length?' / 인접이 아닌 것: '+out.join(' '):''}`)}
  // 먼바다: 싸움이 없는 바다는 급류(21)로 닫는다(사용자 2026-12-27, 12-29에 하북쟁란이 sea:0을 적어 발해에 섬 거점이 열여섯 곳 섰다). 뭍에서 열두 칸 넘게 떨어진 열린 물이 300칸을 넘으면 어김(적벽의 넓은 장강이 205칸)
  {const D=new Int32Array(a.N).fill(-1),q=[],big=t=>t===14||t===24||t===18,isle=new Set();for(const p of R.places)if(p.k===18)for(const h of ring(p.c,2))isle.add(h);for(let h=0;h<a.N;h++)if(!big(R.T[h])&&R.T[h]!==21&&!isle.has(h)){D[h]=0;q.push(h)}
    for(let i=0;i<q.length;i++)for(let j=0;j<6;j++){const n=a.NB[q[i]*6+j];if(n>=0&&D[n]<0){D[n]=D[q[i]]+1;q.push(n)}}let far=0;for(let h=0;h<a.N;h++)if(big(R.T[h])&&D[h]>=12)far++;if(far)say(B.sea===0&&far>300,`열린 먼바다 ${far}칸${B.sea===0?' (sea:0을 지우고 seaDeep로 맞춘다)':''}`)}
  if(R.said.length)console.log('  자리: '+R.said.filter(s=>/없음|이미|밖/.test(s)).join(', '));
  if(R.lost)say(1,`이름을 붙일 자리가 없음: ${R.lost.join(", ")}`);
  if(R.left.length)say(1,`이름 없는 거점 ${R.left.length}곳: ${R.left.join(', ')}`);{const d=R.places.map(p=>p.n).filter((n,i,L)=>L.indexOf(n)!==i),long=R.places.filter(p=>p.n.length>8);if(d.length)say(1,'같은 이름 '+d.join(' '));if(long.length)say(1,'긴 이름 '+long.map(p=>p.n).join(' '))}
  for(const[g,x,y,m]of B.choke||[]){const G=[].concat(g);if(![...G,x,y].every(n=>n in at)){say(1,`길목 ${G}: 없는 거점`);continue}const d0=reach(R.T,at[x]).get(at[y]),shut=new Set();for(const n of G)for(const h of ring(at[n],2))shut.add(h);const d1=reach(R.T,at[x],shut).get(at[y]);say(d0===undefined||d1!==undefined&&d1<d0*(m||1.5),`길목 ${G.join('·')}: ${x}→${y} ${d0}, 막으면 ${d1===undefined?'끊김':d1+' ('+(d1/d0).toFixed(1)+'배)'}`)}}
if(save)fs.writeFileSync(save,JSON.stringify(now));console.log(`어긴 것 ${bad}`);process.exitCode=bad?1:0;
