import {resolveSkillAtLevel} from './skillLevel.js';
import {learnableSkillLevel} from './skillLearningLimits.js';
import {curveValue} from './skillProgression.js';

// Executable numeric data from the authenticated catalog, never tooltip parsing.
export function buildAttackSacrificeRanks(skill,classKey){
 if(skill.nr!==83||skill.type!=='passive')return [];
 const rule=skill.attackSacrificeSettings;
 if(!rule?.oncePerAttackSkillActivation||!rule.excludesBasicAttacks||!rule.excludesNonAttackSkills
   ||rule.lethalCostPolicy!=='rejectApplicationWhenCostWouldKill'||rule.healthCostTiming!=='onSuccessfulReleaseWithMana'
   ||rule.damageBonusBasis!=='totalAttackSkillDamage'||rule.damageBonusCalculation!=='normalAttackSkillDamageBonus')throw Error('Unresolved sacrifice execution policy');
 return Array.from({length:learnableSkillLevel(skill,classKey)},(_,i)=>{
  const s=resolveSkillAtLevel(skill,i+1,{classKey}),r=s.attackSacrificeSettings;
  const healthFraction=curveValue(r.healthCostFractionScaling,i+1);
  const damageFraction=curveValue(r.damageBonusFractionScaling,i+1);
  if(!Number.isFinite(healthFraction)||healthFraction<0||healthFraction>=1||!Number.isFinite(damageFraction)||damageFraction<0||damageFraction>10)throw Error('Invalid sacrifice rank');
  return {healthFraction,damageFraction};
 });
}

export function buildPassiveCooldownReductions(skill,classKey){
 if(skill.nr!==123||skill.type!=='passive')return [];
 return Array.from({length:learnableSkillLevel(skill,classKey)},(_,i)=>{
  const s=resolveSkillAtLevel(skill,i+1,{classKey});
  const value=s.effects.find(e=>e.type==='cooldownReduction'&&e.appliesTo==='allSkills')?.value;
  if(!Number.isFinite(value)||value<0||value>86400)throw Error('Invalid passive cooldown reduction');
  return value;
 });
}

export function buildPassiveHealthDrainRanks(skill,classKey){
 if(skill.nr!==214||skill.type!=='passive')return [];
 return Array.from({length:learnableSkillLevel(skill,classKey)},(_,i)=>{
  const s=resolveSkillAtLevel(skill,i+1,{classKey});
  const attack=s.effects.find(e=>e.type==='statModifier'&&e.stat==='matk');
  const drain=s.effects.find(e=>e.type==='resourceDrain'&&e.resource==='health');
  if(drain?.canKillCaster!==true)throw Error('Unresolved lethal passive drain policy');
  const rank={magicalAttack:attack?.value,health:drain?.value,intervalSeconds:drain?.intervalSeconds};
  if(Object.values(rank).some(v=>!Number.isFinite(v)||v<=0||v>1e9)||rank.intervalSeconds>86400)throw Error('Invalid passive health drain');
  return rank;
 });
}
