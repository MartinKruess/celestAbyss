import test from 'node:test';
import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {starterTreeMetadata,discoveredSkill,predecessorThreshold,requiredPredecessorRank} from '../services/skillTree.js';
import {buildCharacterSkills,namesByClass} from '../services/characterSkills.js';
const previous=JSON.parse(readFileSync(new URL('./fixtures/skill-tree-classes.json',import.meta.url)));
const definitions=JSON.parse(readFileSync(new URL('../data/skills.json',import.meta.url)));
const templates=JSON.parse(readFileSync(new URL('../data/class-templates.json',import.meta.url)));
const catalogs=Object.fromEntries(templates.map(t=>{
 const names=new Set([t.displayName,t.advancementName,...namesByClass[t.key]].filter(Boolean));
 return [t.key,buildCharacterSkills(definitions.filter(s=>s.charClass?.some(c=>names.has(c))),t.key)];
}));

test('quarter and half thresholds round up for every supported cap',()=>{
 for(const [max,quarter,half] of [[1,1,1],[2,1,1],[3,1,2],[5,2,3],[6,2,3],[10,3,5],[15,4,8],[20,5,10]]){
  assert.equal(predecessorThreshold(max),quarter);assert.equal(predecessorThreshold(max,.5),half);
 }
 for(const max of [0,-1,1.5,NaN])assert.throws(()=>predecessorThreshold(max));
});
for(const [key,catalog] of Object.entries(catalogs))test(`${key}: reviewed graph retained with class-capped quarter and half rules`,()=>{
 assert.equal(catalog.length,32);
 for(const skill of catalog){
  assert.equal(skill.prerequisitePolicyVersion,2);
  const previousNumber=key==='luminet'&&skill.number===212?9:skill.number;
  const old=key==='summoner'&&skill.number===63?{number:63,requirements:[{number:14,level:3}]}:key==='summoner'&&skill.number===14?{number:14,requirements:[{number:139,level:5}]}:previous[key].find(s=>s.number===previousNumber);assert(old,`${key} ${skill.number}`);
  assert.deepEqual(skill.requirements.map(r=>r.number).sort((a,b)=>a-b),[...new Set(old.requirements.map(r=>r.number))].sort((a,b)=>a-b),'Keep all reviewed class-scoped connections');
  if(skill.raceCore)assert.deepEqual(skill.requirements,[]);else assert(skill.requirements.length>0);
  for(const r of skill.requirements){
   const parent=catalog.find(s=>s.number===r.number);assert(parent);
   assert.equal(r.level,parent.raceCore?1:Math.ceil(parent.maximumLevel/4));
   const lower={...skill,learnedLevel:0};assert.equal(requiredPredecessorRank(lower,parent),r.level);
   if(skill.maximumLevel>1){
    const boundary={...skill,learnedLevel:Math.floor(skill.maximumLevel/2)};
    assert.equal(requiredPredecessorRank(boundary,parent),Math.max(r.level,Math.ceil(parent.maximumLevel/2)));
   }
  }
 }
 const visit=(n,path=[])=>{assert(!path.includes(n),'No prerequisite cycle');for(const r of catalog.find(s=>s.number===n).requirements)visit(r.number,[...path,n]);};
 catalog.forEach(s=>visit(s.number));
 const root=catalog.find(s=>s.raceCore);const weapon=catalog.find(s=>s.number===201);
 assert.deepEqual(weapon.requirements,[{number:root.number,level:1}]);
 assert.equal(requiredPredecessorRank({...weapon,learnedLevel:4},root),1,'Race rank one permits weapon five');
 assert.equal(requiredPredecessorRank({...weapon,learnedLevel:9},root),1,'Race rank one permits weapon ten');
 assert.equal(requiredPredecessorRank({...weapon,learnedLevel:10},root),10,'Weapon eleven needs race half');
 const first=catalog.filter(s=>s.type==='skill'&&s.minimumCharacterLevel===6&&s.requirements.some(r=>r.number===201));
 for(const attack of first){
  assert.deepEqual(attack.requirements,[{number:201,level:5}]);
  const total=root.rankCosts[0]+weapon.rankCosts.slice(0,5).reduce((a,b)=>a+b,0)+attack.rankCosts[0];
  assert.equal(total,key==='adventurer'?30:32);assert(total<=38,'Intro quest eight SP make first attack affordable at six');
 }
 const initial=catalog.filter(s=>discoveredSkill(s,{level:1}));assert(initial.length>8);
 assert.deepEqual(catalog.filter(s=>discoveredSkill(s,{level:40})),initial,'Character level does not replace quest discovery');
 const tier2=catalog.filter(s=>discoveredSkill(s,{level:10,completedSkillQuests:['foundation']}));assert(tier2.length>initial.length);
 assert(tier2.every(s=>s.minimumCharacterLevel<=40));
 assert.equal(catalog.filter(s=>discoveredSkill(s,{level:150,completedSkillQuests:['foundation','specialization']})).length,catalog.length);
});

test('class-specific rank caps define the threshold, not global maximum',()=>{
 const parent={nr:136,maxSkillLv:10,learningLimits:{defaultMaxLevel:1,classOverrides:{Adventurer:3}}};
 const child={nr:137,maxSkillLv:1};
 assert.deepEqual(starterTreeMetadata(child,[parent,child],'hunter').requirements,[{number:136,level:1}]);
 assert.deepEqual(starterTreeMetadata(child,[parent,child],'adventurer').requirements,[{number:136,level:1}]);
 parent.learningLimits.defaultMaxLevel=6;
 assert.deepEqual(starterTreeMetadata(child,[parent,child],'hunter').requirements,[{number:136,level:2}]);
});

test('one-rank children unlock at quarter; odd child halves are never exceeded without parent half',()=>{
 const parent={maximumLevel:20,raceCore:false};
 assert.equal(requiredPredecessorRank({maximumLevel:1,learnedLevel:0},parent),5);
 assert.equal(requiredPredecessorRank({maximumLevel:5,learnedLevel:1},parent),5);
 assert.equal(requiredPredecessorRank({maximumLevel:5,learnedLevel:2},parent),10);
 assert.equal(requiredPredecessorRank({maximumLevel:3,learnedLevel:1},parent),10);
});

test('learned entries remain visible and unknown first unlocks stay hidden',()=>{
 const s={minimumCharacterLevel:123,learnedLevel:0};
 assert.equal(discoveredSkill(s,{level:122,completedSkillQuests:['foundation','specialization']}),false);
 assert.equal(discoveredSkill(s,{level:123,completedSkillQuests:['foundation','specialization']}),true);
 assert.equal(discoveredSkill({...s,learnedLevel:1},{level:1}),true);
 assert.equal(discoveredSkill({...s,minimumCharacterLevel:-1},{level:150}),false);
});
