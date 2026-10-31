import {resolveSkillAtLevel} from './skillLevel.js';
import {learnableSkillLevel} from './skillLearningLimits.js';
export function buildProtectionRanks(skill,classKey){
 if(skill.type!=='passive'||skill.nr!==260)return [];
 return Array.from({length:learnableSkillLevel(skill,classKey)},(_,i)=>{
  const s=resolveSkillAtLevel(skill,i+1,{classKey}),effects=s.effects;
  return {poisonDamageReduction:effects.find(e=>e.type==='damageReduction'&&e.damageSchool==='poison').value,darknessDamageReduction:effects.find(e=>e.type==='damageReduction'&&e.damageSchool==='darkness').value,curseResistance:effects.find(e=>e.type==='statusResistance'&&e.resistedStatus==='curse').value};
 });
}

export function buildReactiveCritRanks(skill,classKey){
 if(skill.type!=='passive'||skill.nr!==247)return [];
 return Array.from({length:learnableSkillLevel(skill,classKey)},(_,i)=>{
  const r=skill.reactiveBuffSettings;
  return {chance:r.chance,heal:r.immediateHealingScaling.base+i*r.immediateHealingScaling.perLevel,buff:{movementPoints:0,movementFraction:0,mana:0,castSeconds:0,cooldownSeconds:r.internalCooldownScaling.base+i*r.internalCooldownScaling.perLevel,durationSeconds:r.durationSeconds,damageBonuses:[],bonuses:[{key:'physicalDefense',amount:r.bonusesPerLevel.pdef*(i+1),fraction:false,sourceAttribute:''},{key:'magicalDefense',amount:r.bonusesPerLevel.mdef*(i+1),fraction:false,sourceAttribute:''},{key:'agility',amount:r.bonusesPerLevel.agi*(i+1),fraction:false,sourceAttribute:''}]}};
 });
}

export function buildSuccessfulAttackRanks(skill,classKey){
 if(skill.type!=='passive'||skill.nr!==257)return [];
 return Array.from({length:learnableSkillLevel(skill,classKey)},(_,i)=>{
  const s=resolveSkillAtLevel(skill,i+1,{classKey});
  return {chance:s.triggerCondition.chancePerCheck,manaBelowFraction:s.triggerCondition.manaBelowFraction,buff:{movementPoints:0,movementFraction:0,mana:0,castSeconds:0,cooldownSeconds:s.cd,durationSeconds:s.dur,bonuses:[],damageBonuses:[],successfulBasicMagicDamage:s.effects.find(e=>e.type==='damageBonus').value,successfulBasicManaGain:s.effects.find(e=>e.type==='resourceGain').value}};
 });
}
