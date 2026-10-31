import fs from 'node:fs';
import catalog from '../data/skills.json' with {type:'json'};
import templates from '../data/class-templates.json' with {type:'json'};
import {buildCharacterSkills,buildSkillBonusCatalog,namesByClass} from '../services/characterSkills.js';
import {buildCharacterStatProfile} from '../services/characterStats.js';
const cases=templates.map(t=>{
 const names=new Set([t.displayName,t.advancementName,...namesByClass[t.key]].filter(Boolean));
 const skills=buildCharacterSkills(catalog.filter(s=>s.charClass?.some(n=>names.has(n))),t.key);
 return {playSessionId:'x'.repeat(43),sequence:0,
 character:{_id:'c'.repeat(24),charName:'LearningFixture',class:t.key,race:t.raceGroup??'Human',server:'Asgard',level:100,experience:0,skillpoints:2000,moral:0,position:'0,0,150',learnedSkills:[],toolbarSkills:[]},
 statProfile:buildCharacterStatProfile(t,100),skillCatalog:skills,skillBonusCatalog:buildSkillBonusCatalog(catalog.filter(s=>s.charClass?.some(n=>names.has(n))),t.key)};
});
fs.mkdirSync('tmp',{recursive:true});fs.writeFileSync('tmp/skill-learning-fixtures.json',JSON.stringify(cases));
console.log(`Generated ${cases.length} full class admissions for skill-learning tests.`);
