import {resolveSkillAtLevel} from './skillLevel.js';
import {learnableSkillLevel} from './skillLearningLimits.js';
import schools from '../data/target-passive-schools.json' with {type:'json'};
export const targetPassiveSchools=number=>schools.skills[number]??[];
export function buildTargetProcRanks(skill,classKey){
 if(skill.type!=='passive'||![32,54,84].includes(skill.nr))return [];
 return Array.from({length:learnableSkillLevel(skill,classKey)},(_,i)=>{
  const s=resolveSkillAtLevel(skill,i+1,{classKey}),e=s.effects??[],t=s.triggerCondition;
  const r={chance:0,durationSeconds:0,cooldownSeconds:0,selfIntelligence:0,defenseReduction:0,everyAttackActions:1,tickDamage:0,tickSeconds:0,iceDamageFraction:0};
  if(s.nr===32)Object.assign(r,{chance:t.chancePerCheck,durationSeconds:30,cooldownSeconds:s.cd,selfIntelligence:e.find(x=>x.key==='self-intelligence').value,defenseReduction:-e.find(x=>x.key==='enemy-magic-defense').value,everyAttackActions:t.checkEveryAttackActions});
  if(s.nr===54){
   const freeze=e.find(x=>x.key==='frostburn-freeze'),dot=e.find(x=>x.key==='frostburn-periodic-damage');
   Object.assign(r,{chance:freeze.value,durationSeconds:freeze.durationSeconds,tickSeconds:dot.intervalSeconds,tickDurationSeconds:dot.durationSeconds,tickDamage:dot.value,iceDamageFraction:e.find(x=>x.key==='frostburn-ice-spell-bonus').value});
  }
  if(s.nr===84)Object.assign(r,{chance:t.chancePerCheck,durationSeconds:s.dur,cooldownSeconds:s.cd});
  if(Object.values(r).some(v=>!Number.isFinite(v)||v<0||v>1e9)||r.chance>1||r.defenseReduction>1||r.iceDamageFraction>1||!Number.isInteger(r.everyAttackActions)||r.everyAttackActions<1||r.durationSeconds<=0)throw Error('Invalid target passive rank');
  return r;
 });
}
export function buildElementalEnergyBuffRanks(skill,classKey){
 if(skill.nr!==32)return [];
 return buildTargetProcRanks(skill,classKey).map(r=>({movementPoints:0,movementFraction:0,mana:0,castSeconds:0,cooldownSeconds:r.cooldownSeconds,durationSeconds:r.durationSeconds,
  bonuses:[{key:'intelligence',amount:r.selfIntelligence,fraction:false,sourceAttribute:''}],damageBonuses:[]}));
}
