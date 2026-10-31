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
  const physicalProjectile=['summoner','soulseeker'].includes(classKey.toLowerCase())&&[66,130,184,262].includes(skill.nr);
  const bound=classKey==='hunter'&&skill.nr===53;
  const shadow=classKey==='villian'&&[90,92].includes(skill.nr);
  const burst=skill.nr===70;
  const statusOnly=skill.nr===202;
  const arrow=classKey==='hunter'&&[37,51,86,88,97,121].includes(skill.nr);
  const shield=['knight','templar'].includes(classKey.toLowerCase())?shieldSkills.skills.find(e=>e.number===skill.nr):undefined;
  const melee=skill.type==='skill'&&skill.damageType==='physical'&&basicMelee.skills.some(entry=>entry.number===skill.nr);
  const debuffAttack=debuffAttackExecution.find(e=>e.number===skill.nr&&e.classes.includes(classKey.toLowerCase()));
  if((!bound&&!shadow&&!statusOnly&&!burst&&!physicalProjectile&&!debuffAttack&&!shield&&!arrow&&!melee&&![36,232].includes(skill.nr)&&!basicAttackExecution(skill))||skill.type!=='skill')return [];
  return Array.from({length:learnableSkillLevel(skill,classKey)},(_,i)=>{
    const s=resolveSkillAtLevel(skill,i+1,{classKey});
    const rank={baseDamage:statusOnly?0:bound||shadow||burst||physicalProjectile||arrow||melee||shield||debuffAttack?.physical?s.patk:s.matk,mana:s.mana,castSeconds:shield&&s.castTimeSeconds==null?.1:s.castTimeSeconds,cooldownSeconds:s.cd};
    if(Object.values(rank).some(v=>!Number.isFinite(v)||v<0||v>1e9))throw Error('Invalid projectile skill rank');
    if(arrow){
      rank.arrowEffects=arrowEffects(s);
      rank.arrowWaves=skill.nr===88?skill.attackExecution?.projectileWavesByLevel?.[i]?.counts:[1];
      if(!Array.isArray(rank.arrowWaves)||!rank.arrowWaves.length||rank.arrowWaves.length>3||rank.arrowWaves.some(n=>!Number.isInteger(n)||n<1||n>5))throw Error('Invalid arrow waves');
    }
    if(melee)Object.assign(rank,{damageType:basicMelee.damageType,delivery:basicMelee.delivery,rangeCentimeters:basicMelee.rangeCentimeters});
    if(shield)Object.assign(rank,{damageType:'physical',delivery:shield.delivery,rangeCentimeters:shield.rangeCentimeters});
    if(debuffAttack?.physical)Object.assign(rank,{damageType:'physical',delivery:'direct',rangeCentimeters:200});
    if(statusOnly)Object.assign(rank,{damageType:'magical',delivery:'status',rangeCentimeters:1000});
    if(physicalProjectile)Object.assign(rank,{damageType:'physical',delivery:'physicalProjectile',rangeCentimeters:1000});
    if(bound)Object.assign(rank,{damageType:'physical',delivery:'physicalProjectile',rangeCentimeters:1000,boundRollCentimeters:s.movement.distanceMeters*100,boundRollSeconds:s.movement.rollDurationSeconds});
    if(shadow){Object.assign(rank,{damageType:'physical',delivery:'direct',rangeCentimeters:skill.nr===90?300:200,requiresStealth:true,temporaryRevealSeconds:s.stealthInteraction?.temporaryRevealSeconds??0});if(s.nr===90)Object.assign(rank,{shadowChargeMinSeconds:s.movement.durationRangeSeconds.min,shadowChargeMaxSeconds:s.movement.durationRangeSeconds.max});}
    if(burst){Object.assign(rank,{damageType:'physical',delivery:'direct',rangeCentimeters:200,burstWindowSeconds:s.burstUsage.applicationWindowSeconds,burstIntervalSeconds:s.burstUsage.betweenUsesCooldownSeconds,burstThreshold:s.burstUsage.belowTargetHealthFractionByLevel[i],burstUses:s.burstUsage.usesBelowThresholdByLevel[i],burstMultiplier:curveValue(s.attackExecution.damageMultiplierScaling,i+1),burstArmorIgnore:s.attackExecution.armorIgnoreFractionByLevel[i]});}
    const threat=s.effects?.find(e=>e.type==='threatGain');if(threat)rank.activationThreat=threat.value;
    rank.hitEffects=singleHitEffects(s);
    const debuffs=targetDebuffs(s);if(debuffs.length)rank.debuffs=debuffs;
    return rank;
  });
}
