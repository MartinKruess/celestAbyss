import test from 'node:test';import assert from 'node:assert/strict';
import catalog from '../data/skills.json' with {type:'json'};
import {buildMovementBuffRanks,normalizeActiveBuffs} from '../services/buffSkills.js';
import {buildCharacterSkills,buildSkillBonusCatalog,namesByClass} from '../services/characterSkills.js';
import {buildProjectileRanks} from '../services/projectileSkills.js';
import {normalizePlayState} from '../services/play.js';
const get=n=>catalog.find(s=>s.nr===n),near=(a,b)=>assert.ok(Math.abs(a-b)<1e-8);
test('Energy Outburst exports capacity, support, independent drain and confirmed lifetime',()=>{
 const r=buildMovementBuffRanks(get(34),'gladiator');assert.deepEqual(r.map(r=>r.shieldFraction),[.1,.1,.1,.1,.12,.12,.12,.12,.12,.15]);near(r[9].durationSeconds,20);assert.equal(r[9].basicAttackMultiplier,1.1);assert.equal(r[9].shieldManaFraction,.01);near(r[9].cooldownSeconds,90);
 const b={number:34,level:10,remainingSeconds:10,shieldRemaining:12,shieldSupport:false};assert.deepEqual(normalizeActiveBuffs([b],[{number:34,level:10}]),[b]);assert.throws(()=>normalizeActiveBuffs([{...b,shieldRemaining:0}],[{number:34,level:10}]));
});
test('Unbroken exports the complete lethal-damage phase without duplicating permanent damage',()=>{
 const r=buildMovementBuffRanks(get(177),'butcher');near(r[0].durationSeconds,20);near(r[9].durationSeconds,30);near(r[9].cooldownSeconds,300);near(r[9].movementFraction,.45);near(r[9].bonuses[0].amount,.2);assert.equal(r[9].reprieveHealthFraction,.8);assert.deepEqual(r[9].damageBonuses,[]);
});
test('Threat values and successful-hit taunt are connected without multiplying flat activation threat',()=>{
 for(const n of [19,55])assert.ok(buildProjectileRanks(get(n),'knight').every(r=>r.activationThreat===500));
 const r=buildProjectileRanks(get(94),'knight');assert.ok(!r[18].debuffs?.some(d=>d.kind==='taunt'));assert.equal(r[19].debuffs.find(d=>d.kind==='taunt').seconds,2);
 const p=buildMovementBuffRanks(get(158),'knight');assert.deepEqual(p.map(r=>r.threatMultiplier),[2,3]);assert.deepEqual(p.map(r=>r.manaDrainPerTick),[25,45]);assert.ok(p.every(r=>r.toggle&&r.durationSeconds===0));assert.equal(buildMovementBuffRanks(get(158),'gladiator').length,1);near(buildMovementBuffRanks(get(165),'herbalist').at(-1).threatMultiplier,.95);
});
test('Forgotten Spell alternatives cover every other Druid skill and keep purchased ranks and costs',()=>{
 const defs=catalog.filter(s=>s.charClass?.some(n=>namesByClass.druid.includes(n))),base=buildCharacterSkills(defs,'druid'),bonus=buildSkillBonusCatalog(defs,'druid');assert.equal(bonus.length,base.length-1);
 for(const b of bonus){const a=base.find(s=>s.number===b.number);assert.equal(b.maximumLevel,a.maximumLevel);assert.deepEqual(b.rankCosts,a.rankCosts);assert.deepEqual(b.requirements,a.requirements);}
 const a=base.find(s=>s.number===29),b=bonus.find(s=>s.number===29);assert.ok(b.projectileRanks.at(-1).baseDamage>a.projectileRanks.at(-1).baseDamage);assert.ok(b.projectileRanks[0].baseDamage>a.projectileRanks[0].baseDamage);assert.ok(!bonus.some(s=>s.number===222));
});
test('Dedicated saves persist target selection and last-stand cooldown with validation',()=>{
 const s={level:100,experience:0,moral:0,position:[0,0,0],skillpoints:0,learnedSkills:[{number:222,level:1},{number:29,level:10}],forgottenSpellTarget:29,unbrokenCooldownRemaining:123};const n=normalizePlayState(s);assert.equal(n.forgottenSpellTarget,29);assert.equal(n.unbrokenCooldownRemaining,123);assert.throws(()=>normalizePlayState({...s,forgottenSpellTarget:222}));assert.throws(()=>normalizePlayState({...s,forgottenSpellTarget:30}));assert.throws(()=>normalizePlayState({...s,unbrokenCooldownRemaining:-1}));
});
