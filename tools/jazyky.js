// Z tools/jazyky.tsv (čeština, English, Deutsch) udělá slovníky appky: node tools/jazyky.js. Řádek s jedním sloupcem je text stejný ve všech jazycích.
// Zároveň ohlásí texty v kódu, které v tabulce ještě nejsou, a překlady s chybějící proměnnou částí {0} nebo tučným **.
const fs=require('fs'),path=require('path'),A=path.join(__dirname,'../app/src/main/assets/');
const R=fs.readFileSync(path.join(__dirname,'jazyky.tsv'),'utf8').split('\n').filter(l=>l.trim()).map(l=>l.split('\t'));
let bad=0;const err=(...a)=>{bad++;console.log(...a)},mark=s=>(s.match(/\{\d+\}/g)||[]).sort().join()+((s.match(/\*\*/g)||[]).length%2?' **':''),keys=new Set();
for(const r of R){if(keys.has(r[0]))err('dvakrát:',r[0]);keys.add(r[0]);if(r.length!==1&&r.length!==3)err('sloupce:',r[0]);if(r.length===3)for(const t of r.slice(1))if(mark(t)!==mark(r[0])||!t.trim())err('značky:',r[0],'→',t)}
for(const [i,l] of [[1,'en'],[2,'de']]){const o={};for(const r of R)if(r.length===3)o[r[0]]=r[i];fs.writeFileSync(A+l+'.js','dict('+JSON.stringify(o,null,0).replace(/","/g,'",\n"')+');\n')}
const T=[...require('./texty.js').keys()],miss=T.filter(t=>!keys.has(t));for(const t of miss)err('nepřeloženo:',t);
console.log(`textů ${T.length}, v tabulce ${R.length}, chyb ${bad}`);process.exitCode=bad?1:0;
