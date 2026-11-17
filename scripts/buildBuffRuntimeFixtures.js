import fs from 'node:fs';
import catalog from '../data/skills.json' with { type:'json' };
import templates from '../data/class-templates.json' with { type:'json' };
import {buildCharacterSkills,buildSkillBonusCatalog,namesByClass} from '../services/characterSkills.js';
import {buildCharacterStatProfile} from '../services/characterStats.js';
import {buffUnavailableReason} from '../services/buffSkills.js';
import {autoAttackInterval} from '../services/attackSpeed.js';

const cases=[],report=[];
for(const s of catalog.filter(s=>['buff','selfBuff'].includes(s.type))) {
  const reason=buffUnavailableReason(s);report.push({number:s.nr,name:s.skillName_de,status:reason?'separate-mechanic-or-undefined':'playable-on-caster',reason});
  if(reason)continue;
  for(const t of templates.filter(t=>s.charClass.some(c=>[t.displayName,t.advancementName,...(namesByClass[t.key]??[])].includes(c)))) {
    const skills=buildCharacterSkills([s],t.key,[]),skill=skills[0];if(!skill)continue;
    skill.learnedLevel=skill.maximumLevel;
    const level=100;
    cases.push({label:`${t.key}/${s.nr}`,admission:{playSessionId:'x'.repeat(43),sequence:0,
      character:{_id:'c'.repeat(24),charName:'BuffFixture',class:t.displayName,race:t.raceGroup??'Human',server:'Asgard',level,experience:0,skillpoints:0,moral:0,position:'0,0,150',learnedSkills:[{number:s.nr,level:skill.maximumLevel}],toolbarSkills:[{bar:1,index:0,number:s.nr}]},
      statProfile:buildCharacterStatProfile(t,level),skillCatalog:skills}});
  }
}
const speedCases=[0,.5,1,1.01,1.1,1.5,2,3.5,5].map(raw=>({raw,interval:autoAttackInterval(raw,1.1)}));
const bonusCases=[1,catalog.find(s=>s.nr===6).maxSkillLv].map(rank=>{
  const template=templates.find(t=>t.key==='druid'), definitions=catalog.filter(s=>[6,29,222].includes(s.nr));
  const learned=[{number:6,level:rank},{number:29,level:1},{number:222,level:1}];
  const skills=buildCharacterSkills(definitions,'druid',learned), bonus=buildSkillBonusCatalog(definitions,'druid',learned);
  const duration=bonus.find(s=>s.number===6).movementBuffRanks[rank-1].durationSeconds;
  return {playSessionId:'x'.repeat(43),sequence:0,character:{_id:'c'.repeat(24),charName:'BonusFixture',class:'Druide',race:'Aurora',server:'Asgard',level:100,experience:0,skillpoints:0,moral:0,position:'0,0,150',
    learnedSkills:learned,forgottenSpellTarget:29,activeBuffs:[{number:6,level:rank,bonusLevels:1,remainingSeconds:duration}]},
    statProfile:buildCharacterStatProfile(template,100),skillCatalog:skills,skillBonusCatalog:bonus};
});
fs.mkdirSync('tmp',{recursive:true});fs.writeFileSync('tmp/batch-buff-runtime-fixtures.json',JSON.stringify({cases,speedCases,bonusCases}));
fs.mkdirSync('data/reports',{recursive:true});
fs.writeFileSync('data/reports/buff-runtime-coverage.json',JSON.stringify({scope:'Caster-only common stat and skill-damage buffs; no group distribution.',supported:report.filter(r=>!r.reason).length,total:report.length,classesTested:cases.length,skills:report},null,2)+'\n');
console.log(`Generated ${cases.length} actual class/buff admissions, ${speedCases.length} speed-curve reference points, and the complete ${report.length}-entry coverage report.`);
