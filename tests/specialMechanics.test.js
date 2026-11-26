import test from 'node:test';import assert from 'node:assert/strict';
import catalog from '../data/skills.json' with {type:'json'};
import {buildMovementBuffRanks,normalizeActiveBuffs} from '../services/buffSkills.js';
import {buildProjectileRanks} from '../services/projectileSkills.js';
import {CharDataModel} from '../models/characterSchema.js';
const get=n=>catalog.find(s=>s.nr===n);
test('random buff exports complete integer ranges and preserves activation roll in saved state',()=>{
 const ranks=buildMovementBuffRanks(get(169),'herbalist');assert.deepEqual([ranks[0].randomDamageMinimum,ranks[0].randomDamageMaximum],[13,31]);assert.deepEqual([ranks.at(-1).randomDamageMinimum,ranks.at(-1).randomDamageMaximum],[58,121]);
 const b={number:169,level:10,remainingSeconds:15,rolledDamage:87};assert.deepEqual(normalizeActiveBuffs([b],[{number:169,level:10}]),[b]);
 for(const rolledDamage of [57,122,87.5,NaN])assert.throws(()=>normalizeActiveBuffs([{...b,rolledDamage}],[{number:169,level:10}]));
 const model=new CharDataModel({activeBuffs:[b]});assert.equal(model.activeBuffs[0].rolledDamage,87);
});
test('vitality exchange exports the confirmed rank fraction and preserves its one-time snapshot',()=>{
 assert.ok(Math.abs(buildMovementBuffRanks(get(175),'butcher').at(-1).vitalityExchangeFraction-.1)<1e-10);
 const b={number:175,level:10,remainingSeconds:10,exchangedVitality:12.5};assert.deepEqual(normalizeActiveBuffs([b],[{number:175,level:10}]),[b]);
 assert.throws(()=>normalizeActiveBuffs([{...b,exchangedVitality:-1}],[{number:175,level:10}]));
});
test('Kunai exports 1.5-second inclusive burst, 0.5-second interval and existing finisher ranks',()=>{
 const ranks=buildProjectileRanks(get(70),'villian');assert.equal(ranks.at(-1).burstWindowSeconds,1.5);assert.equal(ranks.at(-1).burstIntervalSeconds,.5);assert.equal(ranks.at(-1).burstUses,3);assert.equal(ranks.at(-1).burstThreshold,.06);assert.equal(ranks.at(-1).burstArmorIgnore,1);assert.equal(ranks.at(-1).cooldownSeconds,16);
 assert.equal(get(70).burstUsage.recheckHealthThresholdEachUse,true);
});
test('physical projectile ranks carry replay and individual hit rules without changing other shots',()=>{
 const r=buildProjectileRanks(get(184),'summoner').at(-1);assert.equal(r.delivery,'physicalProjectile');assert.equal(r.hitEffects.replayChance,.6);assert.equal(r.hitEffects.replaySeconds,15);assert.equal(r.hitEffects.replayFraction,.75);
 assert.equal(buildProjectileRanks(get(66),'summoner')[0].hitEffects.guaranteedCritical,true);
 assert.equal(get(130),undefined,'Retired guaranteed-hit projectile is no longer exported');
 assert.equal(buildProjectileRanks(get(262),'summoner')[0].hitEffects.penetrationBonus,20);
});
