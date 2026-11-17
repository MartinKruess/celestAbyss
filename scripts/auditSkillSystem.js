import fs from 'node:fs';
import {buildCharacterSkills,namesByClass} from '../services/characterSkills.js';
import {skillClassVariant} from '../services/skillClassVariant.js';
import {resolveSkillAtLevel} from '../services/skillLevel.js';
import {learnableSkillLevel} from '../services/skillLearningLimits.js';
const skills=JSON.parse(fs.readFileSync('data/skills.json'));
const templates=JSON.parse(fs.readFileSync('data/class-templates.json'));
const rows=new Map(skills.map(s=>[s.nr,{number:s.nr,name:s.skillName_de,type:s.type,assigned:Boolean(s.charClass?.length),classes:[],runtime:[],markers:[],missing:[],errors:[]} ]));
const ignored=new Set(['_id','description_de','description_eng','levelProgression','furtherSkillLevelsStatus','source','note','notes']);
function scan(value,path,out){
 if(!value||typeof value!=='object')return;
 for(const [k,v]of Object.entries(value)){
  if(ignored.has(k))continue;
  const p=path?path+'.'+k:k;
  if(typeof v==='string'&&/pending|undefined|unresolved|provisional|notDefined/i.test(v))out.push({path:p,value:v});
  else if(v&&typeof v==='object')scan(v,p,out);
 }
}
for(const s of skills){
 const row=rows.get(s.nr);scan(s,'',row.markers);
 if(s.learningRequirements?.furtherSkillLevelsStatus!=='defined')row.missing.push('laterRankLearningLevels');
 if(s.levelProgression?.extensionNeedsDefinition?.length)row.extensionNeedsDefinition=s.levelProgression.extensionNeedsDefinition;
 row.specialFields=Object.keys(s).filter(k=>/Settings$|triggerCondition|activation|attributeConversionBonus/.test(k));
}
const classes=[];
for(const t of templates){
 const names=new Set([t.displayName,t.advancementName,...(namesByClass[t.key]??[])].filter(Boolean));
 const defs=skills.filter(s=>s.charClass?.some(n=>names.has(n)));
 let built;
 try{built=buildCharacterSkills(defs,t.key);}catch(e){classes.push({class:t.key,error:e.message});continue;}
 const cr={class:t.key,total:built.length,active:0,passive:0,attack:0,buff:0,healing:0,passiveStats:0,withoutActivePath:0};
 for(const b of built){
  const s=skillClassVariant(defs.find(x=>x.nr===b.number),t.key),row=rows.get(b.number);
  row.classes.push(t.key);
  if(b.prerequisitePolicyVersion===2){
   row.prerequisitePolicyVersion=2;
   row.missing=row.missing.filter(m=>m!=='laterRankLearningLevels');
  }
  if(!Number.isInteger(b.minimumCharacterLevel)||b.minimumCharacterLevel<1)row.missing.push('firstLearningLevel');
  if(b.rankCosts.some(x=>!Number.isInteger(x)||x<0))row.missing.push('skillPointCosts: '+t.key);
  for(const requirement of b.requirements??[]){
   const parent=built.find(x=>x.number===requirement.number);
   if(!parent||requirement.level>parent.maximumLevel)row.errors.push({class:t.key,message:'Prerequisite missing or exceeds rank cap',requirement});
  }
  const paths=[];
  if(b.projectileRanks.length){
   paths.push('attack');cr.attack++;
   const route=t.key==='hunter'&&[37,51,86,88,97,121].includes(b.number)?'arrow':b.projectileRanks[0].delivery==='status'?'statusApplication':b.projectileRanks[0].delivery==='physicalProjectile'?'physicalProjectile':b.projectileRanks[0].delivery==='charge'?'shieldCharge':b.projectileRanks[0].delivery==='direct'?[19,55,94].includes(b.number)?'shieldStrike':'directPhysical':'magicProjectile';
   row.attackRoutes??=[];if(!row.attackRoutes.includes(route))row.attackRoutes.push(route);
  }
  if(b.movementBuffRanks.length){
   const automatic=b.type==='passive'&&(b.attackTriggerRanks?.length||b.targetProcRanks?.length||b.reactiveCritRanks?.length||b.successfulAttackRanks?.length||b.movementBuffRanks.some(r=>r.reprieveHealthFraction>0));
   paths.push(automatic?(b.targetProcRanks?.length?'targetHitPassive':b.reactiveCritRanks?.length?'receivedCriticalPassive':b.successfulAttackRanks?.length?'successfulAttackPassive':b.movementBuffRanks.some(r=>r.reprieveHealthFraction>0)?'lethalDamageReprieve':'attackTriggeredPassive'):'buffSelf');if(!automatic)cr.buff++;
   row.visualFamilies??=[];
   for(const rank of b.movementBuffRanks){
    const positive=names=>rank.bonuses.some(x=>x.amount>0&&names.includes(x.key));
    const movement=b.number!==188&&(rank.movementPoints>0||rank.movementFraction>0);
    const attack=positive(['physicalAttack','attackSpeed','ambush','accuracy','criticalDamageBonus','critChanceRating','penetration'])||rank.damageBonuses.some(x=>x.physical&&x.amount>0);
    const guard=positive(['physicalDefense','block','dodge']);
    const physical=positive(['strength','dexterity','agility','luck']),body=positive(['vitality','maxHealth','healthRegen']);
    const magic=positive(['magicalAttack','magicalDefense','intelligence','wisdom','maxMana','manaRegen'])||rank.damageBonuses.some(x=>x.magical&&x.amount>0);
    const family=movement?'movementGold':attack?'physicalAttackRed':guard?'physicalGuardOrange':!magic&&physical?'physicalAttackRed':!magic&&body?'physicalGuardOrange':rank.arrowEffects?.ancestorCount>0?'ancestorsOnly':'noAssignedVisual';
    if(!row.visualFamilies.includes(family))row.visualFamilies.push(family);
   }
  }
  if(b.projectileRanks.some(r=>r.areaRadiusCentimeters>0))paths.push('physicalAreaAtImpact');
  if(b.projectileRanks.some(r=>r.danceHitCount>0))paths.push('movingTargetChain');
  if(b.dashRanks?.length)paths.push('directionalDash');
  if(b.movementBuffRanks.some(r=>r.stealth))paths.push('stealthWithPreparation');
  if(b.projectileRanks.some(r=>r.requiresStealth))paths.push('stealthAttack');
  if(b.projectileRanks.some(r=>r.shadowChargeMinSeconds>0))paths.push('shadowCharge');
  if(b.projectileRanks.some(r=>r.boundRollCentimeters>0))paths.push('boundShotRollPair');
  if(b.healingRanks.length){paths.push('healSelf');cr.healing++;}
  if(b.passiveStats.length){paths.push('permanentStats');cr.passiveStats++;}
  if(b.attackSacrificeRanks?.length)paths.push('attackSkillPassive');
  if(b.targetedModifierRanks?.length)paths.push('targetedModifiers');
  if(b.protectionRanks?.length)paths.push('protectionFilters');
  if(b.number===222&&s.skillLevelGrant)paths.push('selectedSkillLevelGrant');
  if(b.movementBuffRanks.some(r=>r.reprieveHealthFraction>0))paths.push('lethalDamageReprieve');
  if(b.movementBuffRanks.some(r=>r.shieldFraction>0))paths.push('absorptionShield');
  if(b.movementBuffRanks.some(r=>r.threatMultiplier!=null&&r.threatMultiplier!==1))paths.push('damageThreatModifier');
  if(b.projectileRanks.some(r=>r.activationThreat>0))paths.push('activationThreat');
  if(b.projectileRanks.some(r=>r.debuffs?.some(d=>d.kind==='taunt')))paths.push('forcedBasicAttackTarget');
  if(b.reactiveCritRanks?.length)paths.push('receivedCriticalPassive');
  if(b.successfulAttackRanks?.length)paths.push('successfulAttackPassive');
  if(b.passiveCooldownReductions?.length)paths.push('passiveCooldownReduction');
  if(b.passiveHealthDrainRanks?.length)paths.push('passiveHealthDrain');
  if(b.targetProcRanks?.length&&!paths.includes('targetHitPassive'))paths.push('targetHitPassive');
  if(b.type==='passive')cr.passive++;else {cr.active++;if(!paths.length)cr.withoutActivePath++;}
  for(const p of paths)if(!row.runtime.includes(p))row.runtime.push(p);
  if(b.buffUnavailableReason)row.buffUnavailable=b.buffUnavailableReason;
  const max=learnableSkillLevel(s,t.key);
  for(let rank=1;rank<=max;rank++){
   try{
    const resolved=resolveSkillAtLevel(s,rank,{classKey:t.key});
    if(s.type!=='passive')for(const key of ['mana','castTimeSeconds','cd']){
     // Special resources and per-impulse costs are valid definitions, not absent Mana prices.
     if(key==='mana'&&((s.resourceCosts??[]).some(c=>c.resource!=='mana'||c.unit==='fraction')
       ||s.lifeTransferSettings||s.activation==='toggle'&&(s.effects??[]).some(e=>e.type==='resourceDrain')))continue;
     // Movement actions use their own movement duration, not the ordinary spell cast field.
     if(key==='castTimeSeconds'&&s.type==='movement')continue;
     if(!Number.isFinite(resolved[key])){
      const id=`${key}: ${t.key}`;
      if(!row.missing.includes(id))row.missing.push(id);
     }
    }
   }catch(e){row.errors.push({class:t.key,rank,message:e.message});break;}
  }
 }
 classes.push(cr);
}
const all=[...rows.values()],assigned=all.filter(r=>r.assigned),active=assigned.filter(r=>r.type!=='passive');
const count=arr=>arr.reduce((o,r)=>(o[r.type]=(o[r.type]??0)+1,o),{});
const report={date:'2026-10-31',scope:'Local canonical data and exported numeric execution paths; a path does not prove full skill semantics, visuals or server-release acceptance.',summary:{definitions:all.length,assigned:assigned.length,reserve:all.length-assigned.length,types:count(all),assignedTypes:count(assigned),classMapped:assigned.filter(r=>r.classes.length).length,activeAssigned:active.length,activeWithAnyPath:active.filter(r=>r.runtime.some(p=>p!=='permanentStats')).length,activeWithoutPath:active.filter(r=>!r.runtime.some(p=>p!=='permanentStats')).length,attack:assigned.filter(r=>r.runtime.includes('attack')).length,buffSelf:assigned.filter(r=>r.runtime.includes('buffSelf')).length,healSelf:assigned.filter(r=>r.runtime.includes('healSelf')).length,passiveWithStats:assigned.filter(r=>r.runtime.includes('permanentStats')).length,passiveWithoutStats:assigned.filter(r=>r.type==='passive'&&!r.runtime.length).length,missingFirstLearningLevel:assigned.filter(r=>r.missing.includes('firstLearningLevel')).map(r=>r.number),missingLaterLearningLevels:assigned.filter(r=>r.missing.includes('laterRankLearningLevels')).length,errors:all.filter(r=>r.errors.length).map(r=>r.number)},classes,skills:all};
fs.writeFileSync('data/reports/skill-system-audit.json',JSON.stringify(report,null,2)+'\n');
console.log(JSON.stringify({summary:report.summary,classes},null,2));
