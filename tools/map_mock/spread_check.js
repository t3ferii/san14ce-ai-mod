// 성과 거점이 고르게 섞였는지 본다(imjin1226-44·45)
//   node tools/map_mock/spread_check.js <배치.json>
// 기준은 원작 46성에서 쟀다: 한 성의 마을 가운데 5·90% 8·최대 10, 이웃 성까지 17~44칸, 마을에서 가장 가까운 성 가운데 11칸·90% 19칸·최대 28칸(17칸 넘는 마을 15%, 22칸 넘는 마을 5%), 자기 성까지 최대 33칸
// 임진왜란 확대2는 마을 가운데 4·최대 5, 가장 가까운 성 최대 19칸이다
const fs=require('fs'),path=require('path'),a=require('./algo.js'),D=JSON.parse(fs.readFileSync(process.argv[2],'utf8')),P=D.places,cs=P.map((p,i)=>i).filter(i=>P[i].k===16),t=P.map((p,i)=>i).filter(i=>P[i].k===15),LIM={town:8,over17:15,over22:5,far:33};
const near=(i,s=cs)=>Math.min(...s.filter(c=>c!==i).map(c=>a.hexDist(P[c].c,P[i].c))),n=new Map(cs.map(c=>[c,0]));for(const i of t)if(n.has(D.base[i]))n.set(D.base[i],n.get(D.base[i])+1);
const g=cs.map(i=>near(i)),q=t.map(i=>[i,near(i)]).sort((x,y)=>y[1]-x[1]),rate=v=>Math.round(q.filter(r=>r[1]>v).length/t.length*100),big=[...n].filter(r=>r[1]>LIM.town),bad=[];
if(Math.min(...g)<17)bad.push('성 간격 '+Math.min(...g));if(big.length)bad.push('마을이 너무 많은 성 '+big.map(([c,v])=>P[c].n+v).join(' '));if(rate(17)>LIM.over17)bad.push(`17칸 넘는 마을 ${rate(17)}%`);if(rate(22)>LIM.over22)bad.push(`22칸 넘는 마을 ${rate(22)}%`);if(q[0][1]>LIM.far)bad.push('너무 먼 마을 '+q[0][1]);
console.log(`${path.basename(process.argv[2],'.json')}: 성 ${cs.length} 마을 ${t.length} | 이웃 성 ${Math.min(...g)}~${Math.max(...g)}칸 | 한 성의 마을 최대 ${Math.max(...n.values())} | 17칸 넘는 마을 ${rate(17)}% 22칸 ${rate(22)}% 최대 ${q[0][1]}칸 | ${bad.length?'어김: '+bad.join(', '):'어긴 것 0'}`);
if(bad.length)console.log('  먼 마을: '+q.filter(r=>r[1]>22).map(([i,d])=>`${P[i].n}${d}(${P[i].c%220},${P[i].c/220|0} ${P[D.base[i]]?.n})`).join(' '));
process.exitCode=bad.length?1:0;
