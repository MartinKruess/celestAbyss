import {areaExecution,batchAreaNumbers,batchAreaClasses} from './areaExecution.js';
import {resolveSkillAtLevel} from './skillLevel.js';
import {learnableSkillLevel} from './skillLearningLimits.js';
import basicAttacks from '../data/basic-attack-execution.json' with {type:'json'};
import basicMelee from '../data/basic-melee-execution.json' with {type:'json'};
import shieldSkills from '../data/shield-skill-execution.json' with {type:'json'};
import {arrowEffects} from './hunterExecutionEffects.js';
import {curveValue} from './skillProgression.js';
import {singleHitEffects} from './singleHitEffects.js';
import {targetDebuffs,debuffAttackExecution} from './targetDebuffs.js';

// Reviewed execution metadata lives in data, never in the target's damage math.
export function basicAttackExecution(skill) {
  return skill.type==='skill'&&skill.damageType===basicAttacks.damageType
    ? basicAttacks.skills.find(entry=>entry.number===skill.nr) : undefined;
}

// First executable targeted spells. Keep numeric combat data separate from tooltips.
export function buildProjectileRanks(skill,classKey) {
  const batchArea=batchAreaNumbers.includes(skill.nr)&&batchAreaClasses[skill.nr].includes(classKey.toLowerCase());
  const physicalProjectile=['summoner','soulseeker'].includes(classKey.toLowerCase())&&[66,184,185,186,262].includes(skill.nr);
  const area=(classKey==='butcher'&&[3,35,38,39,87,96,98].includes(skill.nr))||(classKey==='gladiator'&&skill.nr===96)||(classKey==='shaman'&&[15,38,255].includes(skill.nr))||(classKey==='villian'&&[65,126].includes(skill.nr))||(classKey==='adventurer'&&skill.nr===126);
  const breakthrough=classKey==='gladiator'&&skill.nr===230;
  const dance=classKey==='villian'&&skill.nr===113;
  const bound=classKey==='hunter'&&skill.nr===53;
  const shadow=classKey==='villian'&&[90,92].includes(skill.nr);
  const burst=skill.nr===70;
  const statusOnly=skill.nr===202;
  const crossbow=['summoner','soulseeker'].includes(classKey.toLowerCase())&&[24,47,51].includes(skill.nr);
  const arrow=(classKey==='hunter'&&[37,51,86,88,97,121].includes(skill.nr))||crossbow;
  const shield=['knight','templar'].includes(classKey.toLowerCase())?shieldSkills.skills.find(e=>e.number===skill.nr):undefined;
  const adventurerStrike=classKey.toLowerCase()==='adventurer'&&[248,249].includes(skill.nr);
  const melee=skill.type==='skill'&&skill.damageType==='physical'&&(adventurerStrike||basicMelee.skills.some(entry=>entry.number===skill.nr));
  const debuffAttack=debuffAttackExecution.find(e=>e.number===skill.nr&&e.classes.includes(classKey.toLowerCase()));
  if((!batchArea&&!breakthrough&&!dance&&!area&&!bound&&!shadow&&!statusOnly&&!burst&&!physicalProjectile&&!debuffAttack&&!shield&&!arrow&&!melee&&![36,232].includes(skill.nr)&&!basicAttackExecution(skill))||skill.type!=='skill')return [];
  return Array.from({length:learnableSkillLevel(skill,classKey)},(_,i)=>{
    const s=resolveSkillAtLevel(skill,i+1,{classKey});
    const rank={baseDamage:batchArea?(s.matk??s.patk??0):statusOnly?0:breakthrough||dance||area||bound||shadow||burst||physicalProjectile||arrow||melee||shield||debuffAttack?.physical?s.patk:s.matk,mana:batchArea?(s.mana??0):area||breakthrough?(s.mana??0):s.mana,castSeconds:shield&&s.castTimeSeconds==null?.1:s.castTimeSeconds,cooldownSeconds:s.cd};
    if(Object.values(rank).some(v=>!Number.isFinite(v)||v<0||v>1e9))throw Error('Invalid projectile skill rank');
    if(arrow){
      rank.arrowEffects=arrowEffects(s);
      rank.arrowWaves=skill.nr===88?skill.attackExecution?.projectileWavesByLevel?.[i]?.counts:skill.nr===24?[1,1]:[1];
      if(crossbow&&skill.nr===47)Object.assign(rank,{explosiveShots:s.attackExecution.empoweredBasicAttacks,explosionDelay:s.attackExecution.explosionDelayAfterImpactSeconds});
      if(!Array.isArray(rank.arrowWaves)||!rank.arrowWaves.length||rank.arrowWaves.length>3||rank.arrowWaves.some(n=>!Number.isInteger(n)||n<1||n>5))throw Error('Invalid arrow waves');
    }
    if(breakthrough)Object.assign(rank,{damageType:'physical',delivery:'direct',rangeCentimeters:200,advanceCentimeters:skill.movement.distanceMeters*100,advanceSeconds:skill.movement.advanceSeconds});
    if(melee)Object.assign(rank,{damageType:basicMelee.damageType,delivery:basicMelee.delivery,rangeCentimeters:basicMelee.rangeCentimeters});
    if(adventurerStrike&&skill.nr===249)rank.rangeCentimeters=450;
    if(shield)Object.assign(rank,{damageType:'physical',delivery:shield.delivery,rangeCentimeters:shield.rangeCentimeters});
    if(debuffAttack?.physical)Object.assign(rank,{damageType:'physical',delivery:'direct',rangeCentimeters:200});
    if(statusOnly)Object.assign(rank,{damageType:'magical',delivery:'status',rangeCentimeters:1000});
    if(physicalProjectile)Object.assign(rank,{damageType:'physical',delivery:'physicalProjectile',rangeCentimeters:1000});
    if(area){const cost=s.resourceCosts.find(c=>c.resource==='health'&&c.unit==='fraction'),a=s.attackArea,radius=['rectangle','trapezoid','rays'].includes(a.shape)?Math.hypot(a.lengthMeters,(a.farWidthMeters??a.widthMeters)/2):a.radiusMeters;Object.assign(rank,{damageType:'physical',delivery:'direct',rangeCentimeters:radius*100,areaRadiusCentimeters:radius*100,healthCostFraction:cost?curveValue(cost.scaling,i+1):0,areaLengthCentimeters:(a.lengthMeters??0)*100,areaNearWidthCentimeters:(a.nearWidthMeters??(a.shape==='rectangle'?a.widthMeters:0))*100,areaFarWidthCentimeters:(a.farWidthMeters??(a.shape==='rectangle'?a.widthMeters:0))*100,areaMaxTargets:a.maxTargets??0,areaRayAngles:a.rayAnglesDegrees??[],areaRayWidthCentimeters:(a.widthMeters??0)*100,areaTargetsPerRay:a.maxTargetsPerRay??0,areaRepeatTargetAcrossRays:a.repeatTargetAcrossRays??false,knockbackCentimeters:(s.attackExecution?.knockbackMeters??0)*100});}
    // Direct physical delivery reuses the area path; Earthquake still resolves two independent damage channels.
    if(area&&skill.nr===38){rank.magicalBaseDamage=s.matk;if(!Number.isFinite(rank.magicalBaseDamage)||rank.magicalBaseDamage<0)throw Error('Invalid earthquake magical rank');}
    if(area&&skill.nr===65)Object.assign(rank,{areaHitSlots:s.attackExecution.hitCount,areaMaxHitsPerTarget:s.attackExecution.maxHitsPerTargetPerActivation,areaSequenceSeconds:s.attackExecution.sequenceDurationSeconds,areaSequenceMinSeconds:s.attackExecution.sequenceMinDurationSeconds,areaSequenceMaxSeconds:s.attackExecution.sequenceMaxDurationSeconds,areaSequenceScalesWithAttackSpeed:s.attackExecution.sequenceScalesWithAttackSpeed});
    if(dance)Object.assign(rank,{damageType:'physical',delivery:'direct',rangeCentimeters:s.attackArea.radiusMeters*100,danceHitCount:curveValue(s.attackExecution.hitCountScaling,i+1),danceSeconds:s.animationDurationSeconds});
    if(bound)Object.assign(rank,{damageType:'physical',delivery:'physicalProjectile',rangeCentimeters:1000,boundTether:s.groundTether??{anchorOffsetMeters:1,radiusMeters:1.5,maxSeconds:3,smallSlowFraction:.4,mediumSlowFraction:.2,largeImmune:true,bossImmune:true}});
    if(shadow){Object.assign(rank,{damageType:'physical',delivery:'direct',rangeCentimeters:skill.nr===90?300:200,requiresStealth:true,temporaryRevealSeconds:s.stealthInteraction?.temporaryRevealSeconds??0});if(s.nr===90)Object.assign(rank,{shadowChargeMinSeconds:s.movement.durationRangeSeconds.min,shadowChargeMaxSeconds:s.movement.durationRangeSeconds.max});}
    if(burst){Object.assign(rank,{damageType:'physical',delivery:'direct',rangeCentimeters:200,burstWindowSeconds:s.burstUsage.applicationWindowSeconds,burstIntervalSeconds:s.burstUsage.betweenUsesCooldownSeconds,burstThreshold:s.burstUsage.belowTargetHealthFractionByLevel[i],burstUses:s.burstUsage.usesBelowThresholdByLevel[i],burstMultiplier:curveValue(s.attackExecution.damageMultiplierScaling,i+1),burstArmorIgnore:s.attackExecution.armorIgnoreFractionByLevel[i]});}
    if(batchArea){
      rank.areaExecution=areaExecution(s);rank.mana=s.mana??0;
      if(skill.nr===227)rank.areaExecution.magicalBaseDamage=s.matk??0;
      if(skill.nr===258)rank.castSeconds+=s.attackExecution.channelTimeSeconds;
    }
    const threat=s.effects?.find(e=>e.type==='threatGain');if(threat)rank.activationThreat=threat.value;
    rank.hitEffects=singleHitEffects(s);
    const debuffs=bound?[]:targetDebuffs(s);if(debuffs.length)rank.debuffs=debuffs;
    return rank;
  });
}
