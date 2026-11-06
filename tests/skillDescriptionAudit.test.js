import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';

const read=path=>JSON.parse(fs.readFileSync(new URL('../'+path,import.meta.url),'utf8'));
const audit=read('data/balancing/skill-description-audit.json');
const before=read(audit.backup+'/local-catalog.json');
const after=read('data/skills.json');
const tamingDecision=read('data/balancing/taming-multiplier-decision.json');
const mechanics=skill=>{
  const value=structuredClone(skill);
  delete value.description_de;
  delete value.description_eng;
  delete value.__v;
  return value;
};

test('recorded text corrections identify existing source records and contain bilingual replacements',()=>{
 for(const update of audit.updates){const original=before.find(s=>s.nr===update.nr);assert(original);const current=after.find(s=>s.nr===update.nr);if(current)assert.equal(current._id,original._id);assert.equal(typeof update.after.description_de,'string');assert.equal(typeof update.after.description_eng,'string');}
});

test('known obsolete cost and damage-channel claims are removed',()=>{
  const get=nr=>after.find(s=>s.nr===nr);
  assert.ok(!get(117).description_de.includes('Der physische Grundschaden'));
  assert.ok(!get(240).description_de.includes('kein zusätzlicher einmaliger Aktivierungspreis'));
  assert.ok(!get(240).description_eng.includes('Cast time zero'));
  for(const [nr,oldText]of [[163,'133 +62'],[175,'39 plus 16'],[242,'27 Mana auf Stufe 1']])assert.ok(!get(nr).description_de.includes(oldText));
});
