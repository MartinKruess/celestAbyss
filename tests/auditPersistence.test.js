import test from 'node:test';
import assert from 'node:assert/strict';
import { normalizePlayState } from '../services/play.js';
import { normalizeActiveBuffs, buildMovementBuffRanks } from '../services/buffSkills.js';
import catalog from '../data/skills.json' with {type:'json'};

test('Forgotten Spell buff retains its activation bonus after selection changes and at purchased cap',()=>{
  const definition=catalog.find(s=>s.nr===6);
  for(const level of [1,definition.maxSkillLv]) {
    const ranks=buildMovementBuffRanks({...definition,_runtimeLevelBonus:1},'druid');
    const buff={number:6,level,bonusLevels:1,remainingSeconds:ranks[level-1].durationSeconds};
    const learned=[{number:6,level},{number:222,level:1},{number:7,level:1}];
    assert.deepEqual(normalizeActiveBuffs([buff],learned),[buff]);
    const state={position:[0,0,0],level:40,experience:0,skillpoints:0,moral:0,learnedSkills:learned,forgottenSpellTarget:7,activeBuffs:[buff]};
    assert.deepEqual(normalizePlayState(state).activeBuffs,[buff]);
    assert.throws(()=>normalizeActiveBuffs([{...buff,bonusLevels:2}],learned));
    assert.throws(()=>normalizeActiveBuffs([buff],learned.filter(s=>s.number!==222)));
    assert.throws(()=>normalizeActiveBuffs([{...buff,bonusLevels:0}],learned));
  }
});

test('saved cooldowns preserve absolute expiry and delayed start; malformed or duplicate records fail',()=>{
  const c={number:32,duration:60,startsAtUtc:1800000010,untilUtc:1800000070};
  const state={position:[0,0,0],level:1,experience:0,skillpoints:0,moral:0,skillCooldowns:[c]};
  assert.deepEqual(normalizePlayState(state).skillCooldowns,[c]);
  for(const skillCooldowns of [[c,c],[{...c,duration:-1}],[{...c,untilUtc:c.untilUtc+1}],[{...c,startsAtUtc:NaN}]])
    assert.throws(()=>normalizePlayState({...state,skillCooldowns}),/INVALID_SKILL_COOLDOWNS/);
});
