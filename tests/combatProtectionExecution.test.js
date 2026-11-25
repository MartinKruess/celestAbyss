import test from 'node:test';import assert from 'node:assert/strict';
import catalog from '../data/skills.json' with {type:'json'};
import {buildProtectionRanks,buildReactiveCritRanks,buildSuccessfulAttackRanks} from '../services/combatProtection.js';
import {buildMovementBuffRanks,normalizeActiveBuffs} from '../services/buffSkills.js';
import {targetDebuffs} from '../services/targetDebuffs.js';
const get=n=>catalog.find(s=>s.nr===n);
test('Detoxification and Purification export the existing exact rank values',()=>{
 const detox=buildMovementBuffRanks(get(167),'herbalist');assert.equal(detox[0].poisonResistance,.3);assert.equal(detox.at(-1).poisonResistance,.75);assert.equal(detox.at(-1).durationSeconds,55);
 const p=buildProtectionRanks(get(260),'luminet').at(-1);assert.ok(Math.abs(p.poisonDamageReduction-.1)<1e-10);assert.ok(Math.abs(p.darknessDamageReduction-.05)<1e-10);assert.ok(Math.abs(p.curseResistance-.05)<1e-10);
 const dot=targetDebuffs({nr:1,effects:[{key:'p',type:'periodicDamage',target:'enemy',value:10,unit:'flat',damageSchool:'poison',addsCasterMagicalAttack:false,durationSeconds:3,intervalSeconds:1,firstTickAfterSeconds:1}]})[0];assert.equal(dot.status,'poison');assert.equal(dot.damageSchool,'poison');
});
test('Reactive critical-hit passive and own basic attack synergy preserve exact values',()=>{
 const r=buildReactiveCritRanks(get(247),'adventurer').at(-1);assert.equal(r.chance,.25);assert.equal(r.heal,62);assert.equal(r.buff.durationSeconds,15);assert.equal(r.buff.cooldownSeconds,44);assert.deepEqual(r.buff.bonuses.map(v=>v.amount),[50,50,25]);
 const traitor=buildMovementBuffRanks(get(189),'villian');assert.equal(traitor[3].basicAttackManaGain,0);assert.equal(traitor[4].basicAttackManaGain,12);assert.deepEqual(traitor[4].requiredActiveSkills,[189,238]);
});
test('Permafrost exports a persistent indefinite toggle and the confirmed new-cooldown rule',()=>{
 const ranks=buildMovementBuffRanks(get(240),'healer');assert.deepEqual(ranks.map(r=>r.manaDrainPerTick),[13,21,29]);assert.deepEqual(ranks.map(r=>r.iceCooldownReduction),[2,4,6]);assert.deepEqual(ranks.map(r=>r.freezeDurationBonus),[.5,1,1.5]);assert.ok(ranks.every(r=>r.toggle&&r.durationSeconds===0&&r.minimumIceCooldownSeconds===1&&r.freezeChanceBonus===.01));assert.equal(get(240).toggleSettings.affectsRunningCooldowns,false);
 assert.deepEqual(ranks.map(r=>r.cooldownSeconds),[60,60,60]);
 const b={number:240,level:3,remainingSeconds:0};assert.deepEqual(normalizeActiveBuffs([b],[{number:240,level:3}]),[b]);assert.throws(()=>normalizeActiveBuffs([{...b,remainingSeconds:1}],[{number:240,level:3}]));
});
test('Fiery Passion exports one successful-action trigger and fixed basic-attack-only support',()=>{
 const r=buildSuccessfulAttackRanks(get(257),'shaman').at(-1);assert.ok(Math.abs(r.chance-.05)<1e-10);assert.equal(r.manaBelowFraction,.5);assert.equal(r.buff.successfulBasicMagicDamage,20);assert.equal(r.buff.successfulBasicManaGain,5);assert.equal(r.buff.durationSeconds,10);assert.equal(r.buff.cooldownSeconds,81);
});
