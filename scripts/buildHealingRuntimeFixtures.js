import fs from 'node:fs';
import catalog from '../data/skills.json' with {type:'json'};
import templates from '../data/class-templates.json' with {type:'json'};
import {buildCharacterSkills} from '../services/characterSkills.js';
import {buildCharacterStatProfile} from '../services/characterStats.js';
import {healingSkills} from '../services/healingSkills.js';
const cases=healingSkills.map(number=>{
 const key=number===41?'luminet':number===71?'herbalist':'healer',template=templates.find(t=>t.key===key);
 const skills=buildCharacterSkills([catalog.find(s=>s.nr===number)],key);skills[0].learnedLevel=skills[0].maximumLevel;
 return {playSessionId:'x'.repeat(43),sequence:0,character:{_id:'c'.repeat(24),charName:'HealingFixture',class:key,race:template.raceGroup,server:'Asgard',level:100,experience:0,skillpoints:0,moral:0,position:'0,0,150',learnedSkills:[{number,level:skills[0].maximumLevel}],toolbarSkills:[{bar:1,index:0,number}]},statProfile:buildCharacterStatProfile(template,100),skillCatalog:skills};
});
fs.writeFileSync('tmp/healing-runtime-fixtures.json',JSON.stringify(cases));
console.log(`Generated ${cases.length} healing admissions.`);
