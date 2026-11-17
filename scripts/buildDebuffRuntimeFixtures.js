import fs from 'node:fs';
import catalog from '../data/skills.json' with {type:'json'};
import templates from '../data/class-templates.json' with {type:'json'};
import {buildCharacterSkills} from '../services/characterSkills.js';
import {buildCharacterStatProfile} from '../services/characterStats.js';
const cases=[[16,'herbalist'],[29,'herbalist'],[30,'druid'],[46,'herbalist'],[19,'knight'],[55,'knight'],[61,'gladiator'],[86,'hunter'],[97,'hunter'],[125,'herbalist'],[218,'luminet'],[220,'druid']].map(([number,key])=>{
 const template=templates.find(t=>t.key===key),skills=buildCharacterSkills([catalog.find(s=>s.nr===number)],key);
 skills[0].learnedLevel=skills[0].maximumLevel;
 return {playSessionId:'x'.repeat(43),sequence:0,character:{_id:'c'.repeat(24),charName:'DebuffFixture',class:key,race:template.raceGroup??'Human',server:'Asgard',level:100,experience:0,skillpoints:0,moral:0,position:'0,0,150',learnedSkills:[{number,level:skills[0].maximumLevel}],toolbarSkills:[{bar:1,index:0,number}]},statProfile:buildCharacterStatProfile(template,100),skillCatalog:skills};
});
fs.writeFileSync('tmp/debuff-runtime-fixtures.json',JSON.stringify(cases));
console.log(`Generated ${cases.length} debuff admissions.`);
