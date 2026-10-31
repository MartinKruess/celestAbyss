import test from 'node:test';
import assert from 'node:assert/strict';
import catalog from '../data/skills.json' with {type:'json'};
import {SkillDataModel} from '../models/skillSchema.js';
import {resolveSkillAtLevel} from '../services/skillLevel.js';
import {buildSkillTooltip} from '../services/skillTooltip.js';
import {buffUnavailableReason,buildMovementBuffRanks} from '../services/buffSkills.js';
const skill=catalog.find(s=>s.nr===169);
test('Inner Restlessness retains a single activation roll and exclusions through schema and rank resolution',async()=>{
 const model=new SkillDataModel(skill);await model.validate();
 const persisted=JSON.parse(JSON.stringify(model));
 for(let rank=1;rank<=10;rank++){
  const resolved=resolveSkillAtLevel(persisted,rank),effect=resolved.effects[0],range=effect.randomDamageRange;
  assert.equal(range.distribution,'uniformIntegerInclusive');
  assert.equal(range.distributionStatus,'defined');
  assert.equal(range.rollOnBuffActivation,true);
  assert.equal(range.reuseRollForEntireBuff,true);
  assert.equal(range.reuseRollForAllHitsAndTicks,true);
  assert.equal(range.rerollPerAttackAction,false);
  assert.equal(range.rerollPerSkillApplication,false);
  assert.equal(range.minimum+(rank-1)*range.minimumPerAdditionalLevel,13+(rank-1)*5);
  assert.equal(range.maximum+(rank-1)*range.maximumPerAdditionalLevel,31+(rank-1)*10);
  assert.equal(effect.appliesToBasicAttacks,false);
  assert.equal(effect.appliesToPeriodicDamage,true);
  assert.deepEqual(effect.damageTypes,['magical']);
  assert.equal(resolved.cd,70-(rank-1));
  assert.equal(resolved.mana,50+13*(rank-1));
  assert(Math.abs(resolved.dur-(30+(rank-1)*5/9))<1e-10);
 }
 assert.equal(buffUnavailableReason(skill),'');
 assert.equal(buildMovementBuffRanks(skill,'herbalist').length,10,'Confirmed random buff is connected through its activation snapshot');
});
test('Inner Restlessness description and rank columns describe the activation roll',()=>{
 const tooltip=buildSkillTooltip(skill);
 assert.match(tooltip.description,/beim Aktivieren einmal/);
 assert.match(tooltip.description,/gesamten Buffdauer/);
 assert.match(tooltip.description,/Autoangriffe und Begleiter sind ausgeschlossen/);
 const range=tooltip.tooltipRows.find(r=>r.key==='effect.0.range');
 assert.equal(range.values[0],'13–31');
 assert.equal(range.values.at(-1),'58–121');
 assert.doesNotMatch(skill.description_de,/je eigene magische Skillanwendung|Verteilung.*offen/);
});
