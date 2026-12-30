'use strict';
// Jazyky. Texty v kódu jsou česky a slouží zároveň jako klíče slovníku (en.js, de.js). Překládá se až při zobrazení:
// T() přeloží text nebo vzor s proměnnou částí {0}, hlídač stránky přeloží všechno, co se v ní objeví.
// Verze pro počítač má část textů jinou (pc-cs.js, pc-en.js, pc-de.js). Platí to i pro tablet, který počítač ovládá.
const PC=typeof PCB!=='undefined'||typeof DST!=='undefined'&&!!DST.pc;
const RM=typeof DST!=='undefined';   // vzdálené ovládání: tahle stránka běží na tabletu (dalka.js)
const LANGS={cs:'Čeština',en:'English',de:'Deutsch'};
const LNG=(()=>{let l='';try{if(typeof DST!=='undefined')l=localStorage.getItem('lang')||'';if(!LANGS[l])l=JSON.parse(window.A.load('lang')||'""')}catch(e){}if(LANGS[l])return l;const s=(navigator.language||'cs').slice(0,2).toLowerCase();return s==='cs'||s==='sk'?'cs':s==='de'?'de':'en'})();
document.documentElement.lang=LNG;
let DICT=null,TPAT=null;const dict=o=>{DICT={...DICT,...o}},TC=new Map();
// Česky a německy H, anglicky B; české a německé B je anglicky B♭. Platí jen pro texty složené ze samých tónů a akordů.
const NOTY=/^(?:[A-Ha-h][♯♭]?(?:maj|min|dim|aug|sus|add|m|°|\d)*(?:\/[A-H][♯♭]?)?(?:[\s,–+·-]+|$))+$/,noty=m=>LNG==='en'&&/[HB]/.test(m)&&NOTY.test(m)?m.replace(/B(?!♭)/g,'B♭').replace(/H/g,'B'):'';
const cis=m=>LNG==='en'&&/^[^A-Za-zÀ-ž]*\d,\d+ ?(?:k?Hz|m?s|dB|%|m|V)?$/.test(m)?m.replace(/(\d),(\d)/g,'$1.$2'):m;
function trl(m,d){m=m.replace(/\u2060/g,'');if(Object.hasOwn(DICT,m))return DICT[m];if(m.includes('\n'))return m.split('\n').map(x=>x&&trl(x,d)).join('\n');if(LNG==='cs'&&!/[Tt]elefon|mobil|Android|USB/.test(m))return m;const q=m.split(' a ');if(LNG!=='cs'&&q.length===2&&q.every(x=>NOTY.test(x)))return q.map(x=>noty(x)||x).join(LNG==='de'?' und ':' and ');if(d>6||!/[A-Za-zÀ-ž]{2}/.test(m)||/^[-+−]?[\d.,]+ [A-Za-z]{1,3}$/.test(m))return noty(m)||cis(m);
 TPAT??=Object.keys(DICT).filter(k=>k.includes('{0}')).map(k=>{const p=k.split(/\{\d+\}/);return{k,p,n:p.join('').length,re:new RegExp('^'+p.map(x=>x.replace(/[.*+?^${}()|[\]\\]/g,'\\$&')).join('([\\s\\S]*?)')+'$')}}).sort((a,b)=>b.n-a.n);
 for(const q of TPAT){if(m.length<q.n||!m.startsWith(q.p[0])||!m.endsWith(q.p[q.p.length-1]))continue;const g=q.re.exec(m);if(g)return DICT[q.k].replace(/\{(\d+)\}/g,(_,i)=>{const x=g[+i+1]??'',t=x.trim();return t?x.replace(t,()=>trl(t,d+1)):x})}
 const e=noty(m);if(e)return e;
 // výčty a dvojice krátkých textů: „Delay, vypnuto“, „Krk: zapnutí“
 if(m.length<90)for(const x of ['  ',' – ',' + ',': ',', '])if(m.includes(x))return m.split(x).map(y=>y&&trl(y,d+1)).join(x);
 if(window.TMISS)TMISS(m);return m}
// Hotový překlad vložený přímo z kódu označí, aby ho hlídač nepřekládal podruhé
const TX=s=>{const n=document.createTextNode(s);n._o=s;return n};
function T(s){if(!DICT||typeof s!=='string')return s;let r=TC.get(s);if(r!==undefined)return r;const m=s.trim();r=m?s.replace(m,()=>trl(m,0)):s;if(TC.size>5000)TC.clear();TC.set(s,r);return r}
if(PC||LNG!=='cs'){document.write((LNG==='cs'?'':`<script src="${LNG}.js"><\/script>`)+(PC?`<script src="pc-${LNG}.js"><\/script>`:''));
 const AT=['aria-label','placeholder','title'],no=e=>e&&e.closest('[translate=no],script,style'),node=n=>{if(n._o===n.data)return;const t=T(n.data);if(t!==n.data&&!no(n.parentElement)){n._o=t;n.data=t}},at=e=>{for(const k of AT){const v=e.getAttribute(k);if(v&&e['_'+k]!==v){const t=T(v);if(t!==v){e['_'+k]=t;e.setAttribute(k,t)}}}},
 sub=r=>{if(r.nodeType===3)return node(r);if(r.nodeType!==1)return;at(r);const w=document.createTreeWalker(r,NodeFilter.SHOW_TEXT|NodeFilter.SHOW_ELEMENT);let n;while(n=w.nextNode())n.nodeType===3?node(n):at(n)};
 new MutationObserver(l=>{for(const m of l)if(m.type==='childList')m.addedNodes.forEach(sub);else if(m.type==='characterData')node(m.target);else at(m.target)}).observe(document.documentElement,{childList:true,subtree:true,characterData:true,attributes:true,attributeFilter:AT});addEventListener('DOMContentLoaded',()=>sub(document.body))}
