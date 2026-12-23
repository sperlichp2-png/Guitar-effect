// Vypíše tovární presety pro test/render: node tools/presety.js [bez] ; "bez" = bez korekcí hlasitosti
const {F,rigText}=require('../app/src/main/assets/presets.js');
const only=process.argv.slice(3);for(const p of F){if(only.length&&!only.includes(p.id))continue;console.log(`#${p.id} ${p.di}\n${rigText(p.r,process.argv[2]==='bez'?0:p.lev)}\n`)}
