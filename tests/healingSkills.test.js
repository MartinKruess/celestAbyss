import test from 'node:test';
import assert from 'node:assert/strict';
import catalog from '../data/skills.json' with {type:'json'};
import {buildCharacterSkills} from '../services/characterSkills.js';
import {buildHealingRanks,healingSkills} from '../services/healingSkills.js';
const ranks=n=>buildHealingRanks(catalog.find(s=>s.nr===n),n===41?'luminet':n===71?'herbalist':'healer');
test('seven reviewed heals resolve every learned rank without attack or crit contributions',()=>{
 for(const n of healingSkills)for(const r of ranks(n)){
  assert.ok(r.pulses.length>0);assert.ok(r.mana>=0);assert.ok(!('criticalChance'in r));assert.ok(!('attackFactor'in r));
 }
 assert.deepEqual(ranks(41).at(-1).pulses,[{delay:0,flat:275,fraction:0}]);
 assert.deepEqual(ranks(58).at(-1).pulses,[{delay:0,flat:2700,fraction:.05}]);
 assert.equal(ranks(64).at(-1).pulses[0].flat,1540);
 assert.equal(ranks(71).at(-1).pulses[0].fraction,.05);
});
test('follow-up, regeneration and aura preserve exact pulse timing and boundary ticks',()=>{
 assert.deepEqual(ranks(78).at(-1).pulses,[{delay:0,flat:1035,fraction:0},{delay:1,flat:517.5,fraction:0}]);
 assert.deepEqual(ranks(124)[0].pulses.map(p=>p.delay),[3]);
 assert.deepEqual(ranks(124)[4].pulses.map(p=>p.delay),[3,6]);
 assert.deepEqual(ranks(124)[9].pulses.map(p=>p.delay),[3,6,9]);
 assert.deepEqual(ranks(124)[14].pulses.map(p=>p.delay),[3,6,9,12]);
 assert.deepEqual(ranks(124).at(-1).pulses.map(p=>p.delay),[3,6,9,12,15]);
 assert.equal(ranks(124).at(-1).pulses.reduce((s,p)=>s+p.flat,0),3000);
 assert.deepEqual(ranks(108).at(-1).pulses.map(p=>p.delay),[1,3,5,7,9,11]);
 assert.equal(ranks(108).at(-1).pulses.reduce((s,p)=>s+p.flat,0),600);
});
test('pet, sacrifice, resurrection and offensive healing remain gated; admission contains resolved healing',()=>{
 for(const n of [207,206,105,263]){const s=catalog.find(s=>s.nr===n);if(s)assert.deepEqual(buildHealingRanks(s,'healer'),[]);}
 const entry=buildCharacterSkills([catalog.find(s=>s.nr===124)],'healer',[{number:124,level:20}])[0];
 assert.equal(entry.healingRanks.length,20);assert.equal(entry.projectileRanks.length,0);assert.equal(entry.healingRanks.at(-1).mana,1050);
});
