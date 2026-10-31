import {resolveSkillAtLevel} from './skillLevel.js';
import {learnableSkillLevel} from './skillLearningLimits.js';
import basicAttacks from '../data/basic-attack-execution.json' with {type:'json'};
import basicMelee from '../data/basic-melee-execution.json' with {type:'json'};
import shieldSkills from '../data/shield-skill-execution.json' with {type:'json'};
import {arrowEffects} from './hunterExecutionEffects.js';
import {targetDebuffs,debuffAttackExecution} from './targetDebuffs.js';

// Reviewed execution metadata lives in data, never in the target's damage math.
export function basicAttackExecution(skill) {
  return skill.type==='skill'&&skill.damageType===basicAttacks.damageType
    ? basicAttacks.skills.find(entry=>entry.number===skill.nr) : undefined;
}

// First executable targeted spells. Keep numeric combat data separate from tooltips.
export function buildProjectileRanks(skill,classKey) {
  const arrow=classKey==='hunter'&&[37,51,86,88,97,121].includes(skill.nr);
  const shield=['knight','templar'].includes(classKey.toLowerCase())?shieldSkills.skills.find(e=>e.number===skill.nr):undefined;
  const melee=skill.type==='skill'&&skill.damageType==='physical'&&basicMelee.skills.some(entry=>entry.number===skill.nr);
  const debuffAttack=debuffAttackExecution.find(e=>e.number===skill.nr&&e.classes.includes(classKey.toLowerCase()));
  if((!debuffAttack&&!shield&&!arrow&&!melee&&![36,232].includes(skill.nr)&&!basicAttackExecution(skill))||skill.type!=='skill')return [];
  return Array.from({length:learnableSkillLevel(skill,classKey)},(_,i)=>{
    const s=resolveSkillAtLevel(skill,i+1,{classKey});
    const rank={baseDamage:arrow||melee||shield||debuffAttack?.physical?s.patk:s.matk,mana:s.mana,castSeconds:shield&&s.castTimeSeconds==null?.1:s.castTimeSeconds,cooldownSeconds:s.cd};
    if(Object.values(rank).some(v=>!Number.isFinite(v)||v<0||v>1e9))throw Error('Invalid projectile skill rank');
    if(arrow){
      rank.arrowEffects=arrowEffects(s);
      rank.arrowWaves=skill.nr===88?skill.attackExecution?.projectileWavesByLevel?.[i]?.counts:[1];
      if(!Array.isArray(rank.arrowWaves)||!rank.arrowWaves.length||rank.arrowWaves.length>3||rank.arrowWaves.some(n=>!Number.isInteger(n)||n<1||n>5))throw Error('Invalid arrow waves');
    }
    if(melee)Object.assign(rank,{damageType:basicMelee.damageType,delivery:basicMelee.delivery,rangeCentimeters:basicMelee.rangeCentimeters});
    if(shield)Object.assign(rank,{damageType:'physical',delivery:shield.delivery,rangeCentimeters:shield.rangeCentimeters});
    if(debuffAttack?.physical)Object.assign(rank,{damageType:'physical',delivery:'direct',rangeCentimeters:200});
    const debuffs=targetDebuffs(s);if(debuffs.length)rank.debuffs=debuffs;
    return rank;
  });
}
