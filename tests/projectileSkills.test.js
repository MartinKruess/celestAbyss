import test from 'node:test';
import assert from 'node:assert/strict';
import {buildProjectileRanks} from '../services/projectileSkills.js';
import {defaultHudProfile,normalizeHudProfile} from '../services/hudProfile.js';

test('projectile transport resolves rank and class overrides without tooltip parsing',()=>{
 const skill={nr:36,type:'skill',maxSkillLv:2,matk:25,mana:6,cd:2.6,castTimeSeconds:.15,
  statScaling:{matk:{type:'linear',base:25,perLevel:20}},resourceCosts:[{resource:'mana',unit:'flat',scaling:{type:'linear',base:6,perLevel:5}}],
  classCombatOverrides:{luminet:{matk:63,cd:12,castTimeSeconds:.1,statScaling:{matk:{type:'linear',base:63,perLevel:24}}}}};
 assert.deepEqual(buildProjectileRanks(skill,'healer'),[{baseDamage:25,mana:6,castSeconds:.15,cooldownSeconds:2.6},{baseDamage:45,mana:11,castSeconds:.15,cooldownSeconds:2.6}]);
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
