// Orijinal index.html'den metin ve harita verisini çıkarır (bir kez çalıştırılır; çıktılar depoda hazır).
// kullanım: node tools/extract.js index.html
const fs=require('fs'),vm=require('vm'),path=require('path');
const root=path.join(__dirname,'..'), L=fs.readFileSync(process.argv[2],'utf8').split('\n');
const ctx=vm.createContext({});
function load(name){ const s=L.findIndex(l=>new RegExp('^(const|let) '+name+'\\s*=').test(l)); if(s<0) return;
  for(let e=s;e<L.length;e++){ if(!/[;\]}]\s*(\/\/.*)?$/.test(L[e])) continue;
    const src=L.slice(s,e+1).join('\n').replace(/^(const|let) /,'var '); try{ new vm.Script(src);}catch(_){continue;}
    vm.runInContext(src,ctx,{timeout:2000}); return; } }
const langs=['tr','en','az','bg','de','es','pt','ru','ja','ar','ott'];
for(const l of langs) for(const p of ['STORY_','I18N_','ITEM_I18N_']) load(p+l.toUpperCase());
['CH1_MAP','CH2_MAP','CH1_HIDING_SPOTS','CH2_HIDING_SPOTS','LOCKED_DOOR_KEYHOLE_DESC','CH1_LOCKED_DOORS','CH1_SEARCH_OBJECTS','CH2_SEARCH_OBJECTS','CH1_PATROL','CH2_PATROL','CUTSCENE1_SUBS_ALL','OC_PAGES_ALL'].forEach(n=>{
  if(n.startsWith('CH2_LOCK'))return; load(n); });
const esc=s=>String(s).replace(/<br\s*\/?>/g,'\n').replace(/<[^>]+>/g,'').replace(/\\/g,'\\\\').replace(/\n/g,'\\n').replace(/\t/g,' ');
for(const l of langs){ const U=l.toUpperCase(), out=[];
  for(const T of [ctx['I18N_'+U],ctx['STORY_'+U]]) for(const [k,v] of Object.entries(T||{})){
    if(Array.isArray(v)) v.forEach((x,i)=>out.push(`${k}.${i}\t${esc(x)}`)); else out.push(`${k}\t${esc(v)}`); }
  (ctx.CUTSCENE1_SUBS_ALL[l]||[]).forEach((c,i)=>out.push(`sub.${i}\t${c.t}|${c.e}|${esc(c.s)}|${esc(c.l)}`));
  (ctx.OC_PAGES_ALL[l]||[]).forEach((p,i)=>out.push(`oc.${i}\t${esc(p)}`));
  for(const [tr,v] of Object.entries(ctx['ITEM_I18N_'+U]||{})) out.push(`item:${esc(tr)}\t${esc(v.name+'|'+v.desc)}`);
  fs.writeFileSync(`${root}/data/lang/${l}.tsv`,out.join('\n')+'\n'); }
// bölüm verisi
const q=s=>JSON.stringify(String(s));
const F={north:0,south:1,east:2,west:3}, T={drawer:'FUR_DRAWER',cabinet:'FUR_CABINET',wardrobe:'FUR_WARDROBE',locker:'FUR_LOCKER',bush:'FUR_BUSH'};
let h='// tools/extract.js tarafından üretildi\n#pragma once\n';
h+=`struct ItemDef{const char*id,*name,*desc;};\nstruct SearchDef{int x,y,type,facing;ItemDef items[3];};\nstruct HideDef{int x,y,type,facing;};\nstruct PointDef{float x,y;};\nstruct DoorDef{int x,y;const char*key,*label,*keyhole;};\n`;
for(const c of [1,2]){ const M=ctx[`CH${c}_MAP`];
  h+=`static const int CH${c}_W=${M[0].length}, CH${c}_H=${M.length};\nstatic const char* CH${c}_ROWS[]={\n${M.map(r=>'"'+r.join('')+'",').join('\n')}\n};\n`;
  h+=`static const SearchDef CH${c}_SEARCH[]={\n`+ctx[`CH${c}_SEARCH_OBJECTS`].map(s=>`{${s.x},${s.y},${T[s.type]},${F[s.facing]},{${s.items.map(i=>`{${q(i.id)},${q(i.name)},${q(i.desc)}}`).join(',')}}},`).join('\n')+'\n};\n';
  h+=`static const HideDef CH${c}_HIDE[]={\n`+ctx[`CH${c}_HIDING_SPOTS`].map(s=>`{${s.x},${s.y},${T[s.type]},${F[s.facing]}},`).join('\n')+'\n};\n';
  h+=`static const PointDef CH${c}_PATROL[]={\n`+ctx[`CH${c}_PATROL`].map(p=>`{${p.x}f,${p.y}f},`).join('')+'\n};\n'; }
h+='static const DoorDef CH1_DOORS[]={\n'+ctx.CH1_LOCKED_DOORS.map(d=>`{${d.x},${d.y},${q(d.keyId)},${q(d.label)},${q(ctx.LOCKED_DOOR_KEYHOLE_DESC[d.keyId]||'')}},`).join('\n')+'\n};\n';
h+=`static const DoorDef CH2_DOORS[]={ {17,31,"gate_key","BÜYÜK BAHÇE KAPISI",${q(ctx.LOCKED_DOOR_KEYHOLE_DESC.gate_key)}}, {18,31,"gate_key","BÜYÜK BAHÇE KAPISI",""} };\n`;
fs.writeFileSync(`${root}/src/level_data.h`,h);
