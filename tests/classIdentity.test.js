import test from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {classLineages,canonicalClassKey,characterClassIdentity,highestCharacterLevel} from '../services/classIdentity.js';
import {discoveredSkill} from '../services/skillTree.js';
const quests=['foundation','specialization'];
for(const lineage of classLineages) test(`${lineage.key}: stable identity, quest advancement and historical skill discovery`,()=>{
  const character={class:lineage.creationClass,level:60,highestLevel:60,completedSkillQuests:['foundation']};
  for(const alias of [...lineage.baseAliases,...lineage.advancedAliases])assert.equal(canonicalClassKey(alias),lineage.key);
  assert.equal(characterClassIdentity(character).displayName,lineage.baseName);
  assert.equal(discoveredSkill({minimumCharacterLevel:40},character),false);
  for(const level of [40,41,42,59,60]){
    const advanced={...character,level,highestLevel:level,completedSkillQuests:quests};
    assert.equal(characterClassIdentity(advanced).displayName,lineage.advancedName);
    for(const minimumCharacterLevel of [40,42,60])assert.equal(discoveredSkill({minimumCharacterLevel},advanced),level>=minimumCharacterLevel);
  }
  const lostLevel={...character,level:39,completedSkillQuests:quests};
  assert.equal(characterClassIdentity(lostLevel).stage,'advanced');
  assert.equal(discoveredSkill({minimumCharacterLevel:60},lostLevel),true);
  assert.equal(discoveredSkill({minimumCharacterLevel:61},lostLevel),false);
  const legacy={class:lineage.creationClass,level:39,completedSkillQuests:quests};
  assert.equal(characterClassIdentity(legacy).stage,'advanced');
  assert.equal(highestCharacterLevel(legacy),40);
  assert.equal(discoveredSkill({minimumCharacterLevel:42},legacy),false);
});
test('approved German names and generated Unreal catalog cover all thirteen lineages',()=>{
  assert.equal(classLineages.length,13);
  assert.equal(characterClassIdentity({class:'Healer'}).displayName,'Heiler-Adept');
  assert.equal(characterClassIdentity({class:'Templar',completedSkillQuests:quests}).displayName,'Templer');
  const generated=readFileSync(new URL('../unreal/Plugins/CelestFrontendApi/Source/CelestFrontendApi/Private/CelestClassLineages.inl',import.meta.url),'utf8');
  for(const lineage of classLineages)for(const value of [lineage.key,lineage.baseName,lineage.advancedName,...lineage.baseAliases,...lineage.advancedAliases])assert.ok(generated.includes(`TEXT(${JSON.stringify(value)})`));
});
