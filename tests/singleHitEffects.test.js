import test from 'node:test';
import assert from 'node:assert/strict';
import catalog from '../data/skills.json' with {type:'json'};
import {buildProjectileRanks} from '../services/projectileSkills.js';
const ranks=(n,c)=>buildProjectileRanks(catalog.find(s=>s.nr===n),c);
test('single-hit healing and critical rating preserve catalog rank values without becoming permanent stats',()=>{
 const heal=ranks(17,'villian');assert.equal(heal[0].hitEffects.healDamageFraction,.02);assert.ok(Math.abs(heal.at(-1).hitEffects.healDamageFraction-.065)<1e-10);
 assert.deepEqual(ranks(234,'butcher').map(r=>r.hitEffects.critRatingBonus),[20,40,60,80,100]);
 assert.equal(ranks(27,'villian')[0].hitEffects.critRatingBonus,0);
});
test('punishing light and prison export exact eligible types, basis, school and vulnerability duration',()=>{
 const light=ranks(213,'luminet').at(-1).hitEffects;
 assert.equal(light.creatureBonusBase,1255);assert.equal(light.creatureBonusFraction,.05);assert.deepEqual(light.creatureTypes,['dark','demon']);assert.equal(light.damageSchool,'light');
 const prison=ranks(218,'luminet');
 assert.deepEqual(prison.map(r=>r.debuffs.find(e=>e.kind==='lightVulnerability').value),[.01,.02,.03]);
 assert.deepEqual(prison.map(r=>r.debuffs.find(e=>e.kind==='lightVulnerability').seconds),[1,2,4]);
 assert.equal(ranks(49,'herbalist')[0].hitEffects.damageSchool,'');
});
test('draining arrow already exports fixed healing on successful arrow hits',()=>{
 const arrow=ranks(37,'hunter');assert.equal(arrow[0].arrowEffects.heal,48);assert.equal(arrow.at(-1).arrowEffects.heal,156);assert.equal(arrow[0].hitEffects.healDamageFraction,0);
});

test('additional simple single hits use existing damage and control execution',()=>{
 assert.equal(ranks(111,'villian')[0].baseDamage,333);
 assert.equal(ranks(111,'villian')[0].rangeCentimeters,200);
 assert.equal(ranks(89,'butcher').at(-1).debuffs[0].seconds,3);
 assert.equal(ranks(115,'villian').at(-1).debuffs[0].kind,'paralysis');
 assert.equal(ranks(115,'villian').at(-1).debuffs[0].seconds,.5);
});
test('life drainer heals fixed HP at each rank and adds damage healing only at maximum rank',()=>{
 const all=ranks(72,'ritualist');assert.equal(all[0].hitEffects.healFlat,35);assert.equal(all[0].hitEffects.healDamageFraction,0);
 assert.equal(all.at(-1).hitEffects.healFlat,350);assert.equal(all.at(-1).hitEffects.healDamageFraction,.02);
 assert.ok(catalog.find(s=>s.nr===72).effects.every(e=>e.requiresSuccessfulHit));
 assert.ok(!catalog.find(s=>s.nr===213).description_de.includes('Weitere berechtigte'));
});
