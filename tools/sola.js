// Pro test/render: ke každému továrnímu zvuku základ (b-id) a varianta Sólo (s-id) na stejné sólové ukázce. node tools/sola.js [s] ; "s" = i s uloženou korekcí hlasitosti
const {F,rigText,soloPlan,soloVals}=require('../app/src/main/assets/presets.js'),{blk,bname}=require('../app/src/main/assets/fx.js'),A=require('path').join(__dirname,'../app/src/main/assets/'),rd=f=>JSON.parse(require('fs').readFileSync(A+f));
const cat=Object.fromEntries(rd('katalog.json').map(c=>[c.id,c]));const RANK=Function(require('fs').readFileSync(A+'napoveda.js','utf8').match(/const RANK=\{[^}]+\};/)[0]+'return RANK')();
const isA=b=>b.t==='amp'||b.t==='dual';
function solo(p,k=1){const r=p.r.map(b=>({...b,v:[...b.v]})),pl=soloPlan(p.id,p.di,p.r,cat),rs=r.find(b=>b.t==='rsp'&&b.on);if(rs)[rs.v[1],rs.v[2],rs.v[3]]=[1,2,0];
 for(const [t,set,on=1] of pl.o){let b=t==='amp'?r.find(isA):r.find(x=>x.t===t&&x.on)||r.find(x=>x.t===t);if(!b){if(!on||t==='amp'||t==='cap')continue;b=blk(t,set);const i=r.findIndex(q=>RANK[q.t]>RANK[t]);r.splice(i<0?r.length:i,0,b);continue}b.v=soloVals(b.t,b.v,set);if(t!=='amp')b.on=on}
 const a=r.find(isA);if(a&&k)a.v[5]=Math.min(1,Math.max(0,a.v[5]+(p.sl??.08)));return{r,di:pl.di}}
module.exports={solo,F,cat};
if(require.main===module)for(const p of F){const s=solo(p,process.argv[2]==='s');console.log(`#b-${p.id} ${s.di}\n${rigText(p.r,p.lev)}\n\n#s-${p.id} ${s.di}\n${rigText(s.r,p.lev)}\n`)}
