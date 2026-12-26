'use strict';
// Kurz „Tóny na krku“: deset kroků, každý vysvětlí jednu souvislost a vyzkouší ji. Každé místo na krku má vlastní paměť (jak dobře ho umíš a kdy ho zopakovat).
// Vysvětlení se skládá samo z toho, co už hráč umí: k hledanému tónu se najde nejpevnější opěrný tón a cesta od něj.
let KM=load('krk',{ok:{},b:{},e:{},snd:1,ses:0});
const krSave=()=>save("krk",KM),KRN=[0,2,4,5,7,9,11],KRD=[0,1,3,7,14,30,60],KRP=(s,f)=>OPN[s-1]+f,krC=(s,f)=>KRP(s,f)%12,krNat=(s,f)=>KRN.includes(krC(s,f)),krKey=(s,f)=>s+'.'+f;
const KRB={1:'C♯/D♭',3:'D♯/E♭',6:'F♯/G♭',8:'G♯/A♭',10:'A♯/B'},krN=p=>KRB[p]||PCN[p];
const krRng=(ss,a,b,nat=1)=>ss.flatMap(s=>Array.from({length:b-a+1},(_,i)=>[s,a+i]).filter(([s,f])=>nat?krNat(s,f):!krNat(s,f)));
// ---------- souvislosti ----------
// Každá vrátí opěrné místo a větu, jak se od něj dostat k tónu na struně s, pražci f. st = krok, ve kterém se učí.
const krLinks=(s,f)=>{const L=[],n=krC(s,f),N1=krN(n),add=(k,st,a,b,t)=>{if(a>=1&&a<=6&&b>=0&&b<=21)L.push({k,st,s:a,f:b,t})},S=x=>SNM[x-1];
 if(f===0){add('nic',0,s,0,`Prázdná struna ${S(s)}. Její jméno je zároveň tenhle tón.`);if(s===1||s===6)return L}
 if(f>=12)add('dva',9,s,f-12,`Odečti dvanáct. Na pražci ${f-12} je stejné jméno: ${N1}.`);
 if(s===1)add('kraj',3,6,f,`Krajní struny se jmenují stejně. Na tlusté struně E je na pražci ${f} taky ${N1}.`);
 if(s<=4){const d=s>=3?2:3;add('okt',s>=3?5:6,s+2,f-d,`${N1} najdeš na struně ${S(s+2)}, pražec ${f-d}. Odtud o dvě struny tenčí a o ${d===2?'dva':'tři'} pražce výš.`)}
 if(s===2)add('okt3',6,5,f+2,`${N1} je i na struně A, pražec ${f+2}. Odtud o tři struny tenčí a dva pražce zpátky, jako v akordu C.`);
 if(s<=5){const d=s===2?4:5;add('uni',7,s+1,f+d,`Úplně stejný tón zní na struně ${S(s+1)}, pražec ${f+d}. O strunu tenčí je to ${d===5?'pět pražců':'čtyři pražce'} zpátky.`)}
 for(const d of [-1,1,-2,2]){const g=f+d;if(g<0||g>21||!krNat(s,g))continue;const M=krN(krC(s,g));if(Math.abs(d)===1)add('ved',krNat(s,f)?1:8,s,g,krNat(s,f)?`Na pražci ${g} je ${M}. ${M} a ${N1} jsou sousedé, leží hned vedle sebe.`:`Na pražci ${g} je ${M}. ${N1} je o půltón ${d<0?'výš':'níž'}, tedy hned vedle.`);else if(krNat(s,f))add('ved2',1,s,g,`Na pražci ${g} je ${M}. ${N1} je o dva pražce ${d<0?'výš':'níž'}, jeden mezi nimi vynecháš.`)}
 return L};
const krBox=(s,f)=>(KM.b[krKey(s,f)]||[0])[0],krMax=()=>{let m=1;for(let i=1;i<=KRK.length;i++)if(KM.ok[i])m=i+1;return Math.min(m,KRK.length)};
// Opora musí být z látky, kterou hráč zná, a čím líp ji umí, tím spíš se použije. Tečka na hmatníku je lepší opora než jiný pražec.
function krBest(s,f,n=2,lim=krMax()){const v=krLinks(s,f).map(l=>({...l,v:krBox(l.s,l.f)*2+({okt:3,kraj:4,dva:4,ved:2.5,ved2:1,okt3:2,uni:1,nic:9})[l.k]+([0,3,5,7,12].includes(l.f)?1.5:0)+(l.st===lim?2:0)-(l.st>lim?20:0)-(l.f>12?3:0)})).sort((a,b)=>b.v-a.v),o=[];for(const l of v)if(o.length<n&&(l.v>0||!o.length)&&!o.some(x=>x.k.slice(0,3)===l.k.slice(0,3)))o.push(l);return o}
// ---------- paměť ----------
function krMark(s,f,good,ms,hint){const k=krKey(s,f),b=KM.b[k]||(KM.b[k]=[0,0,0,0]),d=day();b[2]++;b[3]=Math.round(ms);if(!good){b[0]=Math.max(0,b[0]-2);b[1]=d}else if(hint||ms>7000){b[0]=Math.max(1,b[0]);b[1]=d+1}else if(b[0]<2||d>=b[1]){b[0]=Math.min(6,b[0]+1);b[1]=d+KRD[b[0]]}}
const KRALL=krRng([1,2,3,4,5,6],0,12),krPct=()=>Math.round(KRALL.reduce((a,[s,f])=>a+Math.min(4,krBox(s,f)),0)/(4*KRALL.length)*100),krDue=()=>Object.entries(KM.b).filter(([,b])=>day()>=b[1]).length;
// Z čeho chyba nejspíš vznikla. Opakuje-li se stejný druh, appka na něj upozorní.
const KRE={sous:['Zapomínáš na dva sousedy: E a F, H a C leží hned vedle sebe.',1],strh:['Struna H tě mate. Za strunou G přidej k oktávě jeden pražec.',6],str:['Pražec trefíš, ale na vedlejší struně. Před odpovědí si řekni jméno struny.',2],zrc:['Pleteš si pořadí strun. Na obrázku je nahoře tenká e a dole tlustá E, stejně jako v tabulatuře.',3],jed:['Často jsi vedle o jeden pražec. Začni od nejbližší tečky a dojdi k tónu po krocích.',2]};
function krWhy(q,a){let e='';if(a===null)return e;if(q.k==='name'||q.k==='gap'){const d=(a-q.p+12)%12;e=q.k==='gap'||((d===1||d===11)&&KRN.includes(a)&&KRN.includes(q.p))?'sous':''}else{const [s,f]=a;if(s===q.s)e=Math.abs(f-q.f)===1||Math.abs(f-q.f)===11?(s<=2&&q.k==='oct'?'strh':'jed'):'';else if(krC(7-s,f)===q.p&&7-s===q.s)e='zrc';else if(Math.abs(s-q.s)===1&&krC(q.s,f)===q.p)e='str'}if(e)KM.e[e]=(KM.e[e]||0)+1;return e}
const krTop=()=>{const [k,n]=Object.entries(KM.e).sort((a,b)=>b[1]-a[1])[0]||['',0];return n>=4?k:''};
// ---------- kreslení krku ----------
// o: a = první pražec obrázku (0 = s prázdnými strunami), n = počet pražců, dots [{s,f,t,c}], arr [{s,f,S,F}], hl [struny], tap(s,f)
function krk(o={}){const W=skW(),a=o.a||0,n=o.n||12,op=a===0?1:0,cw=(W-20)/(n+op),R=o.tap?33:25,H0=R/2+3,X=f=>20+(f-a-(op?-.5:.5))*cw,Y=s=>H0+(s-1)*R,b=el('div','ppr krk'),nx=20+op*cw,yb=Y(6)+R/2;let h=`<rect class="fb" x="${nx}" y="${Y(1)-R/2+2}" width="${n*cw}" height="${6*R-4}"/>`;
 for(let k=a+1;k<=a+n;k++)if([3,5,7,9,15,17,19,21].includes(k))h+=`<circle class="in" cx="${X(k)}" cy="${Y(3.5)}" r="5"/>`;else if(k===12)h+=`<circle class="in" cx="${X(k)}" cy="${Y(2.5)}" r="5"/><circle class="in" cx="${X(k)}" cy="${Y(4.5)}" r="5"/>`;
 for(let k=0;k<=n;k++)h+=`<path class="${op&&!k?'nut':'st'}" d="M${nx+k*cw} ${Y(1)-R/2+2}V${yb-2}"/>`;
 for(let s=1;s<=6;s++)h+=`<path class="sg${(o.hl||[]).includes(s)?' hl':''}" style="stroke-width:${.7+s*.28}" d="M20 ${Y(s)}H${W}"/><text class="ox" x="9" y="${Y(s)+4.5}">${SNM[s-1]}</text>`;
 for(let k=a+1;k<=a+n;k++)if([3,5,7,9,12,15,17,19,21].includes(k))h+=`<text class="ct" x="${X(k)}" y="${yb+13}">${k}</text>`;
 const r=Math.min(12,cw/2-1);for(const d of o.dots||[]){if(d.f<a+1-op||d.f>a+n)continue;h+=`<g class="kd ${d.c||''}"><circle cx="${X(d.f)}" cy="${Y(d.s)}" r="${d.t&&d.t.length>2?r+1:r}"/>`+(d.t?`<text x="${X(d.f)}" y="${Y(d.s)+4.5}"${d.t.length>2?' style="font-size:8.5px"':''}>${d.t}</text>`:'')+'</g>'}
 for(const q of o.arr||[]){if([q.f,q.F].some(f=>f<a+1-op||f>a+n))continue;const x1=X(q.f),y1=Y(q.s),x2=X(q.F),y2=Y(q.S),l=Math.hypot(x2-x1,y2-y1)||1,ux=(x2-x1)/l,uy=(y2-y1)/l,A=x1+ux*(r+1),B=y1+uy*(r+1),C=x2-ux*(r+3),D=y2-uy*(r+3);if(l<2*r+4)continue;h+=`<path class="ar" d="M${A} ${B}L${C} ${D}M${C-ux*7-uy*4} ${D-uy*7+ux*4}L${C} ${D}L${C-ux*7+uy*4} ${D-uy*7-ux*4}"/>`}
 b.innerHTML=`<svg viewBox="0 0 ${W} ${yb+18}">${h}<g class="kb"></g></svg>`;
 if(o.tap){const g=$('.kb',b),sv=$('svg',b),at=e=>{const q=sv.getBoundingClientRect(),x=(e.clientX-q.left)/q.width*W,y=(e.clientY-q.top)/q.height*(yb+18);return[Math.max(1,Math.min(6,Math.round((y-H0)/R)+1)),Math.max(a+1-op,Math.min(a+n,Math.floor((x-20)/cw)+a+1-op))]},sh=([s,f])=>{g.innerHTML=`<circle cx="${X(f)}" cy="${Y(s)}" r="${r+3}"/>`;if(o.now)o.now(s,f)};let dn=0;sv.style.touchAction='none';sv.onpointerdown=e=>{dn=1;try{sv.setPointerCapture(e.pointerId)}catch(x){}sh(at(e))};sv.onpointermove=e=>{if(dn)sh(at(e))};sv.onpointerup=e=>{if(!dn)return;dn=0;g.innerHTML='';o.tap(...at(e))};sv.onpointercancel=()=>{dn=0;g.innerHTML='';if(o.now)o.now(0,0)}}
 return b}
const krD=(s,f,c='',t=krN(krC(s,f)))=>({s,f,c,t}),krRow=(s,a=0,b=12)=>krRng([s],a,b).map(([s,f])=>krD(s,f)),krA=(s,f,S,F)=>({s,f,S,F}),krWin=f=>f>12?{a:11,n:10}:{};
function krPlay(s,f){if(!KM.snd)return;skSound('s-cisty');skOn();N.lesson(compileTab(parseTab(`2:${s}.${f}`),{},90),1,0,-1,0);skOnce(1500)}
// ---------- kroky ----------
// sl: výklad [text, obrázek]; set: místa, která krok přidá; k: druhy otázek
const KRK=[
 {t:'Sedm jmen a dva sousedé',g:'Pravidlo, ze kterého dopočítáš celý krk.',set:()=>[],k:['gap'],sl:[
  ['Na krku je přes sto míst, ale jen sedm jmen: **C D E F G A H**. Pak zase C. Neučíš se tedy sto věcí, ale kde se sedm jmen opakuje.',()=>({dots:krRow(6),hl:[6]})],
  ['Od jména ke jménu jsou **dva pražce**, třeba z G na A. Výjimky jsou jen dvě: **E a F** a **H a C** leží hned vedle sebe.',()=>({dots:[krD(6,0,'r'),krD(6,1,'r'),krD(6,3),krD(6,5),krD(6,7,'r'),krD(6,8,'r')],hl:[6]})],
  ['Zapamatuj si dvojice **E–F** a **H–C**. Všude jinde jeden pražec vynecháš. Kdo zná tohle a jméno prázdné struny, dojde ke každému tónu.',()=>({dots:[krD(5,2,'r'),krD(5,3,'r'),krD(5,7,'r'),krD(5,8,'r')],hl:[5]})]]},
 {t:'Struna E po tečkách',g:'Tři opěrné body, zbytek je hned vedle.',set:()=>krRng([6],0,12),k:['name','find'],sl:[
  ['Nejtlustší prázdná struna je **E**. Na tečkách **3, 5, 7** leží **G, A, H**. To jsou opěrné body, ty si zapamatuj.',()=>({dots:[krD(6,0),krD(6,3,'r'),krD(6,5,'r'),krD(6,7,'r')],hl:[6]})],
  ['**F** je hned za prázdnou strunou E a **C** hned za H. To jsou ti dva sousedé.',()=>({dots:[krD(6,0),krD(6,1,'r'),krD(6,7),krD(6,8,'r')],hl:[6]})],
  ['**D** je dva pražce za C, na desátém. Na dvojité tečce **12** je znovu **E**, krk tam začíná od začátku.',()=>({dots:[krD(6,8),krD(6,10,'r'),krD(6,12,'r')],arr:[krA(6,8,6,10)],hl:[6]})]]},
 {t:'Dvě struny za cenu jedné',g:'Tenkou e už umíš.',set:()=>krRng([1],0,12),k:['name','find'],sl:[
  ['Tenká e se jmenuje stejně jako tlustá E. Co leží na jedné, leží na stejném pražci i na druhé, jen o dvě oktávy výš.',()=>({dots:[krD(6,3),krD(1,3,'r'),krD(6,8),krD(1,8,'r')],arr:[krA(6,3,1,3),krA(6,8,1,8)],hl:[1,6]})]]},
 {t:'Struna A po tečkách',g:'C, D, E na stejných třech tečkách.',set:()=>krRng([5],0,12),k:['name','find'],sl:[
  ['Na tečkách **3, 5, 7** leží **C, D, E**. Na struně E tam jsou G, A, H. Šest opěrných bodů drží celou spodní půlku krku.',()=>({dots:[krD(5,3,'r'),krD(5,5,'r'),krD(5,7,'r'),krD(6,3),krD(6,5),krD(6,7)],hl:[5]})],
  ['Sousedé zase pomůžou: **H** je hned před C, **F** hned za E.',()=>({dots:[krD(5,2,'r'),krD(5,3),krD(5,7),krD(5,8,'r')],hl:[5]})],
  ['**G** je na desátém pražci, **A** na dvanáctém. Od strun E a A se staví power akordy, proto se učí jako první.',()=>({dots:[krD(5,8),krD(5,10,'r'),krD(5,12,'r')],arr:[krA(5,8,5,10)],hl:[5]})]]},
 {t:'Oktáva přes strunu',g:'Struny D a G přečteš ze strun E a A.',set:()=>krRng([3,4],0,12),k:['oct','name','find'],sl:[
  ['Stejné jméno leží **o dvě struny tenčí a dva pražce výš**. Z G na struně E se dostaneš na G na struně D.',()=>({dots:[krD(6,3),krD(4,5,'r')],arr:[krA(6,3,4,5)]})],
  ['Ze struny A to vede na strunu G. C na třetím pražci, C na pátém. Je to pořád stejný tvar.',()=>({dots:[krD(5,3),krD(3,5,'r'),krD(5,5),krD(3,7,'r')],arr:[krA(5,3,3,5),krA(5,5,3,7)]})],
  ['Struny D a G se tedy neučíš zvlášť. Podívej se o dvě struny tlustší a dva pražce zpátky a přečti jméno, které už znáš.',()=>({dots:[krD(4,7,'r'),krD(6,5),krD(3,9,'r'),krD(5,7)],arr:[krA(4,7,6,5),krA(3,9,5,7)]})]]},
 {t:'Struna H je posunutá',g:'Proč se tvar za strunou G změní.',set:()=>krRng([2],0,12),k:['oct','name','find'],sl:[
  ['Struny jsou od sebe naladěné po pěti pražcích. Jen mezi **G a H** jsou čtyři. Co přejde za strunu G, posune se proto o pražec výš.',()=>({dots:[krD(3,4,'r'),krD(2,0,'r')],arr:[krA(3,4,2,0)],hl:[2,3]})],
  ['Oktáva ze struny D na strunu H je proto o dvě struny a **tři** pražce výš. Ze struny G na tenkou e taky.',()=>({dots:[krD(4,5),krD(2,8,'r'),krD(3,5),krD(1,8,'r')],arr:[krA(4,5,2,8),krA(3,5,1,8)]})],
  ['Druhá cesta vede ze struny A: o tři struny tenčí a **dva pražce zpátky**. Ten tvar znáš z akordu C.',()=>({dots:[krD(5,3),krD(2,1,'r'),krD(5,5),krD(2,3,'r')],arr:[krA(5,3,2,1),krA(5,5,2,3)]})]]},
 {t:'Pátý pražec',g:'Jeden tón na víc místech.',set:()=>[[5,0],[4,0],[3,0],[1,0],[5,5],[4,5],[3,5],[2,5],[1,5],[4,2],[3,2],[2,1],[2,3],[1,3],[4,7],[3,7]].filter(([s,f])=>krNat(s,f)),k:['same'],sl:[
  ['Na pátém pražci zní **úplně stejný tón** jako prázdná vedlejší tenčí struna. Podle toho se ladí po sluchu. Jen na struně G je to čtvrtý pražec.',()=>({dots:[krD(6,5),krD(5,0,'r'),krD(5,5),krD(4,0,'r'),krD(4,5),krD(3,0,'r'),krD(3,4),krD(2,0,'r'),krD(2,5),krD(1,0,'r')],arr:[krA(6,5,5,0),krA(3,4,2,0)]})],
  ['Platí to po celém krku: o strunu tenčí a **pět pražců zpátky**, mezi G a H **čtyři**.',()=>({dots:[krD(6,8),krD(5,3,'r'),krD(3,9),krD(2,5,'r')],arr:[krA(6,8,5,3),krA(3,9,2,5)]})],
  ['Proto jde jedna melodie zahrát na několika místech. Vybereš si to, kde se líp hraje a hezčí to zní.',()=>({dots:[krD(5,10),krD(4,5),krD(3,0)],arr:[krA(5,10,4,5),krA(4,5,3,0)]})]]},
 {t:'Křížky a béčka',g:'Pět tónů mezi jmény.',set:()=>krRng([5,6],1,12,0),k:['name','find'],sl:[
  ['Kde se mezi jmény vynechává pražec, leží ještě jeden tón. Má dvě jména: **C♯** je zvýšené C, **D♭** snížené D. Je to stejné místo.',()=>({dots:[krD(5,3),krD(5,4,'r'),krD(5,5)],hl:[5]})],
  ['Nic nového se neučíš. Najdi souseda, kterého znáš, a posuň se o jeden pražec: **♯** nahoru, **♭** dolů.',()=>({dots:[krD(6,3),krD(6,4,'r'),krD(6,5),krD(6,6,'r'),krD(6,7)],hl:[6]})],
  ['Česká zvláštnost: snížené H se jmenuje **B**. V anglických tabulaturách a videích ale B znamená naše H.',()=>({dots:[krD(5,1,'r','B'),krD(5,2)],hl:[5]})]]},
 {t:'Za dvanáctým pražcem',g:'Druhá půlka krku zadarmo.',set:()=>krRng([1,2,3,4,5,6],13,20),k:['name','find'],sl:[
  ['Na dvanáctém pražci začíná krk znovu. Od čísla pražce **odečti dvanáct** a přečti jméno, které znáš.',()=>({a:11,n:10,dots:[krD(6,15,'r'),krD(6,17,'r'),krD(6,19,'r')],hl:[6]})],
  ['Tečky **15, 17, 19** jsou totéž co 3, 5, 7. Na struně E tedy G, A, H a na struně A zase C, D, E.',()=>({a:11,n:10,dots:[krD(6,15),krD(6,17),krD(6,19),krD(5,15,'r'),krD(5,17,'r'),krD(5,19,'r')],hl:[5,6]})]]},
 {t:'Celý krk najednou',g:'Jeden tón na všech strunách.',set:()=>KRALL,k:['all','oct','name','find'],sl:[
  ['Každé jméno je do dvanáctého pražce na každé struně jednou. Šest míst na tón. Spojíš je oktávami do řetězu.',()=>({dots:[5,4,3,2,1,6].map(s=>krD(s,[8,1,5,10,3,8][s-1],'r'))})],
  ['První řetěz: struna **E, D, H**. Dva pražce, pak tři. Tady je to G.',()=>({dots:[krD(6,3),krD(4,5,'r'),krD(2,8,'r')],arr:[krA(6,3,4,5),krA(4,5,2,8)]})],
  ['Druhý řetěz: struna **A, G, e**. Taky dva pražce, pak tři. Tady je to C. Dva řetězy a máš všech šest strun.',()=>({dots:[krD(5,3),krD(3,5,'r'),krD(1,8,'r')],arr:[krA(5,3,3,5),krA(3,5,1,8)]})]]}];
const KRSN=[];const krSet=i=>KRSN[i]||(KRSN[i]=KRK[i-1].set());
// ---------- otázky ----------
const krRnd=a=>a[Math.floor(Math.random()*a.length)];
function krMk(k,s,f){const p=krC(s,f),q={k,s,f,p};if(k==='oct'){const c=krLinks(s,f).filter(l=>(l.k==='okt'||l.k==='okt3')&&l.f<=12&&l.st<=krMax());if(!c.length)return krMk('find',s,f);q.a=krRnd(c)}if(k==='same'){const c=krLinks(s,f).filter(l=>l.k==='uni'&&l.f<=12);if(!c.length)return krMk('find',s,f);q.a=c[0]}return q}
function krGap(){const i=Math.floor(Math.random()*7),near=Math.random()<.45,j=near?krRnd([2,6]):i,a=KRN[j],b=KRN[(j+1)%7],d=(b-a+12)%12;return Math.random()<.5?{k:'gap',m:'kolik',a,b,p:d}:{k:'gap',m:'dal',a,d,p:b}}
// Zkouška kroku: tři čtvrtiny nové látky, zbytek z dřívějška. Trénink: nejdřív co je na řadě a co nejde, promíchané.
function krQs(i,n){const o=[],st=i?KRK[i-1]:null;let last='';const kinds=(s,f)=>{const m=krMax(),k=['name','find','find'];if(s<=4&&f<=12&&m>=(s>=3?5:6))k.push('oct');if(m>=7&&s<=5&&f<=7&&krNat(s,f))k.push('same');return k},
  put=(s,f,k)=>{if(krKey(s,f)===last)return false;last=krKey(s,f);o.push(krMk(k,s,f));return true};
 if(i===1){while(o.length<n){const q=krGap();if(!o.length||JSON.stringify(q)!==JSON.stringify(o[o.length-1]))o.push(q)}return o}
 if(i){const nw=krSet(i),old=[];for(let j=2;j<i;j++)old.push(...krSet(j));let bag=[];for(let c=0;c<400&&o.length<n;c++){const no=!old.length||o.length%4!==3;if(st.k.includes('all')&&(o.length===2||o.length===6||o.length===10)){o.push({k:'all',p:krRnd(KRN)});last='';continue}if(no){if(!bag.length)bag=nw.slice().sort(()=>Math.random()-.5);const [s,f]=bag.pop();put(s,f,st.k.filter(k=>k!=='all')[o.length%st.k.filter(k=>k!=='all').length])}else{const [s,f]=krRnd(old);put(s,f,krRnd(kinds(s,f)))}}return o}
 const all=[],d=day(),sn=new Set();for(let j=2;j<=krMax();j++)if(KM.ok[j])for(const x of krSet(j))if(!sn.has(krKey(...x))){sn.add(krKey(...x));all.push(x)}
 const sc=all.map(([s,f])=>{const b=KM.b[krKey(s,f)];return{s,f,v:(!b?2.2:d>=b[1]?4-b[0]*.4+(b[0]<2?1:0):.3)+Math.random()*1.8}}).sort((a,b)=>b.v-a.v),top=sc.slice(0,Math.max(6,Math.ceil(n*.7)));for(let c=0;c<600&&o.length<n;c++){const x=o.length%5===4?krRnd(sc):top[c%top.length];put(x.s,x.f,krRnd(kinds(x.s,x.f)))}return o}
// ---------- běh ----------
// i = krok (zkouška) nebo 0 (trénink). Špatná odpověď se vysvětlí a otázka se za chvíli vrátí.
function krRun(i,n){const Q=krQs(i,n),R={n:0,ok:0,ms:0,bad:[],t:n,up:0,i};let j=0,nx=0;const pct0=krPct();
 skShow(i?'Zkouška: '+KRK[i-1].t:'Trénink tónů',()=>{const w=el('div','kr');
  const end=()=>{skT=null;KM.ses++;const good=R.ok,pass=i&&good>=Math.ceil(n*.8);if(pass)KM.ok[i]=1;krSave();const av=good?R.ms/good/1000:0,o=[el('div','big cn',`${good} z ${R.n}`),el('p','ctr',good?`Průměrná odpověď ${av.toFixed(1).replace('.',',')} s`:'')];
   o.push(par(i?pass?i===KRK.length?'Hotovo, znáš celý krk. Teď stačí krátký trénink, appka ti sama vrátí, co bys mohl zapomenout.':'Krok máš hotový. Tóny z něj se ti budou vracet v tréninku, aby zůstaly.':`Na splnění potřebuješ ${Math.ceil(n*.8)}. Projdi si znovu výklad, nebo to zkus hned.`:`Krk umíš na ${krPct()} %${krPct()>pct0?`, před tréninkem to bylo ${pct0} %`:''}.`,'ctr'));
   if(good&&av>4)o.push(par('Správně, ale počítáš. Cíl je odpověď do tří vteřin, to přijde opakováním.','ctr'));
   if(R.bad.length){const u=[...new Map(R.bad.map(q=>[krKey(q.s,q.f),q])).values()].slice(0,8);o.push(h3('Tohle ještě sedí volně'),krk({dots:u.filter(q=>q.f<=12).map(q=>krD(q.s,q.f,'x'))}))}
   const e=krTop();if(e)o.push(h3('Co se ti plete'),par(KRE[e][0]),bt('Zopakovat výklad',()=>{KM.e[e]=0;krSave();skV.pop();krStep(KRE[e][1])},'btn w'));
   const rw=el('div','row');rw.append(bt(i&&!pass?'Zkusit znovu':'Ještě jednou',()=>{skV.pop();krRun(i,n)}));if(i&&pass&&i<KRK.length)rw.append(bt('Další krok',()=>{skV.pop();krStep(i+1)},'btn pri'));else rw.append(bt('Hotovo',()=>skBack(),'btn pri'));o.push(rw);w.replaceChildren(...o);w.done=R};
  const ask=()=>{if(skT&&skT.off)skT.off();if(j>=Q.length)return end();const q=Q[j],t0=Date.now(),pr=el('div','kpb'),top=el('div','goal2 cn'),box=el('div','kx'),msg=el('div','pm0'),bar=el('i'),ft=el('div','row');bar.style.width=j/Q.length*100+'%';pr.append(bar);let hint=0,fin=0,nk=null;const wn=q.f===undefined?{}:krWin(q.f);
   const draw=(d=[],arr=[],o={})=>{const m=krk({...wn,dots:d,arr,...o});if(nk)nk.replaceWith(m);nk=m;return m};
   const next=()=>{if(!w.isConnected||nx!==j)return;nx=++j;ask()};
   const done=(good,a,note)=>{if(fin)return;fin=1;const ms=Math.min(20000,Date.now()-t0);if(skT&&skT.off)skT.off();ft.style.visibility='hidden';if(!q.re){R.n++;if(good){R.ok++;R.ms+=ms}}if(q.s&&(!q.re||!good))krMark(q.s,q.f,good,ms,hint);if(!good){if(q.s)R.bad.push(q);const e=krWhy(q,a),r=Object.assign({},q,{re:1});if(!i)Q.splice(Math.min(Q.length,j+3),0,r);else if(!q.re)Q.push(r);q.e=e}krSave();
    if(good){N.tick();msg.replaceChildren(el('p','okk ctr',hint?'Správně, s oporou.':ms<3000&&q.k!=='all'?'Správně a rychle.':'Správně.'));if(q.s&&!(guitar()&&q.k!=='name'))krPlay(q.s,q.f);setTimeout(next,note?1100:750)}
    else{const nds=krExpl(q);msg.replaceChildren(...nds);if(q.s){const l=krBest(q.s,q.f,1)[0];draw([...(q.k!=='name'&&Array.isArray(a)&&krC(...a)!==q.p?[krD(a[0],a[1],'x')]:[]),...(l&&l.k!=='nic'?[krD(l.s,l.f)]:[]),krD(q.s,q.f,'g')],l&&l.k!=='nic'?[krA(l.s,l.f,q.s,q.f)]:[]);krPlay(q.s,q.f)}msg.append(bt('Rozumím, dál',next,'btn pri w'));msg.scrollIntoView&&msg.scrollIntoView({block:'nearest'})}};
   // tlačítka se jmény
   const names=(acc)=>{const g=el('div','kjm');if(acc){const u=el('div','kn2');for(const p of [1,3,6,8,10])u.append(nb(p));g.append(u)}const d=el('div','kn7');for(const p of KRN)d.append(nb(p));g.append(d);return g},nb=p=>bt(krN(p),e=>{if(fin)return;e.currentTarget.classList.add(p===q.p?'gd':'bd2');if(p!==q.p){const c=[...e.currentTarget.closest('.kjm').querySelectorAll('button')].find(b=>b.p===q.p);if(c)c.classList.add('gd')}done(p===q.p,p)},'cn'),mk=(p,b)=>{b.p=p;return b};
   const fixP=g=>{const b=[...g.querySelectorAll('button')],ps=b.length>7?[1,3,6,8,10,...KRN]:KRN;b.forEach((x,k)=>mk(ps[k],x));return g};
   const nm=krN(q.p),S=s=>SNM[s-1],now=(s,f)=>{sub.textContent=s?`struna ${S(s)}, pražec ${f}`:''},sub=el('p','ctr ksb','');
   const tapQ=(dots,chk,arr=[])=>{draw(dots,arr,{tap:(s,f)=>{sub.textContent='';if(fin)return;const g=chk(s,f);if(g)draw([...dots,krD(s,f,'g')],arr);done(g,[s,f])},now});box.append(nk,sub);if(guitar())krHear(q,(g,a)=>{if(fin)return;if(g)draw([...dots,krD(q.s,q.f,'g')],arr);done(g,a,1)},sub,()=>fin)};
   if(q.k==='gap'){if(q.m==='kolik'){top.textContent=`O kolik pražců výš je ${krN(q.b)} než ${krN(q.a)}?`;const g=el('div','kn7 two');for(const d of [1,2])g.append(bt(d===1?'O jeden':'O dva',e=>{if(fin)return;e.currentTarget.classList.add(d===q.p?'gd':'bd2');done(d===q.p,d)},'cn'));box.append(g)}else{top.textContent=q.d===1?`Co leží hned za ${krN(q.a)}?`:`Co je o dva pražce výš než ${krN(q.a)}?`;box.append(fixP(names(0)))}}
   else if(q.k==='name'){top.textContent='Jak se jmenuje tenhle tón?';draw([krD(q.s,q.f,'q','?')]);box.append(nk,fixP(names(!krNat(q.s,q.f)||Math.random()<.3&&krMax()>=8)))}
   else if(q.k==='find'){top.textContent=`Kde je ${nm} na struně ${S(q.s)}?`;tapQ([],(s,f)=>s===q.s&&krC(s,f)===q.p)}
   else if(q.k==='oct'){top.textContent=`Tohle je ${nm}. Najdi ${nm} na struně ${S(q.s)}.`;tapQ([krD(q.a.s,q.a.f)],(s,f)=>s===q.s&&krC(s,f)===q.p)}
   else if(q.k==='same'){top.textContent=`Kde na struně ${S(q.s)} zní úplně stejný tón?`;tapQ([krD(q.a.s,q.a.f)],(s,f)=>KRP(s,f)===KRP(q.s,q.f)&&s===q.s)}
   else{top.textContent=`Najdi všechna ${nm}, na každé struně jedno.`;const got=[];let er=0;const u=el('p','ctr','0 z 6'),dr=x=>{draw([...got.map(([s,f])=>krD(s,f,'g')),...(x?[krD(x[0],x[1],'x')]:[])],[],{tap:(s,f)=>{if(fin)return;if(krC(s,f)===q.p){if(!got.some(g=>g[0]===s))got.push([s,f]);dr();krPlay(s,f)}else{er++;dr([s,f])}u.textContent=er?`${got.length} z 6, chyb ${er}`:`${got.length} z 6`;if(got.length===6)done(er<=1,[0,0],1);else if(er>3)done(false,null)},now})};dr();box.append(nk,u,sub)}
   if(!i&&q.s){const h=bt('Ukaž oporu',()=>{if(fin)return;hint=1;h.disabled=true;const l=krBest(q.s,q.f,1)[0];if(!l)return;if(q.k!=='name')return msg.replaceChildren(par(l.t));const nb0=l.k.startsWith('ved');msg.replaceChildren(par(l.k==='nic'?'Je to prázdná struna.':nb0?`Na pražci ${l.f} je ${krN(krC(l.s,l.f))}. Odtud už to dojdeš.`:`Stejné jméno má struna ${S(l.s)}, pražec ${l.f}. To už znáš.`));if(l.k!=='nic')draw([krD(l.s,l.f,'',nb0?undefined:'?'),krD(q.s,q.f,'q','?')],[krA(l.s,l.f,q.s,q.f)])},'btn');ft.append(h)}ft.append(bt('Nevím',()=>{if(!fin)done(false,null)},'btn'));
   w.replaceChildren(pr,top,box,msg,ft)};
  nx=j;ask();return w})}
// Odpověď zahraná na kytaru: rozhoduje přesná výška tónu, na které struně zazněl, se poznat nedá
function krHear(q,cb,sub,fin){skSound('s-cisty');skOn();skHear();const want=KRP(q.s,q.f),alt=[want,...(q.k==='same'?[]:q.f===0?[want+12]:q.f===12?[want-12]:[])];let h=0,lm=0,old=0,t=0;const p0=N.pitch();if(p0)old=Math.round(69+12*Math.log2(p0/440));const iv=setInterval(()=>{if(fin())return;const p=N.pitch();if(!p){h=0;old=0;return}const x=69+12*Math.log2(p/440),m=Math.round(x);if(Math.abs(x-m)>.4||m===old){h=0;return}if(m===lm)h++;else{h=1;lm=m}if(alt.includes(m)&&h>2)cb(true,[q.s,q.f]);else if(h===7){old=m;if(++t>=3)cb(false,[q.s,Math.max(0,m-OPN[q.s-1])]);else sub.textContent=m%12===q.p?`${noteN(m)} je to správné, ale na jiném místě. Hledej na struně ${SNM[q.s-1]}.`:`Slyším ${noteN(m)}. Zkus ${m<want?'výš':'níž'}.`}},60);sub.textContent='Zahraj to, nebo klepni.';skT={off(){clearInterval(iv);skT=null}}}
// Vysvětlení po chybě
function krExpl(q){const o=[];if(q.k==='gap'){const nb=q.m==='kolik'?q.p===1:q.d===1,A=krN(q.a),B=krN(q.m==='kolik'?q.b:q.p);o.push(par(nb?`Z ${A} na ${B} je to **jeden pražec**. Je to jedna ze dvou sousedních dvojic E–F a H–C.`:`Z ${A} na ${B} jsou to **dva pražce**. Hned vedle sebe leží jen E–F a H–C.`))}
 else if(q.k==='all'){const f=[1,2,3,4,5,6].map(s=>krRng([s],0,12).find(x=>krC(...x)===q.p));o.push(par(`Takhle leží všechna ${krN(q.p)}. Spoj je po oktávách: struny E, D, H a struny A, G, e.`),krk({dots:f.map(([s,x])=>krD(s,x,'g'))}))}
 else{o.push(el('p','ctr',`Struna ${SNM[q.s-1]}, pražec ${q.f}: ${krN(q.p)}`));for(const l of krBest(q.s,q.f,2))o.push(par(l.t));if(q.e&&KM.e[q.e]%3===0)o.push(par(KRE[q.e][0],'ktp'))}return o}
// ---------- výklad kroku ----------
function krStep(i){const s=KRK[i-1];let n=0;skShow(`${i}. ${T(s.t)}`,()=>{const w=el('div','kr'),dr=()=>{const [t,f]=s.sl[n],o=f(),d=el('div','kst'),last=n===s.sl.length-1;s.sl.forEach((_,k)=>d.append(el('i',k===n?'on':'')));const rw=el('div','row');rw.append(bt('Zpět',()=>n?(n--,dr()):skBack()),bt(last?'Vyzkoušet':'Dál',()=>{if(last){skV.pop();krRun(i,12)}else{n++;dr()}},'btn pri'));const m=krk({...o,tap:(a,b)=>{const p=$('.ksb',w);p.textContent=`${krN(krC(a,b))}, struna ${SNM[a-1]}, pražec ${b}`;krPlay(a,b)}}),x=par(t,'goal');w.replaceChildren(d,m,el('p','ctr ksb','Klepni kamkoli a uslyšíš tón.'),x,rw)};dr();return w})}
// ---------- průzkumník ----------
function krFree(){let c=[5,3],p=null;skShow('Prozkoumat krk',()=>{const w=el('div','kr'),dr=()=>{const pc=p===null?krC(...c):p,al=[1,2,3,4,5,6].flatMap(s=>Array.from({length:13},(_,f)=>[s,f]).filter(([s,f])=>krC(s,f)===pc)),L=p===null?krBest(c[0],c[1],4,99).filter(l=>l.f<=12):[],o=[krk({dots:[...al.map(([s,f])=>krD(s,f,p===null&&s===c[0]&&f===c[1]?'g':'')),...L.filter(l=>krC(l.s,l.f)!==pc).map(l=>krD(l.s,l.f,'l'))],arr:p===null?L.filter(l=>l.k!=='nic').map(l=>krA(l.s,l.f,c[0],c[1])):[],tap:(s,f)=>{c=[s,f];p=null;krPlay(s,f);dr()}})];
  if(p===null){o.push(el('div','goal2 cn',`${krN(pc)}, struna ${SNM[c[0]-1]}, pražec ${c[1]}`),...L.map(l=>par(l.t)))}else o.push(el('div','goal2 cn',`Všechna ${krN(pc)}`),par('Spoj si je po oktávách: struny E, D, H a struny A, G, e. Klepni na kterékoli a uvidíš, jak k němu vedou cesty.'));
  w.replaceChildren(...o,h3('Ukázat všechny'),chips(Array.from({length:12},(_,k)=>[krN(k),k]),p,v=>{p=v;dr()}))};dr();return w})}
// ---------- úvodní obrazovka ----------
function krHome(){skShow('Tóny na krku',()=>{const m=krMax(),all=KRK.every((_,i)=>KM.ok[i+1]),pc=krPct(),o=[],any=Object.keys(KM.ok).length>1,seen=[];for(let j=2;j<=KRK.length;j++)if(KM.ok[j]||krSet(j).some(x=>KM.b[krKey(...x)]))for(const x of krSet(j))if(x[1]<=12&&krNat(...x)&&!seen.some(y=>y[0]===x[0]&&y[1]===x[1]))seen.push(x);
 o.push(krk({dots:seen.map(([s,f])=>{const b=krBox(s,f);return krD(s,f,b>=4?'h3':b>=2?'h2':b?'h1':'h0')})}));
 if(seen.length){const l=el('p','klg');for(const [c,t] of [['h0','nové'],['h1','váhavě'],['h2','umíš'],['h3','natrvalo']]){const x=el('span');x.append(el('i',c),t);l.append(x)}o.push(l,el('p','ctr',`Umíš ${pc} % krku`))}
 else o.push(par('Deset krátkých kroků. Každý ti ukáže jednu souvislost, díky které se zbytek krku nemusíš učit nazpaměť, a hned tě z ní vyzkouší.'));
 if(!all)o.push(bt(`${any||KM.ok[1]?'Pokračovat':'Začít'}: ${KRK[m-1].t}`,()=>krStep(m),'btn pri w'));
 if(any){const d=krDue();o.push(bt('Trénink, 20 otázek',()=>krRun(0,20),'btn w'+(all?' pri':'')),el('p','ctr fine',d?`Na zopakování čeká ${d} ${d===1?'místo':d<5?'místa':'míst'}.`:'Dnes nic nečeká, trénink procvičí nejslabší místa.'))}
 const e=krTop();if(e){const x=el('div','ktp');x.append(par(KRE[e][0]),bt('Zopakovat výklad',()=>{KM.e[e]=0;krSave();krStep(KRE[e][1])},'btn w'));o.push(x)}
 o.push(bt('Prozkoumat krk',krFree,'btn w'),h3('Kroky'));
 KRK.forEach((s,i)=>{const b=bt('',()=>krStep(i+1),'lr'+(KM.ok[i+1]?' ok':'')),z=el('span');z.append(el('b','',`${i+1}. ${T(s.t)}`),el('small','',s.g));b.append(el('i','',KM.ok[i+1]?'✓':''),z);o.push(b)});
 o.push(tabs([['Tóny hrát',1],['Potichu',0]],KM.snd?1:0,v=>{KM.snd=v;krSave();skDraw()},2),par(guitar()?'Kytaru slyším. Na otázky „kde je“ můžeš odpovídat hraním.':'S připojenou kytarou můžeš na otázky „kde je“ odpovídat hraním.','fine'));return o})}
const neckTool=()=>Object.keys(KM.ok).length>1&&plan?krRun(0,20):krHome();
