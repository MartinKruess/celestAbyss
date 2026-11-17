import {resolveSkillAtLevel} from './skillLevel.js';
import {learnableSkillLevel} from './skillLearningLimits.js';
import {curveValue} from './skillProgression.js';
export function buildDashRanks(skill,classKey){
 if(![14,21].includes(skill.nr)||skill.type!=='movement'||(skill.nr===21&&skill.movement?.type!=='directionalSlide'))return [];
 return Array.from({length:learnableSkillLevel(skill,classKey)},(_,i)=>{const s=resolveSkillAtLevel(skill,i+1,{classKey});return {distanceCentimeters:skill.nr===14?100*s.movement.distanceMeters:100*curveValue(s.movement.distanceScaling,i+1),durationSeconds:s.dur,cooldownSeconds:s.cd,staminaFraction:curveValue(s.resourceCosts.find(e=>e.resource==='stamina').scaling,i+1)};});
}
