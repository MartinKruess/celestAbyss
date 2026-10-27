import {resolveSkillAtLevel} from './skillLevel.js';
import {learnableSkillLevel} from './skillLearningLimits.js';

// First executable targeted spells. Keep numeric combat data separate from tooltips.
export function buildProjectileRanks(skill,classKey) {
  if(![36,232].includes(skill.nr)||skill.type!=='skill')return [];
  return Array.from({length:learnableSkillLevel(skill,classKey)},(_,i)=>{
    const s=resolveSkillAtLevel(skill,i+1,{classKey});
    const rank={baseDamage:s.matk,mana:s.mana,castSeconds:s.castTimeSeconds,cooldownSeconds:s.cd};
    if(Object.values(rank).some(v=>!Number.isFinite(v)||v<0||v>1e9))throw Error('Invalid projectile skill rank');
    return rank;
  });
}
