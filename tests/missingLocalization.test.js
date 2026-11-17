import knightCooldownDecision from '../data/balancing/knight-cooldown-combination-decision.json' with {type:'json'};
import knightDecision from '../data/balancing/knight-iron-will-cast-decision.json' with {type:'json'};
import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import source from '../data/localization/source-audit.json' with {type:'json'};
import result from '../data/localization/missing-language-result.json' with {type:'json'};
import items from '../data/localization/items.json' with {type:'json'};
import translations from '../data/localization/item-missing-translations.json' with {type:'json'};
import classes from '../data/class-templates.json' with {type:'json'};
import burnDecision from '../data/balancing/burn-ten-second-decision.json' with {type:'json'};
import shamanPackage from '../data/balancing/shaman-archdruid-package.json' with {type:'json'};
import {ItemModel} from '../models/itemSchema.js';
import {mapItem} from '../scripts/seedData.js';
test('localization adds only missing language fields and preserves all legacy item data',()=>{
 const allowed=new Set(['name_de','name_eng','description_de','description_eng']);
 assert.equal(items.length,source.items.length);
 for(const original of source.items){
  const actual=items.find(i=>i._id===original._id);assert.ok(actual);
  for(const [key,value]of Object.entries(original))assert.deepEqual(actual[key],value,original.name+' '+key);
  for(const key of Object.keys(actual).filter(k=>!(k in original)))assert.ok(allowed.has(key),key);
  assert.equal(new ItemModel(actual).validateSync(),undefined,original.name);
 }
 for(const change of result.changes)for(const key of Object.keys(change.set)){
  const before=(change.collection==='items'?source.items:source.classes).find(x=>x._id===change.id);
  assert.ok(typeof before[key]!=='string'||!before[key].trim(),change.key+' overwrote '+key);
 }
});
test('item seeding includes translations without overwriting supplied localized text',()=>{
 for(const [name,fields]of Object.entries(translations)){
  const actual=mapItem({name});
  for(const [key,value]of Object.entries(fields))assert.equal(actual[key],value,name+' '+key);
 }
 const preserved=mapItem({name:'Little Mace',name_de:'Vorhandener Name',description_eng:'Existing text'});
 assert.equal(preserved.name_de,'Vorhandener Name');assert.equal(preserved.description_eng,'Existing text');
});
test('localized records preserve stable identities through later gameplay revisions',()=>{
 const catalog=JSON.parse(fs.readFileSync(new URL('../data/skills.json',import.meta.url)));
 for(const skill of catalog){const original=source.skills.find(s=>s.nr===skill.nr);if(original)assert.equal(skill._id,original._id);}
 for(const c of classes){
  const original=source.classes.find(x=>x.key===c.key);
  assert.equal(c.displayName,original.displayName);assert.equal(c.advancementName,original.advancementName);
  assert.deepEqual(c.baseStats,original.baseStats);
 }
 for(const name of ['Skeleton Guard','Oak Wood','Darkwood','Weidenbaum']){
  assert.ok(result.pending.some(p=>p.name===name));assert.equal(items.find(i=>i.name===name).description_de,undefined);
 }
});
