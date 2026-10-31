import fs from 'node:fs';
import catalog from '../data/skills.json' with {type:'json'};
import templates from '../data/class-templates.json' with {type:'json'};
import {buildCharacterSkills} from '../services/characterSkills.js';
import {buildCharacterStatProfile} from '../services/characterStats.js';
const template=templates.find(t=>t.key==='hunter');
const fixture=(number,classKey='hunter')=>{
 const template=templates.find(t=>t.key===classKey);
 const skill=catalog.find(s=>s.nr===number),skills=buildCharacterSkills([skill],classKey);
 skills[0].learnedLevel=skills[0].maximumLevel;
 return {number,playSessionId:'x'.repeat(43),sequence:0,
  character:{_id:'c'.repeat(24),charName:'SkillFixture',class:classKey==='hunter'?'Hunter':'Knight',race:template.raceGroup??'Human',server:'Asgard',level:100,experience:0,skillpoints:0,moral:0,position:'0,0,150',learnedSkills:[{number,level:skills[0].maximumLevel}],toolbarSkills:[{bar:1,index:0,number}]},
  statProfile:buildCharacterStatProfile(template,100),skillCatalog:skills};
};
const cases=[37,51,86,88,97,121].map(n=>fixture(n));
fs.mkdirSync('tmp',{recursive:true});fs.writeFileSync('tmp/hunter-runtime-fixtures.json',JSON.stringify(cases));
fs.writeFileSync('tmp/hunter-effect-fixtures.json',JSON.stringify([152,157].map(n=>fixture(n))));
fs.writeFileSync('tmp/shield-runtime-fixtures.json',JSON.stringify([19,55,94,23,95].map(n=>fixture(n,'knight'))));
console.log(`Generated ${cases.length} real hunter skill admissions.`);
