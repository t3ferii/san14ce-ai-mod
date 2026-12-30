// 시작 전 화면에서 지도 둘레에 그릴 땅(map1223-73, 사용자 「프리셋 시나리오는 우리가 준비한 지도로 대체해야하는거아냐?」): 배율맵과 같은 자료를 같은 변환으로 지도 밖까지 읽는다.
// node tools/map_mock/battle_around.js <world.json> <전장 id> [<결과.s14scn>] → 파일이 있으면 around 줄을 넣고(있던 줄은 바꾼다), 없으면 줄을 화면에 낸다
// 칸 = 원작 배경 그림(4000x3000)의 8x8 점. 값: 0 모름, 1 물, 2~15 땅(높을수록 큼). 글자 a~p와 되풀이 수로 적는다.
const fs=require('fs'),a=require('./algo.js'),[,,worldFile,id,outFile]=process.argv,b64=s=>new Uint8Array(Buffer.from(s,'base64'));
const J=JSON.parse(fs.readFileSync(worldFile,'utf8')),open=J=>({...J,t:b64(J.t),rim:b64(J.rim),e:b64(J.e),a0:J.a0?new Uint16Array(b64(J.a0).buffer):new Uint16Array(48400),nw:J.new,jp:b64(J.jp||'')}),W0=open(J);if(J.fl)W0.fl=open(J.fl);if(J.eu)W0.eu=open(J.eu);for(const k of a.LANDS)if(J[k])W0[k]=open(J[k]);
const{S}=a,B=a.BATTLES.find(b=>b.id===id),W=B.made?W0[B.made]:B.eu?W0.eu:!B.free&&W0.fl?W0.fl:W0,w=Math.floor(S/B.k);
const cl=v=>Math.max(0,Math.min(S-w-1,Math.round(v-w/2)))&~1,GX=a.lens(cl(B.cx),w,B.k,B.focus&&B.focus.x),GY=a.lens(cl(B.cy),w,B.k,B.focus&&B.focus.y);
// 칸 0과 48399의 중심이 놓이는 그림 자리: native_start_backdrop.inl의 MapLeft…MapBottom과 같다
const WIDE=500,HIGH=375,LEFT=1634,TOP=962,RIGHT=2489,BOTTOM=1962,g=new Uint8Array(WIDE*HIGH),seen={};
const wet=t=>t>=12&&t<=14||t===21||t===24;
// 원작의 남쪽 해안과 그 너머 실제 땅 사이에 낀 좁은 바다는 땅으로 메운다(원작 지도는 남쪽 끝을 줄여 그렸다)
if(!B.eu&&!B.made)for(let c=0;c<S;c++)for(let r=165;r<S+10;r++){const at=q=>(q-W.Y0)*W.W+c-W.X0,land=q=>!wet(W.t[at(q)])&&!(W.t[at(q)]>=22&&W.e[at(q)]<3);if(land(r))continue;
  let n=r;while(n<r+26&&n<W.Y0+W.H-1&&!land(n))n++;if(n<r+26&&r>165&&land(r-1))for(let q=r;q<n;q++){W.t[at(q)]=1;W.e[at(q)]=Math.max(W.e[at(q)],24)}r=n}
// 원작 지도의 동쪽 끝(220칸째)에서 잘린 땅은 해안이 자로 그은 듯 곧다. 우리 지도에서 멀어질수록 읽는 자리를 조금씩 흔들어 자연스럽게 한다
const wave=v=>4*Math.sin(v/9+.6)+2.4*Math.sin(v/4.1+2)+1.3*Math.sin(v/1.9);
if((B.eu||B.made)&&W.around){g.set(b64(W.around));
  // mid:1 = 지도 안쪽은 전장에 새긴 땅까지 든 마지막 지형으로 다시 그린다. 미리 만든 자료에는 메운 물길이 섬으로 남는다(관도의 평원, goguryeo1229-9)
  if(B.mid){const T=a.enlarge(W0,B,B.k).T;for(let z=0;z<HIGH;z++)for(let x=0;x<WIDE;x++){const u=Math.round((x*8+4-LEFT)*(S-1)/(RIGHT-LEFT)),v=Math.round((z*8+4-TOP)*(S-1)/(BOTTOM-TOP)-(u&1?0:.5));if(u<0||v<0||u>=S||v>=S)continue;const t=T[v*S+u],i=z*WIDE+x;if(t>=22&&t<=23)continue;g[i]=wet(t)?1:Math.max(g[i],2)}}}   // 유럽과 임진왜란 2는 넓은 자료를 build_europe.py·imjin2_land.py가 같은 크기로 미리 만든다
else for(let z=0;z<HIGH;z++)for(let x=0;x<WIDE;x++){
  let u=GX.from((x*8+4-LEFT)*(S-1)/(RIGHT-LEFT)),v=GY.from((z*8+4-TOP)*(S-1)/(BOTTOM-TOP));
  if(B.view){[u,v]=a.inv(B.warp,u,v);u+=B.view[0];v+=B.view[1]}
  {const px=x*8+4,pz=z*8+4,out=Math.max(LEFT-px,px-RIGHT,TOP-pz,pz-BOTTOM,0),near=Math.max(0,1-Math.abs(u-S)/16);u+=wave(v)*near*Math.min(1,out/160)}
  const c=Math.round(u),r=Math.round(v+(c&1?.5:0));if(c>=W.X0+W.W&&!B.eu){g[z*WIDE+x]=1;continue}   // 자료의 동쪽 끝(경도 149도) 너머는 태평양
  if(c<W.X0||r<W.Y0||r>=W.Y0+W.H)continue;
  const at=(r-W.Y0)*W.W+c-W.X0,rim=c>=0&&r>=0&&c<S&&r<S&&W.rim?W.rim[r*S+c]:0,t=rim||W.t[at];seen[t]=(seen[t]||0)+1;
  g[z*WIDE+x]=wet(t)||t>=22&&t<=23&&W.e&&W.e[at]<3?1:2+Math.min(13,Math.round((W.e?W.e[at]:0)/255*13))}
let s='';for(let i=0;i<g.length;){let n=1;while(i+n<g.length&&g[i+n]===g[i])n++;s+=String.fromCharCode(97+g[i])+(n>1?n:'');i+=n}
const line=`around ${WIDE} ${HIGH} ${s}`;
if(process.env.RAW)fs.writeFileSync(process.env.RAW,g);
if(outFile){const L=fs.readFileSync(outFile,'utf8').split('\n').filter(l=>!l.startsWith('around ')),i=L.findIndex(l=>l.startsWith('base '));L.splice(i+1,0,line);{const u=L.findIndex(l=>l.startsWith('newforce '));if(u>=0){let v=u;while(v<L.length&&/^(newforce|basefield|personmove|diplo) /.test(L[v]))v++;const late=L.splice(u,v-u);while(L.length&&!L[L.length-1])L.pop();L.push(...late,'')}}   // 새 세력은 땅 모양 줄보다도 뒤, 맨 끝에 선다
  fs.writeFileSync(outFile,L.join('\n'));console.log('둘레 지도',line.length,'글자',JSON.stringify(seen))}else console.log(line)
