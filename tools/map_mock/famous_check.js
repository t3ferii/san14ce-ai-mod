// 조사 문서의 지명이 새 지도에 거점 이름으로 있는지 견준다(사용자 2026-12-26 「삼국시대인데 대야성이 없더라?」)
//   node tools/map_mock/famous_check.js <배치.json> <조사.md>
// 표의 첫 칸 이름과 그 줄의 경위도·역할을 읽는다. 없는 곳을 싸움터·요새·관문 먼저 적는다. 모두 넣으라는 뜻이 아니라, 이름난 싸움터가 빠졌는지 사람이 고르는 목록이다
const fs=require('fs'),[,,f,md]=process.argv,D=JSON.parse(fs.readFileSync(f,'utf8')),N=D.places.map(p=>p.n),strip=s=>s.replace(/\*|\\?\[.*?\\?\]/g,'').replace(/[(（].*$/,'').trim(),core=s=>s.length>2?s.replace(/(현|성|군|진|항|산|관|도|벌)$/,''):s,C=new Set(N.map(core)),miss=[],seen=new Set();let all=0;
for(const l of fs.readFileSync(md,'utf8').split(/\r?\n/)){const c=l.split('|').map(x=>x.trim());if(c.length<6)continue;const ll=c.findIndex((x,i)=>/^\d{2,3}\.\d+$/.test(x)&&/^\d{2}\.\d+$/.test(c[i+1]||''));if(ll<0)continue;
  for(const n of strip(c[1]).split(/[·,\/]/).map(x=>x.trim()).filter(x=>/^[가-힣]{2,6}$/.test(x))){if(seen.has(n))continue;seen.add(n);all++;if(N.includes(n)||C.has(core(n)))continue;miss.push([/싸움|격전|전장|전투|요새|관문|산성|요충/.test(l)?0:1,n,c[ll],c[ll+1],c.slice(ll+2,ll+4).join('/')])}}
miss.sort((a,b)=>a[0]-b[0]);console.log(`조사 문서의 지명 ${all} | 없는 곳 ${miss.length}\n  싸움터·요새: ${miss.filter(m=>!m[0]).map(m=>`${m[1]}(${m[2]},${m[3]} ${m[4]})`).join(' ')||'없음'}\n  그 밖: ${miss.filter(m=>m[0]).map(m=>`${m[1]}(${m[2]},${m[3]})`).join(' ')||'없음'}`);
