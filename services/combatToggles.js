import {resolveSkillAtLevel} from './skillLevel.js';
import {learnableSkillLevel} from './skillLearningLimits.js';
export function buildPermafrostRanks(skill,classKey){
 if(skill.nr!==240)return [];
 return Array.from({length:learnableSkillLevel(skill,classKey)},(_,i)=>{
  const s=resolveSkillAtLevel(skill,i+1,{classKey});
  const freeze=s.effects.find(e=>e.key==='permafrost-freeze-chance');
  return {movementPoints:0,movementFraction:0,mana:s.mana,castSeconds:s.castTimeSeconds,cooldownSeconds:s.cd,durationSeconds:0,bonuses:[],damageBonuses:[],toggle:true,minimumIceCooldownSeconds:s.toggleSettings.minimumCooldownSeconds,manaDrainPerTick:s.effects.find(e=>e.type==='resourceDrain').value,iceCooldownReduction:s.effects.find(e=>e.type==='cooldownReduction').value,freezeChanceBonus:freeze.value,freezeDurationBonus:freeze.durationSeconds??0};
 });
}
