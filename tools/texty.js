// Vytáhne z appky všechny texty k překladu (řetězce, šablony a spojování přes +): node tools/texty.js → pole vzorů, proměnná část je {0}, {1}…
const fs=require('fs'),path=require('path');let acorn;for(const p of ['acorn','/tmp/ac/node_modules/acorn'])try{acorn=require(p);break}catch(e){}
const A=path.join(__dirname,'../app/src/main/assets/'),out=new Map();
const NO=new Set(['use strict','.seg button','pd add','Enter','Bearer']);const CZ=/[ěščřžýáíéúůóťďňĚŠČŘŽÝÁÍÉÚŮÓŤĎŇ]/;
const add=(s,f)=>{const lit=s.replace(/\{\d+\}/g,'');if(!/[A-Za-zÀ-ž]{2,}/.test(lit)||NO.has(s))return;s=s.trim();if(!out.has(s))out.set(s,f)};
const isText=s=>{const l=s.replace(/\{\d+\}/g,' ');if(CZ.test(l))return true;if(/[<>=;{}()#]|https?:|\\|^[a-z0-9_.-]+$|px|var\(--/.test(l))return false;return /^[A-Z][a-z]+( [\w.,:-]+)*[.?!:…]?$/.test(l.trim())&&l.trim().length>2||/[a-zA-Z]{2,} [a-zA-Z]{2,}/.test(l)};
function parts(n){ // vrátí pole textů a null za proměnnou
 if(n.type==='Literal'&&typeof n.value==='string')return[n.value];if(n.type==='TemplateLiteral'){const r=[];n.quasis.forEach((q,i)=>{r.push(q.value.cooked);if(i<n.expressions.length)r.push(null)});return r}
 if(n.type==='BinaryExpression'&&n.operator==='+'){const a=parts(n.left),b=parts(n.right);if(!a&&!b)return null;return[...(a||[null]),...(b||[null])]}return null}
const pat=p=>{let i=0,s='';let last=false;for(const x of p){if(x===null){if(!last)s+=`{${i++}}`;last=true}else if(x!==''){s+=x;last=false}}return s};
function walk(n,f,inPlus){if(!n||typeof n.type!=='string')return;
 if(n.type==='Property'&&!n.computed&&n.key.type!=='Literal'){walk(n.value,f);return}
 const p=(n.type==='BinaryExpression'&&n.operator==='+')||n.type==='TemplateLiteral'||n.type==='Literal'?parts(n):null;
 if(p&&!inPlus){const s=pat(p);if(!/<\w|<\//.test(s)&&isText(s))add(s,f);else if(/<\w/.test(s))for(const m of s.matchAll(/>([^<>]+)</g))if(isText(m[1]))add(m[1],f)}
 for(const k in n){if(k==='type'||k==='start'||k==='end')continue;const v=n[k];if(Array.isArray(v))v.forEach(x=>x&&walk(x,f,false));else if(v&&typeof v.type==='string')walk(v,f,!!p&&n.type==='BinaryExpression'&&(v.type==='BinaryExpression'||v.type==='Literal'||v.type==='TemplateLiteral')&&n.operator==='+')}}
const files=[...fs.readFileSync(A+'index.html','utf8').matchAll(/<script src="([^"]+)/g)].map(m=>m[1]).filter(f=>!/^(i18n|en|de)\.js$/.test(f));files.push('most.js');
for(const f of files)walk(acorn.parse(fs.readFileSync(A+f,'utf8'),{ecmaVersion:2023}),f);
const h=fs.readFileSync(A+'index.html','utf8').replace(/<script[\s\S]*/,'');for(const m of h.matchAll(/>([^<>]+)</g))if(/[A-Za-zÀ-ž]{3}/.test(m[1]))add(m[1],'index');for(const m of h.matchAll(/(?:aria-label|placeholder|title)="([^"]+)"/g))add(m[1],'index');
// Hlášky z Javy a C++, které se ukazují v appce
for(const s of ['Bez povolení Bluetooth pedál nenajdu.','Bluetooth teď neodpovídá. Vypni ho a zapni.','Zapni v telefonu Bluetooth.','Chybí povolení k Bluetooth.','Hledám Bluetooth MIDI pedál…','Našel jsem pedál, připojuju…','Pedál se nepodařilo připojit.','Připojeno: {0}','Odpojeno: {0}','Žádný Bluetooth MIDI pedál jsem nenašel. Je zapnutý a není připojený k jiné aplikaci?','GitHub neodpověděl ({0}). Zkus to za chvíli.','GitHub nepověděl velikost souboru. Zkus to znovu.','GitHub odpověděl nečekanou adresou.','Nejde se připojit na GitHub. Zkontroluj internet.','Nová verze má jiný podpis a přes tuhle se nenainstaluje. Zálohuj si zvuky, appku odinstaluj a novou nainstaluj ručně.','Odpověď z GitHubu nedává smysl. Zkus to za chvíli.','Soubor se nepodařilo uložit. Uvolni místo v telefonu.','Soubor se stáhl poškozený. Zkus to znovu.','Stahování se přerušilo. Zkus to znovu.','Stažení se nepovedlo ({0}). Zkus to za chvíli.','Stažený soubor není tahle appka.','Tuhle verzi už máš.','U posledního vydání chybí soubor s appkou.','Vstup nejde otevřít: {0}','Výstup nejde otevřít: {0}','Výstup se nespustil: {0}','Vstup se nespustil: {0}'])add(s,'java');
module.exports=out;if(require.main===module){const by={};for(const [s,f] of out)(by[f]??=[]).push(s);for(const f in by)console.error(f,by[f].length,by[f].join('').length);fs.writeFileSync('/tmp/texty.json',JSON.stringify([...out]))}
