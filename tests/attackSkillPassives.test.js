import test from 'node:test';
import assert from 'node:assert/strict';
import catalog from '../data/skills.json' with {type:'json'};
import {buildAttackSacrificeRanks} from '../services/attackSkillPassives.js';
import {buildCharacterSkills} from '../services/characterSkills.js';
test('Sacrifice exports exact executable fractions for every learned rank without tooltip parsing',()=>{
 const skill=catalog.find(s=>s.nr===83),before=JSON.stringify(skill);
 const ranks=buildAttackSacrificeRanks(skill,'ritualist');assert.equal(ranks.length,10);
 ranks.forEach((r,i)=>{assert(Math.abs(r.healthFraction-.0005*(i+1))<1e-12);assert(Math.abs(r.damageFraction-.001*(i+1))<1e-12);});
 const exported=buildCharacterSkills([skill],'ritualist',[{number:83,level:10}])[0];
 assert.deepEqual(exported.attackSacrificeRanks,ranks);assert.equal(exported.learnedLevel,10);
 assert.equal(JSON.stringify(skill),before);
 assert.deepEqual(buildAttackSacrificeRanks(catalog.find(s=>s.nr===42),'knight'),[]);
 const unresolved=structuredClone(skill);delete unresolved.attackSacrificeSettings.lethalCostPolicy;
 assert.throws(()=>buildAttackSacrificeRanks(unresolved,'ritualist'),/Unresolved/);
});
