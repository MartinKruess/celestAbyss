// Read-only, raw Mongo collection audit: do not hydrate missing schema defaults.
// Always overwrite the same two review outputs; never change item definitions.
import 'dotenv/config';
import fs from 'node:fs/promises';
import mongoose from 'mongoose';
import path from 'node:path';
import {fileURLToPath} from 'node:url';
const root=fileURLToPath(new URL('../',import.meta.url));
const categoryNames={armor:'Rüstung',weapon:'Waffen / Schilde',upgrade:'Aufwertung / Seelensteine',materials:'Materialien',Emptycard:'Leere Kreaturenkarten',consumable:'Verbrauchsgegenstände',Consumable:'Verbrauchsgegenstände',bufffood:'Bufffood / CS-Buffs',taming:'Bindungssteine'};
const has=(o,k)=>Object.hasOwn(o,k)&&o[k]!==null&&o[k]!=='';
const count=(a,f)=>a.filter(f).length;
const tally=a=>a.reduce((out,x)=>(out[x]=(out[x]||0)+1,out),{});
const escape=s=>String(s??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
try {
 if(process.env.MONGODB_DB_NAME!=='celestabyss_dev')throw Error('Unexpected database');
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:'celestabyss_dev',autoIndex:false,autoCreate:false,serverSelectionTimeoutMS:10000});
 const items=await mongoose.connection.db.collection('items').find({}).sort({category:1,type:1,rang:1,name:1}).toArray();
 await mongoose.disconnect();
 const runtime=JSON.parse(await fs.readFile(path.join(root,'data/runtime-item-definitions.json'),'utf8')).items;
 const rows=items.map((item,i)=>{
  const missing=[],review=[],invalid=[],stoneDraft=item.contentStatus==='deferred'&&item.type==='BindingStone';
  for(const [key,label]of Object.entries({name_de:'Deutscher Name fehlt',name_eng:'Englischer Name fehlt',description_de:'Deutsche Beschreibung fehlt',description_eng:'Englische Beschreibung fehlt',category:'Kategorie fehlt',type:'Typ fehlt'}))if(!has(item,key))missing.push(label);
  if(!Number.isInteger(item.stacksize)||item.stacksize<1){if(stoneDraft&&!has(item,'stacksize'))review.push('Stackgröße noch offen');else invalid.push('Stackgröße fehlt/ungültig');}
  for(const key of ['sellable','tradable'])if(typeof item[key]!=='boolean'){if(stoneDraft&&!has(item,key))review.push((key==='sellable'?'NPC-Verkauf':'Spielerhandel')+' noch offen');else invalid.push(key+' fehlt/ungültig');}
  if(item.bindingStone?.mechanicsStatus==='pending')review.push('Bindungsstein: Zähmungs-, Verbrauchs- und Dropregeln offen');
  for(const key of ['sell','price'])if(has(item,key)&&(!Number.isFinite(item[key])||item[key]<0))invalid.push(key+' ungültig');
  if(item.sellable&&!has(item,'sell'))missing.push('Verkaufspreis fehlt trotz verkaufbar');
  if(item.sellable&&item.sell===0)review.push('Verkaufbar, aber NPC-Verkaufspreis 0: beabsichtigt?');
  if(/offen|zurückgestellt/i.test(item.armorNameStatus||''))review.push('Rüstungsname/Entwurf noch offen');
  if(item.armorDefenseStatus==='pending')review.push('Rüstungsabwehr noch offen');
  if(item.effect?.restorationValuesStatus==='pending')review.push('Leben/Mana nach Wiederbelebung noch festzulegen');
  if(item.contentStatus==='deferred')review.push('Für später vorgesehen; aktuell nicht freigeschaltet');
  if(item.crafting?.unlockLevelStatus==='pending')review.push('Freischaltlevel im Alchemisten-Job noch offen');
  if(item.crafting?.recipeStatus==='pending')review.push('Herstellungsrezept noch offen');
  if(item.contentStatus==='deferred'&&has(item,'price'))review.push('Bisheriger Kaufpreis vorhanden; künftiges Händlerangebot nicht bestätigt');
  for(const key of ['faith','victim'])if(Object.hasOwn(item.attributes||{},key))review.push('Veraltetes Attribut '+key+' noch vorhanden');
  const runtimeKeys=runtime.filter(x=>x.sourceItemId===String(item._id)).map(x=>x.key);
  return {number:i+1,id:String(item._id),categoryLabel:categoryNames[item.category]||item.category,category:item.category,
   nameDe:item.name_de??'',nameEn:item.name_eng??'',internalName:item.name,type:item.type,rank:item.rang??null,
   stackable:Number.isInteger(item.stacksize)&&item.stacksize>=1?item.stacksize>1:null,stackLimit:item.stacksize??null,
   sellable:item.sellable,tradable:item.tradable,sellPrice:has(item,'sell')?item.sell:null,buyPrice:has(item,'price')?item.price:null,purchasable:has(item,'price'),
   thumbnailPresent:has(item,'thumbnail'),missing,review,invalid,runtimeKeys,item};
 });
 const summary={items:items.length,categories:tally(rows.map(x=>x.categoryLabel)),stackLimits:tally(items.map(x=>x.stacksize??'offen')),
  technicalMissingOrInvalid:count(rows,x=>x.missing.length||x.invalid.length),reviewDecisions:count(rows,x=>x.review.length),
  missingEnglishName:count(items,x=>!has(x,'name_eng')),missingGermanDescription:count(items,x=>!has(x,'description_de')),
  missingEnglishDescription:count(items,x=>!has(x,'description_eng')),missingThumbnailReference:count(items,x=>!has(x,'thumbnail')),
  notPurchasable:count(items,x=>!has(x,'price')),positiveBuyPrice:count(items,x=>x.price>0),
  sellable:count(items,x=>x.sellable===true),sellableWithoutPositiveSellPrice:count(items,x=>x.sellable===true&&!(x.sell>0)),
  positiveSellPrice:count(items,x=>x.sell>0),armorNamesOrDraftsPending:count(rows,x=>x.review.includes('Rüstungsname/Entwurf noch offen')),
  armorDefensePending:count(items,x=>x.armorDefenseStatus==='pending'),legacyAttributeItems:count(rows,x=>x.review.some(s=>s.startsWith('Veraltetes Attribut'))),
  runtimeDefinitions:runtime.length,runtimeLinkedDatabaseTemplates:count(rows,x=>x.runtimeKeys.length)};
 const notes=[
  'Quelle: aktuell gelesene rohe Itemvorlagen aus celestabyss_dev.items; keine Datenbankänderung und keine automatisch ergänzten Mongoose-Defaults.',
  'Stapelbar wird aus stacksize abgeleitet: 1 = nein, größer als 1 = ja. Ein separates stackable-Feld ist im Schema nicht vorhanden.',
  'sell = Erlös beim NPC-Verkauf; price = Kaufpreis. Nutzerregel: Kein gesetzter Kaufpreis bedeutet nicht kaufbar, keine offene Preisangabe.',
  'sellable erlaubt den Verkauf an NPC-Händler; tradable erlaubt Handel zwischen Spielern. Beide Flags sind unabhängig davon, ob ein Kaufangebot besteht. Ein fehlendes price-Feld sperrt den Kauf und ändert diese beiden Flags nicht.',
  'Waffen einschließlich Schilden sowie Rüstung sind mit den bestätigten Rangpreisen an NPCs verkaufbar. Brustteile und Umhänge haben jeweils eine eigene Preistabelle; andere Rüstungsteile die normale Tabelle. Spielerhandel und Kaufangebote bleiben davon getrennt.',
  'Vorhandene Felder beweisen keine fachliche Freigabe. Namen, Übersetzungen, Wirkungen, Attribute, Preise und Modellvorgaben müssen überprüft werden.',
  'Die Spalte Spielanschluss zeigt nur Einträge im aktuellen runtime-item-definitions-Katalog. Katalogvorlage und tatsächlich nutzbares Spielitem sind getrennt.',
  'Fehlende thumbnail-Felder beweisen fehlende Katalog-Bildreferenzen, keine vollständige Abwesenheit von Bilddateien oder Platzhalterdarstellungen.',
  'Diese Liste ist keine Vollständigkeitsbehauptung gegenüber sämtlichen Tabellenentwürfen. Schmuck und eigene Questitem-Kennzeichnungen sind in diesem Katalog nicht vorhanden.',
  'Historische Felder ambush und dexerity werden angezeigt, aber nicht automatisch als falsch bewertet. Faith/Victim sind gesondert zur Prüfung markiert.',
 ];
 const report={generatedAtUtc:new Date().toISOString(),scope:'read-only current item catalog review; no balance or gameplay changes',summary,notes,rows};
 const output=path.join(root,'outputs');await fs.mkdir(output,{recursive:true});
 const text=['AKTUELLE ITEMLISTE – DATENBANKSTAND',report.generatedAtUtc,'',...notes.map(s=>'- '+s),'',JSON.stringify(summary,null,2),''];
 for(const row of rows){
  text.push(`${row.number}. ${row.nameDe} | EN: ${row.nameEn||'[fehlt]'}`,
   `   ID: ${row.id} | interner Name: ${row.internalName}`,
   `   ${row.categoryLabel} / ${row.type} | Rang: ${row.rank??'nicht gesetzt'}`,
   `   Stapelbar: ${row.stackable==null?'offen':row.stackable?'ja':'nein'} | Stack: ${row.stackLimit??'offen'} | Verkaufbar: ${row.sellable==null?'offen':row.sellable?'ja':'nein'} | Handelbar: ${row.tradable==null?'offen':row.tradable?'ja':'nein'}`,
   `   NPC-Verkauf: ${row.sellPrice??'nicht gesetzt'} | Kaufpreis: ${row.buyPrice??'nicht kaufbar'} | Bildreferenz: ${row.thumbnailPresent?'vorhanden':'fehlt'}`,
   `   Beschreibung DE: ${row.item.description_de||'[fehlt]'}`,
   `   Beschreibung EN: ${row.item.description_eng||'[fehlt]'}`,
   `   Attribute: ${JSON.stringify(row.item.attributes||{})}`,
   `   Wirkung: ${JSON.stringify(row.item.effect||{})} | Set: ${JSON.stringify(row.item.set||{})} | CD: ${row.item.cd??'nicht gesetzt'} | Dauer: ${row.item.duration??'nicht gesetzt'}`,
   `   Spielanschluss: ${row.runtimeKeys.join(', ')||'nicht im aktuellen Laufzeitkatalog'}`,
   `   Fehlende Angaben: ${[...row.missing,...row.invalid].join('; ')||'keine in den geprüften Kernfeldern'}`,
   `   Zu klären: ${row.review.join('; ')||'keine zusätzlich automatisch erkannte Frage; keine fachliche Komplettfreigabe'}`,'');
 }
 await fs.writeFile(path.join(output,'itemliste-aktuell.txt'),text.join('\n')+'\n');
 const data=JSON.stringify(report).replace(/</g,'\\u003c');
 const html=`<!doctype html><html lang="de"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Aktuelle Itemliste</title>
<style>body{font:15px system-ui,sans-serif;margin:24px;color:#20252d;background:#f8fafc}h1{margin-bottom:6px}.note{max-width:1050px;line-height:1.5}header{display:flex;gap:18px;flex-wrap:wrap;align-items:center}input,select{padding:10px;font:inherit;border:1px solid #abb8c8;border-radius:4px}input{min-width:260px}table{border-collapse:collapse;width:100%;background:white;font-size:13px}th,td{padding:10px;text-align:left;border-bottom:1px solid #dde3ea;vertical-align:top}th{position:sticky;top:0;background:#eaf0f6;z-index:1}td small{display:block;color:#536477;margin-top:6px}td.bad{color:#a12020}td.warn{color:#775309}details{max-width:580px}pre{white-space:pre-wrap;overflow-wrap:anywhere;font-size:12px}.scroll{overflow:auto;max-height:72vh}button{padding:9px;font:inherit}#shown{margin:16px 0}@media print{header{display:none}.scroll{max-height:none;overflow:visible}th{position:static}}</style>
<h1>Aktuelle Itemliste</h1><p class="note">${summary.items} Vorlagen aus der Entwicklungsdatenbank. Nur gelesen, keine Werte geändert. ${summary.technicalMissingOrInvalid} mit fehlenden/ungültigen geprüften Kernfeldern; ${summary.reviewDecisions} mit zusätzlich markierten Entscheidungen. Diese Mengen können sich überschneiden.</p>
<header><label>Suche <input id="search" placeholder="Name, Typ, ID oder Hinweis"></label><label>Kategorie <select id="category"><option value="">Alle</option></select></label><label>Prüfung <select id="filter"><option value="all">Alle Vorlagen</option><option value="missing">Fehlende / ungültige Kernfelder</option><option value="review">Offene Entscheidungen / Altattribute</option><option value="runtime">Im Laufzeitkatalog angeschlossen</option><option value="noprice">Nicht kaufbar</option><option value="sellzero">Verkaufbar, Verkaufspreis 0 / fehlt</option><option value="noimage">Keine Bildreferenz</option></select></label><button id="print" type="button">Drucken</button></header>
<p id="shown" aria-live="polite"></p><div class="scroll"><table><thead><tr><th>Bild</th><th># / Typ</th><th>Name Deutsch</th><th>Name Englisch</th><th>Stackbar / Größe</th><th>NPC-Verkauf</th><th>Kaufpreis</th><th>Handelbar</th><th>Fehlt / zu klären</th><th>Details</th></tr></thead><tbody id="rows"></tbody></table></div>
<h2>Einordnung</h2><ul>${notes.map(s=>`<li class="note">${escape(s)}</li>`).join('')}</ul><p>Erzeugt: ${escape(report.generatedAtUtc)}. Aktuelle Rohwerte in „Details“; keine Bewertung als abschließend ausbalanciert.</p>
<script id="data" type="application/json">${data}</script><script>
const report=JSON.parse(document.getElementById('data').textContent),rows=report.rows;
const h=v=>String(v??'').replace(/[&<>"']/g,c=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
const category=document.getElementById('category'),filter=document.getElementById('filter'),search=document.getElementById('search');
for(const name of [...new Set(rows.map(x=>x.categoryLabel))].sort()){const o=document.createElement('option');o.value=name;o.textContent=name;category.append(o)}
const normalize=s=>s.toLowerCase().normalize('NFD').replace(/[\\u0300-\\u036f]/g,'');
function itemPicture(item){
 const source=item.thumbnail;
 if(!source||!/^ItemImages[/]Originals[/][^/]+[.]png$/.test(source))return '';
 const url='../'+source.split('/').map(encodeURIComponent).join('/');
 const r=item.thumbnailRegion;
 if(r&&r.width>0&&r.height>0)return '<svg width="80" height="80" viewBox="'+[r.x,r.y,r.width,r.height].join(' ')+'" style="background:#222;border-radius:6px"><image href="'+h(url)+'" width="1536" height="1024" /></svg>';
 return '<img src="'+h(url)+'" width="80" height="80" style="object-fit:contain;background:#222;border-radius:6px" alt="">';
}
function render(){const q=normalize(search.value);const selected=rows.filter(r=>(!category.value||r.categoryLabel===category.value)&&(!q||normalize(JSON.stringify(r)).includes(q))&&(filter.value==='all'||filter.value==='missing'&&(r.missing.length||r.invalid.length)||filter.value==='review'&&r.review.length||filter.value==='runtime'&&r.runtimeKeys.length||filter.value==='noprice'&&r.buyPrice===null||filter.value==='sellzero'&&r.sellable&&!(r.sellPrice>0)||filter.value==='noimage'&&!r.thumbnailPresent));document.getElementById('shown').textContent=selected.length+' von '+rows.length+' Vorlagen';
document.getElementById('rows').innerHTML=selected.map(r=>'<tr><td>'+itemPicture(r.item)+'</td><td>'+r.number+'<small>'+h(r.categoryLabel)+' / '+h(r.type)+' · R'+h(r.rank??'–')+'</small></td><td>'+h(r.nameDe)+'<small>'+h(r.internalName)+'</small></td><td class="'+(!r.nameEn?'bad':'')+'">'+h(r.nameEn||'fehlt')+'</td><td>'+(r.stackable==null?'offen':r.stackable?'Ja':'Nein')+' / '+h(r.stackLimit??'offen')+'</td><td>'+(r.sellable==null?'offen':r.sellable?'Ja':'Nein')+' / '+h(r.sellPrice??'nicht gesetzt')+'</td><td>'+h(r.buyPrice??'nicht kaufbar')+'</td><td>'+(r.tradable==null?'offen':r.tradable?'Ja':'Nein')+'</td><td class="'+(r.missing.length||r.invalid.length?'bad':r.review.length?'warn':'')+'">'+[...r.missing,...r.invalid,...r.review].map(h).join('<br>')+'</td><td><details><summary>Alle Werte</summary><p>Spielanschluss: '+h(r.runtimeKeys.join(', ')||'nicht im aktuellen Laufzeitkatalog')+'</p><pre>'+h(JSON.stringify(r.item,null,2))+'</pre></details></td></tr>').join('')}
search.addEventListener('input',render);category.addEventListener('change',render);filter.addEventListener('change',render);document.getElementById('print').addEventListener('click',()=>window.print());render();
</script></html>`;
 await fs.writeFile(path.join(output,'itemliste-aktuell.html'),html);
 await fs.writeFile(path.join(root,'tmp/item-catalog-audit-current.json'),JSON.stringify(report,null,2)+'\n');
 console.log(JSON.stringify(summary,null,2));
}catch(e){console.error('Item review failed ('+e.name+'); credentials omitted.');process.exitCode=1;}
finally{await mongoose.disconnect();}
