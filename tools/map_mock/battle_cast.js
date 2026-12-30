// 원작에 없는 시대의 전장(map1224-25): 원작 무장을 모두 내보내고, 명단(cast_<id>.js)의 인물을 새 무장(3001부터 1,000명까지, 3151번부터는 신무장 1,000칸 패치의 자리)으로 세워 군주와 무장으로 앉힌다.
// 명단에 없는 값(개성·전법·진형·주의·정책·목소리·내면)은 능력이 가장 가까운 원작 무장의 것을 쓴다. 원작 무장 하나는 한 번만 본뜨고, 모두 쓴 뒤에야 다시 본뜬다.
// 얼굴은 원작의 편집 무장용 얼굴 2000~2166에서 모습에 맞는 것을 차례로 쓴다. 모자라면 본뜬 무장의 얼굴.
const FACES={w:[2136,2004,2002,2008,2000,2001,2010,2011,2003,2005,2080,2082,2101,2102,2137,2158,2085,2086,2034,2100],W:[2018,2012,2014,2019,2081,2009,2006,2107,2109,2108,2105,2110,2154,2017,2013,2138,2007,2104,2159,2106],
  o:[2022,2020,2023,2155,2021,2084,2139],s:[2028,2033,2025,2027,2029,2041,2043,2088,2118,2121,2122,2140,2161,2031,2032,2026,2123,2042],S:[2045,2030,2037,2128,2036,2038,2046,2119,2141,2035,2039,2120,2142,2152,2087,2124,2125,2126,2044,2127,2040,2162],
  O:[2048,2047,2143,2024,2163,2049,2089],f:[2055,2077,2064,2094,2133,2062,2147,2091,2057,2146,2063,2115],m:[2157,2089,2161,2084,2027,2047,2163],x:[2083,2160,2015,2016,2153,2103,2106,2139,2007,2104,2110,2138]};
// plus = 원작 무장이 그대로 있는 전장(SET.plus, cast_han.js): 새 인물만 더하고 아무도 내보내지 않는다
// same = {이름:원작 고대 무장 번호}(chuhan1229): 게임에 이미 있는 고대 무장(2001~2088)은 능력·개성·전법·정책·주의·내면·얼굴·목소리를 그대로 가져온다. 번호를 직접 앉히지 않는 까닭: 63번 밖에서는 플레이 기록으로 연 사람에게만 있고(2CC3C0), 219420이 신분 9로 되돌린다
// stay = 군주와 원작 무장이 그대로 있는 세력(명단의 인물만 더한다). only = 그 세력에서 이 전장에 남는 원작 무장. throne = 원작 무장을 새 군주로 앉힌다
const KINGDOM=6144,HIDE=65536,ROOM=1000;   // ROOM: src/native_officer_room.inl kNew
module.exports=(SET,Z,{op,ops,fail,areas,start,id})=>{
  const plus=!SET.cast,FN=SET.forces,cast=SET.cast||SET.plus,shift=(SET.shown||SET.year||start)-start,used=new Set(),seen=new Set(),like=new Map(),P=Z.people,where={},clans=new Map(),hash=n=>(n*2654435761>>>0)%997;
  const row=l=>{const m=l.trim().match(/^(\S+) (\S+) (\d+) (\d+) (\d+) (\d+) (\d+) (\d+) ([a-zA-Z])(\d{4})?(?: =(\S+))? \| (.+)$/);if(!m)fail('명단 줄이 틀림 '+l);return{sur:m[1],given:m[2]==='-'?'':m[2],stats:m.slice(3,8).map(Number),born:+m[8],kind:m[9],face:+m[10]||0,clan:m[11],bio:m[12]}};
  // SET.move = 마을로 낮춘 성의 새 무장을 앉힐 성(mapfix1229-5). 명단의 차례는 그대로라 번호가 바뀌지 않는다
  const people=[];for(const f in cast){if(!FN[f])fail('세력 번호가 없음 '+f);for(const c in cast[f])for(const l of cast[f][c].trim().split('\n'))people.push({...row(l),force:f,city:(SET.move||{})[c]||c})}
  if(people.length>ROOM)fail(`새 무장은 ${ROOM}명까지 `+people.length);for(const n in SET.same||{}){const p=people.find(p=>p.sur+p.given===n)||fail('명단에 없음 '+n),q=P.find(q=>q.id===SET.same[n]&&q.stats[0])||fail('원작 고대 무장이 없음 '+n);p.same=p.like=q;p.stats=q.stats.slice(0,5);p.face=q.look[0]}
  for(const p of people)if(p.face)used.add(p.face);
  // 이민족의 규칙으로 싸우는 무리(tribes[].men, imjin1226-18): 원작 이민족의 우두머리(4101+20k)와 장수 아홉의 번호에 그대로 앉힌다. 진형·전법과 첫 개성은 원작 이민족의 것을 지킨다(이민족의 부대는 자기 진형으로 나온다)
  const band=(SET.tribes||[]).flatMap(r=>{const L=(r.men||'').trim().split('\n').filter(Boolean);if(L.length>10)fail('이민족 무장은 열 명까지 '+r.city);return L.map((l,k)=>({...row(l),tribe:r.force,id:4101+(r.force-46)*20+k,city:r.city}))});for(const p of band)if(p.face)used.add(p.face);
  const lords=new Map(),keep=new Set(plus?Object.values(FN):(SET.keepForces||[]).map(f=>FN[f]));for(const p of people)if(!keep.has(FN[p.force])&&!lords.has(p.force)){lords.set(p.force,p);p.lord=true}
  // 세이브가 아는 번호를 지킨다: 공개한 판의 차례가 먼저, 더한 사람은 그 뒤(cast_numbers.js)
  const known=require('./cast_numbers.js')(id),spot=p=>known.indexOf(p.sur+p.given),lateAt=new Map();for(const p of people)if(spot(p)<0)lateAt.set(p,known.length+lateAt.size);
  for(const p of people)p.no=spot(p)<0?lateAt.get(p):spot(p);people.sort((x,y)=>x.no-y.no);if(people.length&&people[people.length-1].no>=ROOM)fail(`새 무장 번호가 ${ROOM}을 넘음`);
  // 본뜰 원작 무장: 능력이 높은 사람부터 고른다
  const model=P.filter(p=>p.id<=2000&&p.stats[0]&&p.look[3][0]&&p.look[4][0]);
  for(const p of[...people,...band].sort((a,b)=>Math.max(...b.stats)-Math.max(...a.stats))){if(p.same)continue;const g=p.kind==='f'?1:0,same=model.filter(q=>(q.look[1]?1:0)===g),least=Math.min(...same.map(q=>like.get(q.id)||0));let best=null,bd=1e9;for(const q of same)if((like.get(q.id)||0)===least){const d=q.stats.reduce((s,v,k)=>s+(v-p.stats[k])**2*(k===4?.5:1),0);if(d<bd){bd=d;best=q}}if(!best)fail('본뜰 무장이 없음');like.set(best.id,least+1);p.like=best}
  people.forEach((p,i)=>{p.id=3001+p.no;p.name=p.sur+p.given;if(seen.has(p.name))fail('같은 이름 '+p.name);if(plus&&P.some(q=>q.name===p.name||q.name.startsWith(p.name)))console.log('원작 무장과 같은 이름',p.name);seen.add(p.name);if(p.sur.length>6||p.given.length>6||p.bio.length>300)fail('글이 김 '+p.name);
    if(!p.face)p.face=(FACES[p.kind]||fail('모습이 틀림 '+p.kind)).find(x=>!used.has(x))||(used.has(p.like.look[0])?FACES[p.kind][i%FACES[p.kind].length]:p.like.look[0]);used.add(p.face);
    const k=p.clan&&p.force+p.clan;if(k&&!clans.has(k))clans.set(k,p.id);p.root=k?clans.get(k):p.id});
  for(const p of band){p.name=p.sur+p.given;if(seen.has(p.name))fail('같은 이름 '+p.name);seen.add(p.name);if(p.sur.length>6||p.given.length>6||p.bio.length>300)fail('글이 김 '+p.name);if(!p.face)p.face=(FACES[p.kind]||fail('모습이 틀림 '+p.kind)).find(x=>!used.has(x))||(used.has(p.like.look[0])?FACES[p.kind][p.id%FACES[p.kind].length]:p.like.look[0]);used.add(p.face);
    const L=p.like.look,put=(f,v)=>op('personfield',p.id,f,v),b=Math.min(p.born-shift,start-16),q=P.find(q=>q.id===p.id)||fail('이민족 무장이 없음 '+p.id);ops.push(`text ${p.id} 5 ${p.sur}`,`text ${p.id} 6 ${p.given}`,`text ${p.id} 4 ${p.bio}`);
    p.stats.forEach((v,k)=>put(k,v));L[3].slice(0,4).forEach((v,k)=>put(11+k,v===q.look[3][0]?0:v));put(31,b);put(32,Math.min(350,Math.max(start+14+hash(p.id)%22,b+62+hash(p.id+7)%14)));put(42,L[7]);put(43,Math.max(1,L[8]||1));L[9].forEach((v,k)=>put(50+k,k===8?20:Math.max(0,Math.min(40,v+20))));put(62,p.face);put(63,p.kind==='f'?1:0);put(64,L[2]<14?L[2]:hash(p.id)%8);q.name=p.name;q.stats=p.stats}
  const byId=new Map(P.map(q=>[q.id,q])),only=SET.only||{},stays=new Set(Object.values(only).flat()),throne=Object.entries(SET.throne||{}).map(([f,n])=>[FN[f],P.find(q=>q.name===n)||fail('무장이 없음 '+n)]);
  for(const n of stays)if(!P.some(q=>q.name===n))fail('무장이 없음 '+n);
  const goes=q=>plus?false:!keep.size?q.status>=1&&q.status<=8&&q.force<46&&!SET.gone.includes(q.force):q.status>=1&&q.status<=6&&!throne.some(t=>t[1]===q)&&(keep.has(q.force)?!!Object.entries(only).find(([f])=>FN[f]===q.force)&&!stays.has(q.name)&&!(q.status===1&&!throne.some(t=>t[0]===q.force)):q.force>0&&q.force<46);
  const leaves=id=>{const q=byId.get(id);return !q||goes(q)};
  // 원작 명품은 옛 주인이 떠나므로 이 전장의 땅에 숨긴다(탐색으로 찾는다)
  if(!plus)Z.treasure.forEach((o,t)=>{if(t&&t<=201&&o&&leaves(o)&&t!==123&&t!==124)   // 옥새 123·동작 124는 옮길 수 없다. rulerset이 새 군주에게 넘긴다
    op('treasureowner',t,0,HIDE+areas[hash(t)%areas.length])});
  const riser=new Set((SET.rise||[]).flatMap(r=>[r.who,...r.men||[]])),old=new Map();for(const q of P)if(q.status===1)old.set(q.force,q);
  for(const p of people){const n=FN[p.force],q=old.get(n)||fail('바탕에 없는 세력 '+n),L=p.like.look,put=(f,v)=>op('personfield',p.id,f,v),b=Math.min(p.born-shift,start-16),town=q.base;p.base=town;
    op('personnew',p.id,0,town);ops.push(`text ${p.id} 5 ${p.sur}`,`text ${p.id} 6 ${p.given}`,`text ${p.id} 4 ${p.bio}`);
    p.stats.forEach((v,k)=>put(k,v));put(6,(n*37+hash(p.id)%15)%150);L[3].slice(0,5).forEach((v,k)=>put(10+k,v));L[4].forEach((v,k)=>put(20+k,v));
    put(31,b);put(32,Math.min(350,Math.max(start+14+hash(p.id)%22,b+62+hash(p.id+7)%14)));if(L[5])put(40,L[5]);put(41,(p.lord&&!p.same&&(SET.creed||{})[p.force])||L[6]||1);put(42,L[7]);put(43,Math.max(1,L[8]||1));L[9].forEach((v,k)=>put(50+k,k===8?20:Math.max(0,Math.min(40,v+20))));
    put(62,p.face);put(63,p.kind==='f'?1:0);put(64,p.same||L[2]<14?L[2]:hash(p.id)%8);put(71,p.root);op('personmove',p.id,n,town);if(!riser.has(p.name))(where[p.city]=where[p.city]||[]).push(p.name)}
  for(const[f,p]of lords)op('rulerset',FN[f],p.id);
  for(const[n,q]of throne){const base=old.get(n).base;if(q.status>=5)op('revive',q.id,base);op('personmove',q.id,n,base);op('rulerset',n,q.id);q.status=1;q.force=n;q.base=base;old.get(n).status=4}
  const town=old.values().next().value.base,left=new Set();
  for(const q of P)if(goes(q)){if(q.status===7||q.status===8)op('revive',q.id,town);op('personkill',q.id);left.add(q);q.sent=keep.has(q.force)?1:2;if(q.status===1)q.left=true}
  let k=49;for(const f in SET.look||{}){const[word,letter,rgb,rank]=SET.look[f],n=FN[f],slot=k-9;op('palette',slot,0,parseInt(rgb,16));op('forceset',n,0,slot);op('forceset',n,1,rank);const who=word?KINGDOM+k:(lords.get(f)||P.find(q=>q.status===1&&q.force===n)).id;if(word)ops.push(`text ${k} 8 ${word}`);op('forceset',n,2,word?k:0);op('flagletter',n,0,(letter.charCodeAt(0)|who<<16)>>>0);k++}
  const names=Object.keys(FN),war=SET.bond||{};for(let i=0;i<names.length;i++)for(let j=i+1;j<names.length;j++){const v=war[names[i]+' '+names[j]]??war[names[j]+' '+names[i]]??(keep.size?null:60);if(v===null)continue;const[friend,months]=Array.isArray(v)?v:[v,0];op('diplo',FN[names[i]],FN[names[j]],friend);op('diplo',FN[names[i]],FN[names[j]]|256,months)}
  for(const q of P)if((!keep.size||left.has(q))&&!band.some(p=>p.tribe===q.force))q.status=9;for(const p of people)P.push({id:p.id,name:p.name,status:p.lord?1:4,force:FN[p.force],base:p.base,stats:p.stats,clan:p.root,look:p.like.look});
  console.log('새 무장',people.length,Object.keys(cast).map(f=>f+' '+people.filter(p=>p.force===f).length).join(', '));
  if(SET.same)console.log('원작 고대 무장 그대로',people.filter(p=>p.same).map(p=>`${p.name}=${p.like.id} ${p.stats.join('/')} 얼굴 ${p.face}`).join(', '));
  console.log('본뜬 무장',people.filter(p=>p.lord||Math.max(...p.stats)>=88).map(p=>`${p.name}=${p.like.name}`).join(' '));
  for(const c in SET.people||{})where[c]=[...(SET.people[c]),...(where[c]||[])];
  return where};
