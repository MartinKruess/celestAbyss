import test from 'node:test';
import assert from 'node:assert/strict';
import catalog from '../data/skills.json' with {type:'json'};
import {buildProjectileRanks} from '../services/projectileSkills.js';
import {buildMovementBuffRanks} from '../services/buffSkills.js';
import {SkillDataModel} from '../models/skillSchema.js';
const skill=n=>catalog.find(s=>s.nr===n);
test('hunter attack effects retain rank scaling, landed-hit crit and Salve distribution',()=>{
  const rank=n=>buildProjectileRanks(skill(n),'hunter').at(-1);
  assert.equal(rank(86).arrowEffects.guaranteedCritical,true);
  assert.equal(rank(86).arrowEffects.attackSlowFraction,.075);
  assert.equal(rank(86).arrowEffects.movementSlowFraction,.05);
  assert.equal(rank(86).arrowEffects.slowSeconds,29);
  assert.equal(rank(97).arrowEffects.stunChance,.5);
  assert.equal(rank(97).arrowEffects.stunSeconds,3);
  assert.equal(rank(37).arrowEffects.heal,156);
  assert.deepEqual(rank(88).arrowWaves,[5,4,3]);
  assert.equal(rank(88).arrowEffects.areaRadiusCentimeters,400);
  assert.equal(rank(51).arrowEffects.guaranteedCritical,false);
});
test('poison and ancestors export flat rank damage with approved costs and no attack-stat addition',()=>{
  const poison=buildMovementBuffRanks(skill(152),'hunter');
  assert.deepEqual(poison.map(r=>r.arrowEffects.poisonDamage),[3,9,16,22,28,35,41,47,54,60]);
  assert.ok(poison.every(r=>r.arrowEffects.poisonChance===.03&&r.arrowEffects.poisonSeconds===3&&r.durationSeconds===600));
  assert.deepEqual(poison.at(-1).bonuses,[]);
  const ancestors=buildMovementBuffRanks(skill(157),'hunter');
  assert.equal(skill(157).effects[0].requiresOriginalTarget,false);
  assert.equal(skill(157).effects[0].affectsOnlyTriggerTarget,true);
  assert.equal(ancestors[0].arrowEffects.ancestorDamage,12);
  assert.equal(ancestors.at(-1).arrowEffects.ancestorDamage,120);
  assert.ok(ancestors.every(r=>r.arrowEffects.ancestorCount===2&&r.durationSeconds===12&&r.cooldownSeconds===90));
  for(const nr of [88,157]){
    const model=new SkillDataModel(skill(nr));
    assert.equal(model.validateSync(),undefined);
    if(nr===88){assert.equal(model.attackExecution.areaRadiusMeters,4);assert.equal(model.attackExecution.targetDistribution,'roundRobinBeforeRepeating');}
    if(nr===157){assert.equal(model.effects[0].additionalProjectileCount,2);assert.equal(model.astralVisualSettings.projectionCount,2);}
  }
});
