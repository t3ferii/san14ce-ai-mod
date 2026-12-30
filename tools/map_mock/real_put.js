// real_land.py가 만든 땅을 world.json에 넣는다(imjin1226-40)
//   node tools/map_mock/real_put.js <world.json> <작업 폴더> <전장 id …>
const fs=require('fs'),[,,file,dir,...ids]=process.argv;if(!ids.length){console.error('real_put.js <world.json> <작업 폴더> <전장 id …>');process.exit(2)}
const J=JSON.parse(fs.readFileSync(file,'utf8'));for(const id of ids)J[id]=JSON.parse(fs.readFileSync(`${dir}/${id}.json`,'utf8'));fs.writeFileSync(file+'.new',JSON.stringify(J));fs.renameSync(file+'.new',file);console.log('넣음',ids.join(' '),'->',file);
