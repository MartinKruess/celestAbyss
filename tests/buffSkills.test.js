import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { buildMovementBuffRanks, normalizeActiveBuffs, buffUnavailableReason } from '../services/buffSkills.js';
import { buildCharacterSkills } from '../services/characterSkills.js';
const skill=JSON.parse(fs.readFileSync(new URL('../data/skills.json',import.meta.url))).find(s=>s.nr===191);
test('Quick Feet exports the learned-rank numeric buff contract for both classes',()=>{
  for(const key of ['villian','summoner']) {
    const ranks=buildMovementBuffRanks(skill,key);
    assert.deepEqual(ranks.map(r=>r.movementPoints),[1,5.5,10]);
    assert.deepEqual(ranks.map(r=>r.mana),[47,66,85]);
    assert.ok(ranks.every(r=>r.castSeconds===.2&&r.durationSeconds===600&&r.cooldownSeconds===60));
    const exported=buildCharacterSkills([skill],key,[{number:191,level:2}])[0];
    assert.deepEqual(exported.movementBuffRanks,ranks);
    assert.equal(exported.learnedLevel,2);
    assert.deepEqual(exported.tooltipRows.find(r=>r.key==='stat.movementSpeed').values,['+1 cm/s','+5,5 cm/s','+10 cm/s']);
  }
  assert.deepEqual(buildMovementBuffRanks({...skill,effectKind:'movement'},'villian'),[]);
  assert.deepEqual(buildMovementBuffRanks({...skill,dur:NaN},'villian'),[]);
});

const catalog=JSON.parse(fs.readFileSync(new URL('../data/skills.json',import.meta.url)));
test('all common buffs export every class rank with bounded costs and explicit special-mechanic exclusions',()=>{
  const keys=['adventurer','gladiator','knight','herbalist','druid','healer','luminet','summoner','ritualist','villian','butcher','shaman'];
  let supported=0;
  for(const s of catalog.filter(s=>['buff','selfBuff'].includes(s.type))) {
    if(buffUnavailableReason(s)){assert.deepEqual(buildMovementBuffRanks(s),[]);continue;}
    supported++;
    for(const key of keys)for(const r of buildMovementBuffRanks(s,key)) {
      assert.ok((r.toggle?r.durationSeconds===0:r.durationSeconds>0)&&r.durationSeconds<=86400);
      assert.ok(r.mana>=0&&r.castSeconds>=0&&r.cooldownSeconds>=0);
      assert.ok(r.bonuses.every(b=>Number.isFinite(b.amount)&&b.sourceAttribute===''));
    }
  }
  assert.equal(supported,52);
  assert.equal(buffUnavailableReason(catalog.find(s=>s.nr===175)),'');
});
test('fractional attack speed stays additive; raw points are normalized exactly once; movement keeps its own units',()=>{
  const ranks=nr=>buildMovementBuffRanks(catalog.find(s=>s.nr===nr));
  const last=nr=>ranks(nr).at(-1);
  assert.equal(last(223).bonuses.find(b=>b.key==='attackSpeed').amount,.1);
  assert.equal(last(223).bonuses.find(b=>b.key==='attackSpeed').fraction,false);
  assert.equal(last(223).movementPoints,5);
  assert.ok(Math.abs(last(238).bonuses.find(b=>b.key==='attackSpeed').amount-.1)<1e-12);
  assert.ok(Math.abs(last(80).movementFraction-.1)<1e-12);
  assert.equal(last(80).movementPoints,0);
  assert.equal(last(242).bonuses.find(b=>b.key==='maxMana').amount,300);
  assert.equal(ranks(238)[0].cooldownSeconds,120);
  assert.equal(last(242).durationSeconds,600);
});
test('class variants and skill-only damage preserve their scope',()=>{
  const wild=catalog.find(s=>s.nr===149);
  assert.deepEqual(buildMovementBuffRanks(wild,'adventurer').map(r=>r.bonuses.find(b=>b.key==='physicalAttack').amount),[20,30,40]);
  assert.deepEqual(buildMovementBuffRanks(wild,'shaman').map(r=>r.bonuses.find(b=>b.key==='physicalAttack').amount),[30,45,60]);
  const fire=buildMovementBuffRanks(catalog.find(s=>s.nr===224)).at(-1);
  assert.deepEqual(fire.bonuses,[]);
  assert.deepEqual(fire.damageBonuses.map(b=>b.amount),[180,81]);
  const school=buildMovementBuffRanks(catalog.find(s=>s.nr===178)).at(-1);
  assert.deepEqual(school.damageBonuses[0].skillNumbers,[48,49,110]);
});
test('several different persisted buffs are accepted without allowing duplicates or excessive duration',()=>{
  const buffs=[{number:191,level:3,remainingSeconds:500},{number:197,level:10,remainingSeconds:1700},{number:238,level:10,remainingSeconds:10}];
  const learned=buffs.map(({number,level})=>({number,level}));
  assert.deepEqual(normalizeActiveBuffs(buffs,learned),buffs);
  assert.throws(()=>normalizeActiveBuffs([...buffs,buffs[0]],learned),/INVALID_ACTIVE_BUFFS/);
  assert.throws(()=>normalizeActiveBuffs([{number:238,level:10,remainingSeconds:21}],learned),/INVALID_ACTIVE_BUFFS/);
});
test('persisted buffs accept only bounded, learned Quick Feet ranks and remaining time',()=>{
  const b={number:191,level:2,remainingSeconds:123.5};
  assert.deepEqual(normalizeActiveBuffs([b],[{number:191,level:3}]),[b]);
  for(const bad of [{...b,remainingSeconds:0},{...b,remainingSeconds:601},{...b,remainingSeconds:NaN},{...b,level:4},{...b,number:80},{...b,movementPoints:10000}])
    assert.throws(()=>normalizeActiveBuffs([bad],[{number:191,level:3}]),/INVALID_ACTIVE_BUFFS/);
  assert.throws(()=>normalizeActiveBuffs([b],[]),/INVALID_ACTIVE_BUFFS/);
  assert.throws(()=>normalizeActiveBuffs([b],[{number:191,level:1}]),/INVALID_ACTIVE_BUFFS/);
  assert.throws(()=>normalizeActiveBuffs([b,b],[{number:191,level:3}]),/INVALID_ACTIVE_BUFFS/);
});
