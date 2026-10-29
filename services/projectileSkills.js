import {resolveSkillAtLevel} from './skillLevel.js';
import {learnableSkillLevel} from './skillLearningLimits.js';

// First executable targeted spells. Keep numeric combat data separate from tooltips.
export function buildProjectileRanks(skill,classKey) {
  const arrow=classKey==='hunter'&&[37,51,86,88,97,121].includes(skill.nr);
  if((!arrow&&![36,232].includes(skill.nr))||skill.type!=='skill')return [];
  return Array.from({length:learnableSkillLevel(skill,classKey)},(_,i)=>{
    const s=resolveSkillAtLevel(skill,i+1,{classKey});
    const rank={baseDamage:arrow?s.patk:s.matk,mana:s.mana,castSeconds:s.castTimeSeconds,cooldownSeconds:s.cd};
    if(Object.values(rank).some(v=>!Number.isFinite(v)||v<0||v>1e9))throw Error('Invalid projectile skill rank');
    if(arrow){
      rank.arrowWaves=skill.nr===88?skill.attackExecution?.projectileWavesByLevel?.[i]?.counts:[1];
      if(!Array.isArray(rank.arrowWaves)||!rank.arrowWaves.length||rank.arrowWaves.length>3||rank.arrowWaves.some(n=>!Number.isInteger(n)||n<1||n>5))throw Error('Invalid arrow waves');
    }
    return rank;
  });
}
