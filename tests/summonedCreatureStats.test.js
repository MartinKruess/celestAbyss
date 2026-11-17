import test from 'node:test';
import assert from 'node:assert/strict';
import catalog from '../data/skills.json' with {type:'json'};
import {summonedCreatureStats} from '../services/summonedCreatureStats.js';
import {skillForClass} from '../services/skillLearningLevel.js';
import {resolveSkillAtLevel} from '../services/skillLevel.js';
test('Nature Spirit combines its base with attribute inheritance and Bond at the Druid cap',()=>{
 const skill=resolveSkillAtLevel(catalog.find(s=>s.nr===244),1),bond=skillForClass(catalog.find(s=>s.nr===134),'druid');
 const result=summonedCreatureStats(skill,{attributes:{intelligence:117,vitality:129,wisdom:179},bond});
 for(const [key,value]of Object.entries({maxHealth:500+(12.9+10)*30,magicalAttack:100+(11.7+10)*1.8,physicalDefense:45+(12.9+10)*2,magicalDefense:81+(17.9+10)*2}))assert.ok(Math.abs(result[key]-value)<1e-8,key);
 assert.equal(result.physicalAttack,0);
});
test('Nature Spirit level two gains creature attributes in addition to inheritance and Bond',()=>{
 const definition=catalog.find(s=>s.nr===244),bond=skillForClass(catalog.find(s=>s.nr===134),'druid');
 const context={attributes:{intelligence:117,vitality:129,wisdom:179},bond};
 const one=summonedCreatureStats(resolveSkillAtLevel(definition,1),context);
 const two=summonedCreatureStats(resolveSkillAtLevel(definition,2),context);
 assert.equal(two.maxHealth-one.maxHealth,300);
 assert.ok(Math.abs(two.magicalAttack-one.magicalAttack-18)<1e-8);
 assert.ok(Math.abs(two.physicalDefense-one.physicalDefense-20)<1e-8);
 assert.ok(Math.abs(two.magicalDefense-one.magicalDefense-20)<1e-8);
 assert.equal(two.physicalAttack,0);
});
test('Spirit Companion gains Bond durability without converting Strength or Intelligence into ranged attack',()=>{
 const skill=catalog.find(s=>s.nr===226),bond=skillForClass(catalog.find(s=>s.nr===134),'hunter');
 const result=summonedCreatureStats(skill,{attributes:{dexterity:84,vitality:160,wisdom:144},bond});
 assert.equal(result.maxHealth,500+(16+10)*30);assert.equal(result.physicalAttack,100+8.4*1.8);
 assert.equal(result.physicalDefense,63+(16+10)*2);assert.ok(Math.abs(result.magicalDefense-(52+(14.4+10)*2))<1e-8);
 assert.equal(result.magicalAttack,0);
});
test('Morrak adds base values to final caster stats and rejects direct Bond',()=>{
 const skill=catalog.find(s=>s.nr===237),bond=skillForClass(catalog.find(s=>s.nr===134),'ritualist');
 const result=summonedCreatureStats(skill,{stats:{maxHealth:4500,magicalAttack:900,magicalDefense:900},bond});
 assert.deepEqual(result,{maxHealth:1000+4500*.1,physicalAttack:0,magicalAttack:135+900*.1,physicalDefense:90+900*.1,magicalDefense:110+900*.1});
});
