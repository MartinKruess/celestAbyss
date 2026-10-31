import {resolveSkillAtLevel} from './skillLevel.js';
import {learnableSkillLevel} from './skillLearningLimits.js';
export function buildRemainingBuffRanks(skill,classKey){
 if(![34,158,177].includes(skill.nr))return null;
 return Array.from({length:learnableSkillLevel(skill,classKey)},(_,i)=>{
  const s=resolveSkillAtLevel(skill,i+1,{classKey}),find=t=>s.effects.find(e=>e.type===t);
  const r={movementPoints:0,movementFraction:0,mana:s.mana??0,castSeconds:s.castTimeSeconds??0,cooldownSeconds:s.cd??0,durationSeconds:s.dur??0,bonuses:[],damageBonuses:[]};
  if(s.nr===34)Object.assign(r,{shieldFraction:find('shield').value,basicAttackMultiplier:1+find('damageBonus').value,shieldManaFraction:find('resourceDrain').value});
  if(s.nr===158)Object.assign(r,{toggle:true,durationSeconds:0,minimumIceCooldownSeconds:0,iceCooldownReduction:0,freezeChanceBonus:0,threatMultiplier:find('threatMultiplier').value,manaDrainPerTick:find('resourceDrain').value});
  if(s.nr===177){r.mana=0;const e=find('deathReprieve');r.reprieveHealthFraction=e.restoredHealthFraction;r.movementFraction=s.effects.find(e=>e.stat==='movementSpeed').value;r.bonuses=[{key:'attackSpeed',amount:s.effects.find(e=>e.stat==='atkSpeed').value,fraction:false,sourceAttribute:''}];}
  return r;
 });
}
