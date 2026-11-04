import test from 'node:test';
import assert from 'node:assert/strict';
import {buildProjectileRanks} from '../services/projectileSkills.js';
import {defaultHudProfile,normalizeHudProfile} from '../services/hudProfile.js';
import catalog from '../data/skills.json' with {type:'json'};
import basicAttacks from '../data/basic-attack-execution.json' with {type:'json'};
import basicMelee from '../data/basic-melee-execution.json' with {type:'json'};
import shieldSkills from '../data/shield-skill-execution.json' with {type:'json'};

test('knight shield skills preserve rank costs and distinguish charge acquisition from melee impact',()=>{
 for(const entry of shieldSkills.skills){
  const skill=catalog.find(s=>s.nr===entry.number);
  for(const key of ['knight','templar']){
   const ranks=buildProjectileRanks(skill,key);assert.equal(ranks.length,skill.maxSkillLv);
   assert.equal(ranks[0].baseDamage,skill.patk);assert.equal(ranks[0].mana,skill.mana);
   assert.equal(ranks[0].cooldownSeconds,skill.cd);assert.equal(ranks[0].castSeconds,.1);
   for(const rank of ranks){assert.equal(rank.delivery,entry.delivery);assert.equal(rank.rangeCentimeters,entry.rangeCentimeters);assert.equal(rank.damageType,'physical');}
  }
 }
 for(const nr of [23,94,95])assert.deepEqual(buildProjectileRanks(catalog.find(s=>s.nr===nr),'hunter'),[]);
});

test('projectile transport resolves rank and class overrides without tooltip parsing',()=>{
 const skill={nr:36,type:'skill',maxSkillLv:2,matk:25,mana:6,cd:2.6,castTimeSeconds:.15,
  statScaling:{matk:{type:'linear',base:25,perLevel:20}},resourceCosts:[{resource:'mana',unit:'flat',scaling:{type:'linear',base:6,perLevel:5}}],
  classCombatOverrides:{luminet:{matk:63,cd:12,castTimeSeconds:.1,statScaling:{matk:{type:'linear',base:63,perLevel:24}}}}};
 assert.deepEqual(buildProjectileRanks(skill,'healer').map(({hitEffects,...rank})=>rank),[{baseDamage:25,mana:6,castSeconds:.15,cooldownSeconds:2.6},{baseDamage:45,mana:11,castSeconds:.15,cooldownSeconds:2.6}]);
 assert.equal(buildProjectileRanks(skill,'luminet')[1].baseDamage,87);
 assert.equal(buildProjectileRanks(skill,'luminet')[0].castSeconds,.1);
 assert.deepEqual(buildProjectileRanks({...skill,nr:69},'luminet'),[]);
 assert.throws(()=>buildProjectileRanks({...skill,cd:NaN},'healer'));
});
test('new hotbars start unlocked and retain an explicitly saved lock',()=>{
 assert.equal(defaultHudProfile().fastSettings.toolbar.isLocked,false);
 const saved=defaultHudProfile();saved.fastSettings.toolbar.isLocked=true;
 assert.equal(normalizeHudProfile(saved).fastSettings.toolbar.isLocked,true);
});

test('hunter shots preserve physical ranks and Salve, with fire shared by night hunter',()=>{
 for(const nr of [37,51,86,88,97,121]){
  const skill=catalog.find(s=>s.nr===nr),ranks=buildProjectileRanks(skill,'hunter');
  assert.equal(ranks.length,skill.maxSkillLv);
  assert.equal(ranks[0].baseDamage,skill.patk);
  for(const rank of ranks){assert.ok(rank.mana>=0&&rank.castSeconds>=0&&rank.cooldownSeconds>0);assert.ok(rank.arrowWaves.length>0);}
  if(nr!==51)assert.deepEqual(buildProjectileRanks(skill,'summoner'),[]);
 }
 const waves=buildProjectileRanks(catalog.find(s=>s.nr===88),'hunter').map(r=>r.arrowWaves);
 assert.deepEqual(waves,[[3],[3,3],[4,3],[4,4],[5,4,3]]);
 for(const nr of [63])assert.deepEqual(buildProjectileRanks(catalog.find(s=>s.nr===nr),'hunter'),[]);
});

test('reviewed simple spells use the same rank transport and preserve class variants',()=>{
 for(const entry of basicAttacks.skills){
  const skill=catalog.find(s=>s.nr===entry.number);
  assert.equal(skill.type,'skill');assert.equal(skill.damageType,'magical');assert.ok(skill.matk>0);
  assert.ok(!skill.attackArea);assert.ok(!(skill.effects??[]).some(e=>e.type==='periodicDamage'));
  const ranks=buildProjectileRanks(skill,'herbalist');
  assert.ok(ranks.length>0,entry.name);assert.equal(ranks[0].baseDamage,skill.matk);
  for(const rank of ranks)for(const key of ['baseDamage','mana','castSeconds','cooldownSeconds'])assert.ok(Number.isFinite(rank[key])&&rank[key]>=0);
 }
 const water=buildProjectileRanks(catalog.find(s=>s.nr===16),'herbalist');
 assert.equal(water[2].baseDamage,89);assert.equal(water[2].mana,22);assert.equal(water[2].castSeconds,.2);
 for(const nr of [9,13,103,105,219,229,249,256])assert.deepEqual(buildProjectileRanks(catalog.find(s=>s.nr===nr),'herbalist'),[]);
 const wind=catalog.find(s=>s.nr===221);
 assert.equal(buildProjectileRanks(wind,'herbalist').length,10);assert.equal(buildProjectileRanks(wind,'druid').length,20);
});

test('simple physical hits carry explicit short-range delivery and keep unsupported skills gated',()=>{
 for(const entry of basicMelee.skills){
  const skill=catalog.find(s=>s.nr===entry.number),ranks=buildProjectileRanks(skill,'villian');
  assert.ok(ranks.length>0,entry.name);assert.equal(ranks[0].baseDamage,skill.patk);
  assert.equal(skill.damageType,'physical');assert.ok(!skill.attackArea);
  for(const rank of ranks){assert.equal(rank.delivery,'direct');assert.equal(rank.damageType,'physical');assert.equal(rank.rangeCentimeters,200);}
 }
 for(const nr of [...basicMelee.deferredMovementSkills,3,15,39,98,248,256])assert.deepEqual(buildProjectileRanks(catalog.find(s=>s.nr===nr),'villian'),[]);
 const magical=buildProjectileRanks(catalog.find(s=>s.nr===16),'herbalist')[0];assert.equal(magical.delivery,undefined);
});


test('night hunter shared fire, double shot and explosive charges use reviewed rank data',()=>{
 for(const key of ['summoner','soulseeker']){
  const fire=buildProjectileRanks(catalog.find(s=>s.nr===51),key);
  assert.ok(fire.length);assert.equal(fire[0].baseDamage,67);assert.deepEqual(fire[0].arrowWaves,[1]);
  const double=buildProjectileRanks(catalog.find(s=>s.nr===24),key);
  assert.equal(double[0].baseDamage,243);assert.deepEqual(double[0].arrowWaves,[1,1]);assert.equal(double[0].castSeconds,0);
  const explosive=buildProjectileRanks(catalog.find(s=>s.nr===47),key);
  assert.equal(explosive[0].baseDamage,334);assert.equal(explosive.at(-1).baseDamage,712);
  for(const rank of explosive){assert.equal(rank.explosiveShots,3);assert.equal(rank.explosionDelay,2);}
 }
 for(const nr of [24,47])assert.deepEqual(buildProjectileRanks(catalog.find(s=>s.nr===nr),'hunter'),[]);
});

test('soul mark and collection expose existing rank costs without a new replicated execution payload',()=>{
 for(const key of ['summoner','soulseeker']){
  const mark=buildProjectileRanks(catalog.find(s=>s.nr===185),key),collect=buildProjectileRanks(catalog.find(s=>s.nr===186),key);
  assert.equal(mark.length,10);assert.equal(mark[0].baseDamage,0);assert.equal(mark[0].mana,40);assert.equal(mark.at(-1).mana,960);
  assert.equal(mark[0].delivery,'physicalProjectile');assert.equal(collect[0].delivery,'physicalProjectile');
  assert.equal(collect[0].baseDamage,4);assert.equal(collect.at(-1).baseDamage,121);
  for(const r of collect){assert.equal(r.mana,0);assert.equal(r.castSeconds,0);assert.equal(r.cooldownSeconds,.25);}
 }
 assert.deepEqual(buildProjectileRanks(catalog.find(s=>s.nr===186),'hunter'),[]);
});
