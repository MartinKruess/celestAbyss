import test from 'node:test';
import assert from 'node:assert/strict';
import catalog from '../data/skills.json' with {type:'json'};
import {buildProjectileRanks} from '../services/projectileSkills.js';
import {targetDebuffs} from '../services/targetDebuffs.js';
const get=n=>catalog.find(s=>s.nr===n);
test('both shield breakers reach exactly thirty seconds on their maximum learned rank',()=>{
 for(const nr of [19,55])for(const key of ['knight','templar']){
  const ranks=buildProjectileRanks(get(nr),key);
  assert.equal(ranks.at(-1).debuffs.find(e=>e.kind==='stat').seconds,30);
  for(const [i,r] of ranks.entries())assert.ok(Math.abs(r.debuffs.find(e=>e.kind==='stat').value-(i+1)*.01)<1e-9);
 }
});
test('enemy modifiers and controls retain resolved rank values and durations',()=>{
 const defense=buildProjectileRanks(get(55),'knight').at(-1).debuffs;
 assert.equal(defense[0].stat,'magicalDefense');assert.ok(Math.abs(defense[0].value-.1)<1e-9);assert.equal(defense[0].seconds,30);
 const root=buildProjectileRanks(get(16),'herbalist').at(-1).debuffs[0];assert.equal(root.kind,'root');assert.equal(root.seconds,3);
 const slow=buildProjectileRanks(get(125),'herbalist').at(-1).debuffs[0];assert.ok(Math.abs(slow.value-.1)<1e-9);assert.equal(slow.seconds,5);
});
test('single target debuffs and implemented areas use catalog delivery; deferred mechanics stay gated',()=>{
 assert.equal(buildProjectileRanks(get(220),'druid').at(-1).debuffs[0].kind,'spellSuppression');
 assert.equal(buildProjectileRanks(get(61),'gladiator')[0].rangeCentimeters,200);
 for(const n of [9,100,103])assert.deepEqual(buildProjectileRanks(get(n),'herbalist'),[]);
 for(const n of [31,112]){
  const ranks=buildProjectileRanks(get(n),'herbalist');
  assert.equal(ranks.length,get(n).maxSkillLv);
  for(const rank of ranks){assert.equal(rank.areaExecution.number,n);assert.ok(rank.areaExecution.phases.length>0);}
 }
});
test('Ice Thorns adds a flat one-percent freeze to the initial hit at every rank',()=>{
 for (const key of ['healer','priest','druid','alchemist']) {
  const ranks=buildProjectileRanks(get(30),key);
  assert.equal(ranks.length,10);
  for (const rank of ranks) {
   assert.deepEqual(rank.debuffs.map(effect=>effect.kind),['root','dot','freeze']);
   const freeze=rank.debuffs[2];
   assert.equal(freeze.chance,.01);
   assert.equal(freeze.seconds,1);
   assert.notEqual(freeze.group,rank.debuffs[1].group);
  }
  const dot=ranks.at(-1).debuffs[1];
  assert.equal(dot.value,44);
  assert.equal(dot.seconds,4);
 }
 for (const number of [29,68]) {
  assert.ok(buildProjectileRanks(get(number),'healer').every(rank=>!rank.debuffs?.some(effect=>effect.kind==='freeze')));
 }
});
test('freeze protection shares the successful freeze roll and never applies independently',()=>{
 const d=buildProjectileRanks(get(46),'herbalist')[0].debuffs;assert.equal(d.length,2);
 assert.equal(d[0].chance,.5);assert.equal(d[1].kind,'reduction');assert.equal(d[1].value,.2);assert.equal(d[1].group,d[0].key);
});
test('Frost Shower carries a five-percent freeze on damaging waves without a separate area effect',()=>{
 const ranks=buildProjectileRanks(get(239),'healer');
 assert.equal(ranks.length,10);
 for(const rank of ranks){
  const freezes=rank.debuffs.filter(effect=>effect.kind==='freeze');
  assert.equal(freezes.length,1);
  assert.equal(freezes[0].chance,.05);
  assert.equal(freezes[0].seconds,1);
  assert.ok(rank.areaExecution.effects.every(effect=>effect.kind!=='freeze'));
 }
 assert.deepEqual(ranks.at(-1).areaExecution.phases.map(phase=>phase.at),[1.5,3,4.5,6,7.5]);
});
test('effect compiler rejects invalid effect magnitudes and ignores conditional passive triggers',()=>{
 assert.deepEqual(targetDebuffs(get(152)),[]);
 assert.throws(()=>targetDebuffs({nr:1,effects:[{key:'bad',type:'statModifier',target:'enemy',stat:'pdef',value:-2,unit:'fraction',durationSeconds:2}]}));
});
