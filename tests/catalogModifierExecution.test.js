import test from 'node:test';import assert from 'node:assert/strict';
import catalog from '../data/skills.json' with {type:'json'};
import {buildTargetedModifierRanks} from '../services/targetedSkillPassives.js';
import {buildProjectileRanks} from '../services/projectileSkills.js';
const get=n=>catalog.find(s=>s.nr===n);
test('Burn is single target, status-only, ten delayed ticks and no character attack or initial damage',()=>{
 const r=buildProjectileRanks(get(202),'shaman').at(-1);assert.equal(get(202).attackExecution.targetMode,'singleEnemy');assert.equal(r.delivery,'status');assert.equal(r.baseDamage,0);
 assert.equal(r.debuffs[0].value,106);assert.equal(r.debuffs[0].seconds,10);assert.equal(r.debuffs[0].firstTick,1);assert.equal(r.debuffs[0].interval,1);assert.equal(r.mana,159);
});
test('learned passive ranks carry exact modifiers and permanent cooldown reduction remains single sourced',()=>{
 assert.deepEqual(buildTargetedModifierRanks(get(123),'herbalist'),[]);
 assert.deepEqual(buildTargetedModifierRanks(get(54),'herbalist'),[]);
 assert.equal(buildTargetedModifierRanks(get(67),'villian').at(-1).effects[0].value,.03);
 const sylph=buildTargetedModifierRanks(get(253),'druid').at(-1).effects;
 assert.equal(sylph.find(e=>e.skillNumber===125&&e.kind==='cooldownSeconds').value,5);
 assert.equal(sylph.find(e=>e.skillNumber===221&&e.kind==='castSeconds').value,.1);
 const salamander=buildTargetedModifierRanks(get(254),'shaman').at(-1).effects;
 assert.equal(salamander.find(e=>e.skillNumber===202&&e.kind==='damageFraction').value,.03);
 assert.equal(salamander.find(e=>e.skillNumber===0&&e.kind==='manaFraction').value,.03);
 const rose=buildTargetedModifierRanks(get(261),'druid').at(-1).effects[0];assert.equal(rose.value,185);assert.equal(rose.physical,false);assert.equal(rose.magical,true);assert.equal(rose.replacementName,'Dornige Eisranken');
});
