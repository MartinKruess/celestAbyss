import elementalSchools from '../data/target-passive-schools.json' with {type:'json'};
import schools from '../data/skill-damage-schools.json' with {type:'json'};
// Compile resolved catalog effects; no tooltip parsing or target-specific damage formulas.
export function singleHitEffects(s) {
 const replay=(s.effects??[]).find(e=>e.type==='damageReplay');
 const out={guaranteedHit:s.attackExecution?.guaranteedHit===true,guaranteedCritical:s.attackExecution?.guaranteedCriticalHit===true,penetrationBonus:s.attackExecution?.penetrationBonus??0,replayChance:replay?.hitChance??0,replaySeconds:replay?.durationSeconds??0,replayFraction:replay?.value??0,critRatingBonus:0,healFlat:0,healDamageFraction:0,creatureBonusBase:0,creatureBonusFraction:0,creatureTypes:[],damageSchool:schools.skills[s.nr]??elementalSchools.skills[s.nr]?.[0]??''};
 for(const e of s.effects??[]) {
  if(e.minimumSkillLevel>(s.effectiveSkillLevel??s.currentSkillLv??0))continue;
  if(e.type==='heal'&&e.target==='self'&&e.unit==='flat'&&!e.intervalSeconds)out.healFlat+=e.value;
  if(e.type==='heal'&&e.target==='self'&&e.reference==='damageDealt'&&e.damageBasis==='actualHealthDamage'&&e.unit==='fraction')out.healDamageFraction+=e.value;
  if(e.type==='statModifier'&&e.target==='self'&&e.stat==='critChanceRating'&&e.unit==='flat'&&e.appliesTo==='specificSkill'&&e.targetSkillNumber===s.nr)out.critRatingBonus+=e.value;
  if(e.type==='damageBonus'&&e.target==='enemy'&&e.targetSkillNumber===s.nr&&e.bonusDamageBasis==='skillBaseDamage'&&e.unit==='fraction') {
   out.creatureBonusBase=s.damageType==='physical'?s.patk:s.matk;out.creatureBonusFraction=e.value;out.creatureTypes=e.targetCreatureTypes;
  }
 }
 for(const k of ['penetrationBonus','replayChance','replaySeconds','replayFraction','critRatingBonus','healFlat','healDamageFraction','creatureBonusBase','creatureBonusFraction'])if(!Number.isFinite(out[k])||out[k]<0||out[k]>1e9)throw Error('Invalid single hit effect');
 if(out.replayChance>1||out.replayFraction>1||out.healDamageFraction>1||out.creatureBonusFraction>1||!Array.isArray(out.creatureTypes)||out.creatureTypes.some(t=>!['dark','demon'].includes(t)))throw Error('Invalid single hit effect');
 return out;
}
