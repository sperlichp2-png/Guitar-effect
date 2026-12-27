'use strict';
// Verze pro počítač: nahrazuje most, který v telefonu dodává Android. Volání jdou do programu na tomhle počítači (pc/studio.cpp),
// PCB s klíčem a uloženým nastavením do stránky vkládá on. Co umí prohlížeč sám (výběr souborů, rozbalení skladby, video), dělá se tady.
{document.head.append(Object.assign(document.createElement('style'),{textContent:'*{scrollbar-width:thin;scrollbar-color:#3f5a4e transparent}@media(min-width:960px){#man>.bd,#gui>.bd,#wel>.bd{width:100%;max-width:880px;margin-left:auto;margin-right:auto}}[role=slider]{cursor:grab}[role=slider]:active{cursor:grabbing}'}));
 const H={'X-T':PCB.t},mem=PCB.p,
 // Synchronní volání: appka čeká na odpověď stejně jako v telefonu, na místním spojení to trvá pod dvě milisekundy.
 call=(m,a)=>{const x=new XMLHttpRequest();x.open('POST','/a/'+m,false);x.setRequestHeader('X-T',PCB.t);try{x.send(JSON.stringify(a))}catch(e){return''}if(x.status!==200)return'';const r=JSON.parse(x.responseText).r;return r??''},
 say=(e,d)=>setTimeout(()=>onNative(e,d),0),post=(p,b)=>fetch(p,{method:'POST',headers:H,body:b}).then(r=>r.json()).then(j=>j.r),
 pick=(acc,multi,f)=>{const i=document.createElement('input');i.type='file';i.accept=acc;i.multiple=multi;i.style.display='none';i.onchange=()=>{const l=[...i.files];i.remove();if(l.length)f(l)};i.oncancel=()=>i.remove();document.body.append(i);i.click()},
 isGear=n=>/\.(nam|wav|json)$/i.test(n),gear=(n,b)=>post('/gear?n='+encodeURIComponent(n),b);
 // .zip s aparáty: přečte seznam souborů na konci archivu a rozbalí jen ty, které appka umí
 const unzip=async f=>{const b=new Uint8Array(await f.arrayBuffer()),v=new DataView(b.buffer);let e=b.length-22;while(e>=0&&v.getUint32(e,true)!==0x06054b50)e--;if(e<0)throw 0;let n=v.getUint16(e+10,true),p=v.getUint32(e+16,true),c=0;const D=new TextDecoder();
  while(n--&&c<300){if(v.getUint32(p,true)!==0x02014b50)break;const m=v.getUint16(p+10,true),s=v.getUint32(p+20,true),nl=v.getUint16(p+28,true),o=v.getUint32(p+42,true),nm=D.decode(b.subarray(p+46,p+46+nl)).split('/').pop();p+=46+nl+v.getUint16(p+30,true)+v.getUint16(p+32,true);if(!isGear(nm)||m&&m!==8)continue;
   const q=o+30+v.getUint16(o+26,true)+v.getUint16(o+28,true);let d=b.subarray(q,q+s);if(m)d=await new Response(new Blob([d]).stream().pipeThrough(new DecompressionStream('deflate-raw'))).arrayBuffer();await gear(nm,d);c++}return c};
 const gears=async l=>{for(const f of l)try{if(/\.zip$/i.test(f.name)){if(!await unzip(f))say('noImport',f.name)}else await gear(f.name,f)}catch(e){say('noImport',f.name)}};
 // Skladbu rozbalí prohlížeč (mp3, m4a, flac, ogg, wav) a rovnou převede na 48 kHz
 const song=async(n,get)=>{say('trackLoad','');try{const a=await new OfflineAudioContext(2,1,48000).decodeAudioData(await get()),l=a.getChannelData(0),r=a.numberOfChannels>1?a.getChannelData(1):l,o=new Int16Array(l.length*2);for(let i=0;i<l.length;i++){o[2*i]=Math.max(-1,Math.min(1,l[i]))*32767;o[2*i+1]=Math.max(-1,Math.min(1,r[i]))*32767}if(!await post('/track',o))throw 0;say('track',n)}catch(e){say('noTrack','')}};
 let yt=null;const ytAt=(x,y,w,h)=>Object.assign(yt.style,{left:x+'px',top:y+'px',width:w+'px',height:h+'px'});
 const M={pc:true,load:k=>mem[k]||'',save:(k,v)=>{mem[k]=v;call('save',[k,v])},version:()=>PCB.v,askMic:()=>true,shared:()=>'',background(){},typing(){},tick(){},dim(){},home(){},reload:()=>location.reload(),
  asset:n=>{const x=new XMLHttpRequest();x.open('GET',n,false);x.send();return x.status===200?x.responseText:''},
  pickGear:()=>pick('.nam,.json,.wav,.zip',true,gears),pickTrack:()=>pick('audio/*,.mp3,.m4a,.flac,.ogg,.wav',false,l=>song(l[0].name,()=>l[0].arrayBuffer())),pickJson:()=>pick('.json',false,l=>l[0].text().then(t=>say('json',t))),
  recToTrack:u=>song(u.slice(4),()=>fetch(`/rec?t=${PCB.t}&u=${encodeURIComponent(u)}`).then(r=>{if(!r.ok)throw 0;return r.arrayBuffer()})),
  saveFile:(n,t)=>{const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([t],{type:'application/json'}));a.download=n;a.click();setTimeout(()=>URL.revokeObjectURL(a.href),9000);say('saved','')},
  shareText:t=>navigator.clipboard.writeText(t).then(()=>toast('Zkopírováno do schránky.',1),()=>toast('Do schránky se to nepodařilo uložit.')),
  // Přehrávač YouTube je rámeček přímo ve stránce
  ytOpen:(id,x,y,w,h)=>{if(!/^[\w-]{11}$/.test(id)||w<100||h<60)return;M.ytClose();yt=document.createElement('iframe');yt.id='pcyt';yt.allow='autoplay; encrypted-media; fullscreen';yt.src='yt.html?v='+id;ytAt(x,y,w,h);document.body.append(yt)},ytMove:(x,y,w,h)=>{if(yt&&w>=100&&h>=60)ytAt(x,y,w,h)},
  ytDo:(c,x,y)=>{if(!yt)return;const w=yt.contentWindow;if(w&&w.go)w.go(c,x,y);else yt.addEventListener('load',()=>{if(yt&&yt.contentWindow===w)w.go(c,x,y)},{once:true})},ytClose:()=>{if(yt){yt.remove();yt=null}}};
 window.A=new Proxy(M,{get:(t,k)=>k in t?t[k]:typeof k==='string'?(...a)=>call(k,a):undefined});
 addEventListener('DOMContentLoaded',()=>{const s=new EventSource('/ev?t='+PCB.t);s.onmessage=e=>{const[n,d]=JSON.parse(e.data);onNative(n,d)};document.body.classList.add('pc')});
 // Soubory jde do okna i přetáhnout myší: aparáty a reproboxy do výbavy, písničku do Skladby
 addEventListener('dragover',e=>e.preventDefault());addEventListener('drop',e=>{e.preventDefault();const l=[...e.dataTransfer.files],g=l.filter(f=>/\.(nam|zip)$/i.test(f.name)||/\.wav$/i.test(f.name)&&f.size<4e6),s=l.find(f=>!g.includes(f)&&/\.(mp3|m4a|aac|flac|ogg|opus|wav)$/i.test(f.name));if(g.length)gears(g);if(s)song(s.name,()=>s.arrayBuffer());else if(!g.length&&l.length)say('noImport',l[0].name)});
 // Klávesnice a pedály na otáčení stránek. Čísla kláves jsou stejná jako v Androidu, aby platilo přiřazení ze zálohy.
 const KC={ArrowUp:19,ArrowDown:20,ArrowLeft:21,ArrowRight:22,Enter:66,NumpadEnter:160,Space:62,PageUp:92,PageDown:93,Home:122,End:123,Insert:124,Delete:112,Backspace:67,MediaPlayPause:85,MediaStop:86,MediaTrackNext:87,MediaTrackPrevious:88,Comma:55,Period:56,Minus:69,Equal:70},
 kc=c=>KC[c]??(/^Key[A-Z]$/.test(c)?c.charCodeAt(3)-36:/^Digit\d$/.test(c)?+c[5]+7:/^Numpad\d$/.test(c)?+c[6]+144:/^F([1-9]|10)$/.test(c)?+c.slice(1)+130:0),
 key=(e,d)=>{const a=document.activeElement,t=a&&(/^(INPUT|TEXTAREA|SELECT|SUMMARY)$/.test(a.tagName)||a.isContentEditable);if(e.ctrlKey||e.altKey||e.metaKey||t)return;if(e.key==='Escape'){if(d)onNative('back','');return}
  // Kdo se po ovládání pohybuje klávesnicí (Tab), tomu šipky, mezerník a Enter dál patří tlačítkům
  if(a&&a!==document.body&&a.matches(':focus-visible')&&/^(Arrow|Enter|Space)/.test(e.code)&&!learn)return;const k=kc(e.code);if(!k)return;if(learn||map.some(m=>m.s==='k'+k)){e.preventDefault();if(a&&a.blur&&a!==document.body)a.blur()}if(!e.repeat)onNative('key',[k,d])};
 addEventListener('keydown',e=>key(e,1),true);addEventListener('keyup',e=>key(e,0),true);
 // Kolečko myši otáčí knoflíkem pod kurzorem a posouvá řádky, které se jinak tahají prstem do strany
 addEventListener('wheel',e=>{if(e.ctrlKey||!e.deltaY)return;const k=e.target.closest&&e.target.closest('[role=slider]');if(k){e.preventDefault();k.dispatchEvent(new KeyboardEvent('keydown',{key:e.deltaY<0?'ArrowUp':'ArrowDown'}));return}
  for(let n=e.target;n&&n!==document.body;n=n.parentElement){const s=getComputedStyle(n);if(/auto|scroll/.test(s.overflowY)&&n.scrollHeight>n.clientHeight+2)return;if(/auto|scroll/.test(s.overflowX)&&n.scrollWidth>n.clientWidth+2){e.preventDefault();n.scrollLeft+=e.deltaY;return}}},{passive:false});
}
