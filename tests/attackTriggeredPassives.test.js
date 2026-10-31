import test from 'node:test';import assert from 'node:assert/strict';
import catalog from '../data/skills.json' with {type:'json'};
import {buildAttackTriggeredPassiveRanks} from '../services/attackTriggeredPassives.js';
import {normalizeActiveBuffs} from '../services/buffSkills.js';
test('Confirmed own-attack passive ranks retain exact chances, thresholds and effects',()=>{
 const build=(n,key)=>buildAttackTriggeredPassiveRanks(catalog.find(s=>s.nr===n),key);
 const adrenaline=build(6,'druid');assert.equal(adrenaline.length,5);assert.equal(adrenaline[0].chance,.05);assert.deepEqual(adrenaline[0].healthThresholds,[]);
 assert.equal(adrenaline[4].buff.bonuses.find(b=>b.key==='strength').amount,.05);assert.equal(adrenaline[4].buff.bonuses.find(b=>b.key==='intelligence').fraction,true);
 assert.equal(adrenaline[4].buff.durationSeconds,30);assert.equal(adrenaline[4].buff.cooldownSeconds,102);
 const awakening=build(42,'knight');assert.deepEqual(awakening[9].healthThresholds,[{belowFraction:.3,chance:1}]);assert(Math.abs(awakening[9].buff.incomingDamageReduction-.1)<1e-12);
 const survival=build(114,'adventurer');assert.equal(survival[4].buff.bonuses.find(b=>b.key==='strength').amount,7);assert.equal(survival[4].buff.bonuses.find(b=>b.key==='physicalDefense').amount,54);
 assert.deepEqual(survival[4].healthThresholds,[{belowFraction:.1,chance:.3},{belowFraction:.2,chance:.1},{belowFraction:.3,chance:.05}]);
 const winner=build(176,'butcher');assert.deepEqual(winner[9].healthThresholds,[{belowFraction:.15,chance:.8}]);assert.equal(winner[9].buff.bonuses.find(b=>b.key==='vitality').amount,21);
});
test('Temporary automatic passive buffs use the ordinary persisted buff contract',()=>{
 const b={number:6,level:5,remainingSeconds:30};assert.deepEqual(normalizeActiveBuffs([b],[{number:6,level:5}]),[b]);
 assert.throws(()=>normalizeActiveBuffs([{...b,remainingSeconds:31}],[{number:6,level:5}]));
 assert.throws(()=>normalizeActiveBuffs([b],[]));
});
