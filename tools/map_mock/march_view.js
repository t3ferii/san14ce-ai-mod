// 진군로와 보급로를 눌러 보는 화면(imjin1226-14): march_ways.js와 supply_route.js의 결과를 march_view.html에 넣는다. 저장소 맨 위에서
// node tools/map_mock/march_view.js <전장 id> <진군로 json> <보급로 json 또는 -> <처음 고를 성> <결과.html>   PLAN=<시안 json>이면 엔진 전 시안
const fs=require('fs'),path=require('path'),[,,id,ways,supply,first,out]=process.argv,dir=path.join('build/development/presets',id),J=JSON.parse(fs.readFileSync(path.join(dir,id+'.s14scn.json'),'utf8')),plan=JSON.parse(fs.readFileSync(process.env.PLAN||path.join(dir,'plan.json'),'utf8')),B=require('./battle_people.js')[id];
const T=typeof plan.T==='string'?plan.T:Buffer.from(plan.T).toString('base64'),areas={},PAL=['#5b8def','#f0f0f0','#e2574c','#a779d6','#58b368','#e39a3b','#5fc7c2','#d86fa8','#b9a13c','#8a97a8'],seen=[];
const no=i=>process.env.PLAN?i+1:J.places[i].area;
J.places.forEach((p,i)=>{areas[no(i)]={n:p.n,c:p.c,k:p.k,f:p.force||0};if(p.force&&p.k===16&&!seen.includes(p.force))seen.push(p.force)});
const name=f=>(B.tribes||[]).find(t=>t[1]===f)?.[2]||J.forces?.[f]||String(f),tribe=f=>f>=46&&f<=50,lords=seen.filter(f=>!tribe(f)).map((f,i)=>({f,n:name(f),c:PAL[i%PAL.length]}));for(const f of seen.filter(tribe))lords.push({f,n:id.startsWith('imjin')?'의병(이민족)':'이민족',c:'#9be34a'});
const start=no(J.places.findIndex(p=>p.n===first)),D={title:B.title+' — 진군로와 보급로',areas,T,start,lords:lords,ways:JSON.parse(fs.readFileSync(ways,'utf8')).map(p=>({from:p.from,to:p.to,least:p.least,ways:p.ways.sort((a,b)=>b.m-a.m)})),supply:supply==='-'?[]:JSON.parse(fs.readFileSync(supply,'utf8'))};
fs.writeFileSync(out,fs.readFileSync(path.join(__dirname,'march_view.html'),'utf8').replace('/*DATA*/',()=>JSON.stringify(D)));console.log(out,fs.statSync(out).size);
