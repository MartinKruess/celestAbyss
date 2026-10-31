import {resolveSkillAtLevel} from './skillLevel.js';
import {learnableSkillLevel} from './skillLearningLimits.js';

// Reviewed self-target phase. Pet-only, sacrifice, resurrection and attack-heals
// deliberately retain their own recipient/delivery rules.
export const healingSkills = [41,58,64,71,78,108,124];
export function buildHealingRanks(skill,classKey) {
  if(skill.type!=='skill'||!healingSkills.includes(skill.nr))return [];
  return Array.from({length:learnableSkillLevel(skill,classKey)},(_,i)=>{
    const s=resolveSkillAtLevel(skill,i+1,{classKey});
    const pulses=[];
    for(const e of s.effects??[]) {
      if(e.type!=='heal'||e.excludesCaster)continue;
      if(!['flat','fraction'].includes(e.unit)||e.unit==='fraction'&&e.reference!=='targetMaxHealth')throw Error('Unsupported heal unit');
      const add=delay=>pulses.push({delay,flat:e.unit==='flat'?e.value:0,fraction:e.unit==='fraction'?e.value:0});
      if(e.intervalSeconds>0) {
        if(e.intervalSeconds<.1||e.durationSeconds>60)throw Error('Invalid heal timing');
        for(let t=e.firstTickAfterSeconds??e.intervalSeconds;t<=e.durationSeconds+1e-9;t+=e.intervalSeconds)add(t);
      } else add(e.applicationDelaySeconds??0);
    }
    const combined=new Map();
    for(const p of pulses){const same=combined.get(p.delay);if(same){same.flat+=p.flat;same.fraction+=p.fraction;}else combined.set(p.delay,{...p});}
    const rank={mana:s.mana,castSeconds:s.castTimeSeconds,cooldownSeconds:s.cd,aura:skill.nr===108,pulses:[...combined.values()].sort((a,b)=>a.delay-b.delay)};
    if(!pulses.length||pulses.length>32||[rank.mana,rank.castSeconds,rank.cooldownSeconds,...pulses.flatMap(p=>Object.values(p))].some(v=>!Number.isFinite(v)||v<0||v>1e9)||pulses.some(p=>p.delay>60||p.fraction>1))throw Error('Invalid healing rank');
    return rank;
  });
}
