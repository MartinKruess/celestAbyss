import test from 'node:test';import assert from 'node:assert/strict';
import catalog from '../data/skills.json' with {type:'json'};
import {buildPassiveCooldownReductions,buildPassiveHealthDrainRanks} from '../services/attackSkillPassives.js';
import {buildCharacterSkills} from '../services/characterSkills.js';
test('Permanent passives export resolved recharge and lethal burnout ranks',()=>{
 const recharge=catalog.find(s=>s.nr===123),burn=catalog.find(s=>s.nr===214);
 assert.deepEqual(buildPassiveCooldownReductions(recharge,'herbalist'),[5,8,12]);
 const ranks=buildPassiveHealthDrainRanks(burn,'ritualist');assert.equal(ranks.length,10);
 ranks.forEach((r,i)=>assert.deepEqual(r,{magicalAttack:4*(i+1),health:18+6*i,intervalSeconds:1.5}));
 const exported=buildCharacterSkills([burn],'ritualist',[{number:214,level:10}])[0];assert.deepEqual(exported.passiveHealthDrainRanks,ranks);
 assert.deepEqual(exported.passiveStats,[],'Do not grant the same bonus a second time through ordinary stat columns');
 const unknown=structuredClone(burn);delete unknown.effects[1].canKillCaster;assert.throws(()=>buildPassiveHealthDrainRanks(unknown,'ritualist'),/Unresolved/);
});
