import {resolveSkillAtLevel} from './skillLevel.js';
import {learnableSkillLevel} from './skillLearningLimits.js';

export const attackTriggeredPassiveNumbers=[6,42,114,176];
const keys={str:'strength',int:'intelligence',vita:'vitality',pdef:'physicalDefense',mdef:'magicalDefense'};
// These definitions have complete own-attack triggers. Target-affecting procs
// such as Elemental Energy deliberately use a separate post-impact path.
export function buildAttackTriggeredPassiveRanks(skill,classKey){
 if(skill.type!=='passive'||!attackTriggeredPassiveNumbers.includes(skill.nr))return [];
 return Array.from({length:learnableSkillLevel(skill,classKey)},(_,i)=>{
  const s=resolveSkillAtLevel(skill,i+1,{classKey}),t=s.triggerCondition;
  if(t?.type!=='ownAttack'||!t.oncePerAttackAction||!t.excludeCompanionAttacks||!t.requiresCooldownReady)throw Error('Unresolved automatic attack passive');
  const healthThresholds=(t.healthThresholds??[]).map(h=>({belowFraction:h.belowFraction,chance:h.chancePerCheck}));
  const chance=t.chancePerCheck??1;
  const bonuses=Object.entries(keys).filter(([key])=>Number.isFinite(s[key])).map(([key,target])=>({key:target,amount:s[key],fraction:s.statBonusUnits?.[key]==='fraction',sourceAttribute:''}));
  const reduction=(s.effects??[]).filter(e=>e.type==='damageReduction'&&e.target==='self').reduce((sum,e)=>sum+e.value,0);
  const buff={movementPoints:0,movementFraction:0,mana:0,castSeconds:0,cooldownSeconds:s.cd,durationSeconds:s.dur,bonuses,damageBonuses:[],incomingDamageReduction:reduction};
  if(!Number.isFinite(chance)||chance<0||chance>1||!Number.isFinite(s.cd)||s.cd<0||!Number.isFinite(s.dur)||s.dur<=0||reduction<0||reduction>1
   ||healthThresholds.some(h=>!Number.isFinite(h.belowFraction)||h.belowFraction<=0||h.belowFraction>1||!Number.isFinite(h.chance)||h.chance<0||h.chance>1))throw Error('Invalid automatic attack passive rank');
  return {chance,healthThresholds,buff};
 });
}
