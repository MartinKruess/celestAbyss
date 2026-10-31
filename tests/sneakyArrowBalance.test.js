import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {resolveSkillAtLevel} from '../services/skillLevel.js';
import {buildSkillTooltip} from '../services/skillTooltip.js';
import {SkillDataModel} from '../models/skillSchema.js';
const catalog=JSON.parse(fs.readFileSync(new URL('../data/skills.json',import.meta.url)));
const skill=catalog.find(s=>s.nr===184);
test('Sneaky Arrow resolves all ten confirmed ranks after schema roundtrip',async()=>{
 const record=new SkillDataModel(skill);await record.validate();
 const persisted=JSON.parse(JSON.stringify(record));
 const before=JSON.stringify(persisted);
 for(let rank=1;rank<=10;rank++){
  const resolved=resolveSkillAtLevel(persisted,rank),effect=resolved.effects[0],fraction=(rank-1)/9;
  assert(Math.abs(effect.hitChance-(.5+.1*fraction))<1e-10);
  assert(Math.abs(effect.durationSeconds-(5+10*fraction))<1e-10);
  assert(Math.abs(effect.value-(.6+.15*fraction))<1e-10);
  assert.equal(effect.progressionStatus,'defined');
  assert.equal(effect.damageSource,'caster');
  assert.equal(effect.damageBasis,'actualHealthDamage');
  assert.equal(effect.applyMitigationAgain,false);
  assert.equal(effect.excludeReplayDamage,true);
  assert.equal(effect.cancelOnCasterDeath,true);
  assert.equal(effect.cancelOnTargetDeath,true);
  assert.equal(resolved.dur,effect.durationSeconds);
  assert.equal(resolved.cd,120-2*(rank-1));
 }
 assert.equal(JSON.stringify(persisted),before,'Resolving ranks must not alter the definition');
 assert.equal(resolveSkillAtLevel(persisted,10).effects[0].value*20000,15000);
});
test('Sneaky Arrow tooltip uses separate proc chance and the new collection endpoints',()=>{
 const tooltip=buildSkillTooltip(skill);
 const values=key=>tooltip.tooltipRows.find(row=>row.key===key)?.values;
 assert.equal(values('effect.0')[0],'60 % des verursachten Lebensschadens');
 assert.equal(values('effect.0').at(-1),'75 % des verursachten Lebensschadens');
 assert.equal(values('effect.0.chance')[0],'50 %');
 assert.equal(values('effect.0.chance').at(-1),'60 %');
 assert.notEqual(values('effect.0.chance')[1],values('effect.0.chance')[0]);
});
