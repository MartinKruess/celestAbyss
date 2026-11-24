import test from 'node:test';import assert from 'node:assert/strict';
import catalog from '../data/skills.json' with {type:'json'};
import {buildTargetProcRanks,targetPassiveSchools} from '../services/targetPassives.js';
import {buildCharacterSkills} from '../services/characterSkills.js';
import {normalizeActiveBuffs} from '../services/buffSkills.js';
test('Target passives export exact rank rules and explicit schools',()=>{
 const get=n=>catalog.find(s=>s.nr===n),build=(n,key)=>buildTargetProcRanks(get(n),key);
 const energy=build(32,'herbalist');assert.equal(energy.length,10);
 assert.equal(energy[0].chance,.15);assert(Math.abs(energy[9].chance-.2)<1e-12);
 assert.equal(energy[9].selfIntelligence,11);assert.equal(energy[9].defenseReduction,.1);assert.equal(energy[9].everyAttackActions,3);assert.equal(energy[9].durationSeconds,30);
 const frost=build(54,'healer');assert.equal(frost[0].chance,.0125);assert.equal(frost[9].chance,.1);assert.equal(frost[9].tickDamage,131);assert.equal(frost[9].iceDamageFraction,.02);
 assert.ok(frost.every(r=>r.durationSeconds===1&&r.tickDurationSeconds===2&&r.tickSeconds===1));
 build(84,'herbalist').forEach((r,i)=>{assert(Math.abs(r.chance-(i+1)*.01)<1e-12);assert.equal(r.durationSeconds,3);assert.equal(r.cooldownSeconds,30);});
 assert.deepEqual(targetPassiveSchools(29),['ice']);assert.deepEqual(targetPassiveSchools(56),['electric']);assert.deepEqual(targetPassiveSchools(69),['electric']);assert.deepEqual(targetPassiveSchools(201),[]);
 const s=buildCharacterSkills([get(32)],'herbalist',[{number:32,level:10}])[0];assert.equal(s.movementBuffRanks[9].bonuses[0].amount,11);
 const b={number:32,level:10,remainingSeconds:30};assert.deepEqual(normalizeActiveBuffs([b],[{number:32,level:10}]),[b]);
});
