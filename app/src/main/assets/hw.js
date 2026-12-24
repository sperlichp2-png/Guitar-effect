// Doporučené vybavení: co koupit, proč a za kolik. Odškrtnuté věci si appka pamatuje. Ceny jsou z e-shopů ke dni HWD.
const HWD='24. 12. 2026';
// id, název, proč, cena, obchod, odkaz; own = máš od začátku, alt = náhrada, do součtu se nepočítá
const HW=[['Základ sestavy','',[
 {id:'tel',n:'Telefon Poco M6 Pro',w:'Počítá zvuk a posílá ho do karty.',own:1},
 {id:'katana',n:'Boss Katana 100, první generace',w:'Má vzadu smyčku SEND/RETURN. Do RETURN jde zvuk z karty.',own:1},
 {id:'karta',n:'Behringer UMC202HD',w:'Zvuková karta mezi kytarou a telefonem. Objednaná.',own:1}]],
['Aby to hrálo','Bez těchhle věcí nezahraješ.',[
 {id:'usb',n:'Kabel USB-C na USB-B, 1,5 m',w:'Z telefonu do karty. Kabel z krabice má druhý konec USB-A, do telefonu nepasuje.',c:129,s:'Alza',u:'https://www.alza.cz/?dq=6684744'},
 {id:'kab1',n:'Kytarový kabel 6,3 mm, 3 m',w:'Z kytary do INPUT 1. Jestli ho máš, odškrtni.',c:107,s:'Thomann',u:'https://www.thomann.de/cz/cordial_ei_3_pp_elements.htm'},
 {id:'kab2',n:'Druhý kytarový kabel 6,3 mm',w:'Z karty do RETURN na Kataně.',c:107,s:'Thomann',u:'https://www.thomann.de/cz/cordial_ei_3_pp_elements.htm'},
 {id:'red',n:'Redukce Hama 3,5 na 6,3 mm',w:'Pro sluchátka s malým konektorem do velké zdířky PHONES.',c:60,s:'Datart',u:'https://www.datart.cz/redukce-hama-jack-3-5-mm-6-3-mm-stereo-205194-cerna.html'},
 {id:'slu',n:'Superlux HD-681 B',w:'Levná drátová sluchátka, když žádná nemáš. Redukci mají v balení.',c:539,s:'Thomann',u:'https://www.thomann.cz/superlux_hd681_b.htm',alt:1}]],
['Ovládání nohou','Přepínání zvuků, kvákadlo a hlasitost.',[
 {id:'choc',n:'M-VAVE Chocolate Plus',w:'Čtyři tlačítka, Bluetooth a vlastní baterie. Neblokuje USB telefonu.',c:1088,s:'Allegro',u:'https://allegro.cz/produkt/m-vave-chocolate-plus-bezdratovy-midi-pedalovy-ovladac-13b16a17-2b1b-4202-87ab-8bf890f29f2d?offerId=19149239967'},
 {id:'exp',n:'M-Audio EX-P',w:'Expresní pedál na kvákadlo a hlasitost. Zapojuje se do přepínače.',c:369,s:'Thomann',u:'https://www.thomann.de/cz/maudio_expression_pedal.htm'},
 {id:'red2',n:'Redukce GoGEN 6,3 na 3,5 mm stereo',w:'Chocolate Plus má malou zdířku, EX-P velký konektor. Musí být stereo.',c:49,s:'Datart',u:'https://www.datart.cz/redukce-gogen-3-5mm-6-3mm-jack-stereo-cerna-jackmf02.html'},
 {id:'drz',n:'Držák telefonu K&M 19761',w:'Chytne se na tyč mikrofonního stojanu, displej pak máš před očima.',c:349,s:'Thomann',u:'https://www.thomann.cz/km_19761_smartphone_holder.htm'},
 {id:'amp',n:'Hotone Ampero Control',w:'Dražší a bytelnější náhrada za Chocolate Plus. Redukci k EX-P nepotřebuje, ale musí mít napájení, stačí 5 V z USB.',c:2599,s:'Thomann',u:'https://www.thomann.cz/hotone_ampero_control.htm',alt:1}]],
['Na dlouhé hraní','Kup, až když baterie opravdu nestačí. Odhad je 3 až 4 hodiny na jedno nabití. S tvým telefonem to vyzkoušené není.',[
 {id:'hub',n:'Hub Axagon HUE-S2BP s adaptérem',w:'Napájí kartu ze zásuvky nebo z powerbanky, telefon pak živí jen sám sebe. Telefon nenabíjí.',c:489,s:'Datart',u:'https://www.datart.cz/usb-hub-axagon-usb-4-usb-3-0-adapter-1-2-m-cerny-hue-s2bp.html'},
 {id:'otg',n:'Redukce FIXED USB-C na USB-A, OTG',w:'Připojí hub k telefonu. Kartu pak zapoj do hubu kabelem z krabice.',c:149,s:'Datart',u:'https://www.datart.cz/redukce-fixed-usb-type-c-otg-usb-2-0-cerna-fixa-ctoa-bk.html'}]]];
const HWNO=['**USB-C hub s nabíjením telefonu (PD).** U Redmi Note 13 Pro, stejného telefonu pod jiným jménem, se po zapojení nabíječky karta odpojila.','**Bluetooth sluchátka na hraní.** Zpozdí zvuk o desetiny sekundy.','**Mono kabel nebo redukce k expresnímu pedálu.** Pedál by se skoro nehýbal.'];
const kc=n=>String(n).replace(/\B(?=(\d{3})+$)/g,' ')+' Kč';
let hwO=null;const hwOwn=x=>(hwO??=load('hw',{}))[x.id]??(x.own?1:0);
function hwMap(){const W=(t,n)=>T(t).length>n?' textLength="96" lengthAdjust="spacingAndGlyphs"':'',B=(x,y,t,s,k='')=>`<g class="${k}"><rect x="${x}" y="${y}" width="104" height="46" rx="9"/><text x="${x+52}" y="${y+20}"${W(t,14)}>${t}</text><text class="s" x="${x+52}" y="${y+36}"${W(s,16)}>${s}</text></g>`,L=(d,k='')=>`<path class="${k}" d="${d}"/>`;
 const e=el('div','hwm');e.innerHTML=`<svg viewBox="0 0 348 288" role="img" aria-label="Zapojení: kytara do karty, karta do Katany a do telefonu, přepínač přes Bluetooth a tablet přes Wi-Fi do telefonu">${L('M174 50V74')}${L('M108 97H118')}${L('M230 97H240')}${L('M174 120V152')}${L('M174 200V232','bt')}${L('M108 259H118')}${L('M230 177H240','bt')}${B(122,4,'Sluchátka','do PHONES')}${B(4,74,'Kytara','do INPUT 1')}${B(122,74,'Karta','UMC202HD','m')}${B(240,74,'Katana 100','do RETURN')}${B(122,154,'Telefon','USB kabelem','m')}${B(240,154,'Tablet','přes Wi-Fi')}${B(122,236,'Přepínač','přes Bluetooth')}${B(4,236,'Expresní pedál','do zdířky PEDAL')}</svg>`;return e}
function hwBlock(){const R=el('div');const draw=()=>{R.replaceChildren(hwMap());for(const [g,d,l] of HW){const z=l.filter(x=>x.c&&!x.alt&&!hwOwn(x)).reduce((a,x)=>a+x.c,0),h=el('h4','',g);if(l.some(x=>x.c))h.append(el('span','hwz',z?'zbývá '+kc(z):'máš všechno'));R.append(h);if(d)R.append(el('p','',d));
  for(const x of l){const o=hwOwn(x),r=el('div','gs hwi'+(o?' ok':'')),c=el('button','hwc',o?'✓':''),b=el('div'),n=el('b','',x.n);c.setAttribute('aria-pressed',!!o);c.setAttribute('aria-label',(o?'Mám: ':'Nemám: ')+x.n);c.onclick=()=>{hwO[x.id]=o?0:1;save('hw',hwO);draw()};
   b.append(n,el('p','',(x.alt?'Navíc: ':'')+x.w));if(x.c)b.append(bt(`${kc(x.c)}, ${x.s}`,()=>N.link(x.u),'lnk'));r.append(c,b);R.append(r)}}
  R.append(el('h4','','Tohle nekupuj'),...manBlock(['-',...HWNO]),el('p','',`Kolečkem vlevo označíš, co už máš. Ceny jsou z ${HWD} bez poštovného. Thomann si za poslání malé objednávky účtuje asi 295 Kč, kup tam proto všechno najednou.`))};draw();return[R]}
