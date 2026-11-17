import test from 'node:test';
import assert from 'node:assert/strict';
import skills from '../data/skills.json' with {type:'json'};
import model from '../data/balancing/attribute-model.json' with {type:'json'};
import {conversionDelta,simulateClass} from '../services/timedDamageSimulation.js';
import {soulReserveAttackBonus} from '../services/soulReserveBonus.js';

test('current skills cannot grant the retired Faith or Victim attributes',()=>{
 const retired=new Set(['faith','vic','victim']);
 const inspect=(value,path)=>{
  if(!value||typeof value!=='object')return;
  for(const [key,child] of Object.entries(value)){
   if(retired.has(key))assert.ok(child===0||child===null,`${path}.${key} must not grant a retired attribute`);
   if(['attribute','sourceStat','targetStat','bonusStat','stat'].includes(key))assert.equal(retired.has(child),false,`${path}.${key}`);
   inspect(child,`${path}.${key}`);
  }
 };
 for(const skill of skills)inspect(skill,`skill ${skill.nr}`);
});

test('Luminet and Ritualist use Intelligence without a second Faith or Victim attack conversion',()=>{
 for(const key of ['luminet','ritualist']){
  assert.equal(conversionDelta(model,key,'intelligence',10).magicalAttack,18);
  for(const attribute of ['faith','victim'])assert.equal(conversionDelta(model,key,attribute,1000).magicalAttack??0,0);
 }
});

test('Reaper stores souls without implicit attack attributes; Zahl der Opfer grants its explicit bonus',()=>{
 const reaper=skills.find(s=>s.nr===120),reserve=skills.find(s=>s.nr===241);
 assert.equal(reaper.soulStorageSettings.resource,'soulFragments');
 assert.equal(reaper.soulStorageSettings.bonusStat,undefined);
 for(const [souls,expected] of [[0,0],[9,0],[10,3],[19,3],[100,30],[1000,30]])
  assert.equal(soulReserveAttackBonus(reserve,souls),expected);
 const stats={maxHealth:10000,maxMana:100,physicalAttack:0,magicalAttack:100,attackSpeed:1,healthRegen:0,manaRegen:0};
 const attack={nr:900,skillName_de:'Fixture',maxSkillLv:1,matk:10,cd:10,castTimeSeconds:0,resourceCosts:[]};
 const run=includedSkills=>simulateClass({pre:{key:'ritualist',name:'Fixture',weapons:[],includedSkills,stats},skills:[reaper,attack],model,attackNumbers:[900],config:{duration:.1,attackMode:'skillsOnly'}});
 assert.equal(run([120]).skillDamage,run([]).skillDamage);
});
