import {curveValue,evaluateProgression} from './skillProgression.js';
export {curveValue} from './skillProgression.js';
export function chargedMistPulses(skill){
 const sequence=skill.attackExecution?.hitSequence;
 if(!sequence?.length)return undefined;
 const duration=curveValue(skill.durationScaling,skill.maxSkillLv)??skill.dur;
 const pulses=sequence.filter(phase=>phase.offsetSeconds<duration);
 const total=pulses.reduce((sum,phase)=>sum+phase.damageMultiplier,0);
 if(!(total>0))throw Error('Charged Mist has no damaging pulse in its resolved duration');
 return pulses.map(phase=>({...phase,damageMultiplier:phase.damageMultiplier/total}));
}
export function casterAttackForDamage(skill,stats,damageStat){
 return damageStat==='patk'?stats[skill.attackExecution?.physicalDamageAttackSource??'physicalAttack']+(stats.physicalSkillDamageBonus??0):stats.magicalAttack+(stats.magicalSkillDamageBonus??0);
}
export function skillValue(skill,key){const entry=skill.levelProgression?.rules.find(e=>e.path.length===2&&e.path[0]==='statScaling'&&e.path[1]===key);return entry?evaluateProgression(entry.rule,skill.maxSkillLv):curveValue(skill.statScaling?.[key],skill.maxSkillLv)??skill[key]??0;}
export function evaluateDamagePhase(skill,stats,phase){
 if(skill.maxSkillLv<(phase.minimumSkillLevel??1))return 0;
 const attack=casterAttackForDamage(skill,stats,phase.stat);
 return (phase.baseDamage??skillValue(skill,phase.stat))+(phase.addsCasterAttack?attack:0);
}
export function evaluateSequenceHit(skill,stats,phase,{extraSkillBase=0,extraFlatDamage=0,totalMultiplier=1,baseMultiplier=1,physicalMultiplier=1,magicalMultiplier=1}={}){
 const p=skillValue(skill,'patk'),m=skillValue(skill,'matk');
 return ((p*baseMultiplier*phase.damageMultiplier+(p?casterAttackForDamage(skill,stats,'patk'):0))*physicalMultiplier+(m*baseMultiplier*phase.damageMultiplier+(m?casterAttackForDamage(skill,stats,'matk'):0))*magicalMultiplier+extraSkillBase*phase.damageMultiplier+extraFlatDamage)*totalMultiplier;
}
export function evaluateDamageSkill(skill,stats,{extraSkillBase=0,extraFlatDamage=0,totalMultiplier=1,baseMultiplier=1,physicalMultiplier=1,magicalMultiplier=1}={}){
  const level=skill.maxSkillLv,notes=[],p=skillValue(skill,'patk'),m=skillValue(skill,'matk');
  const execution=skill.attackExecution??{};
  const periodic=(skill.effects??[]).filter(e=>e.type==='periodicDamage');
  const periodicOnly=[9,112,202,239].includes(skill.nr);
  const hasPhysical=p!==0||(skill.nr===186&&skill.statScaling?.patk!==undefined);
  const single=(hasPhysical?p*baseMultiplier+casterAttackForDamage(skill,stats,'patk'):0)*physicalMultiplier+(m?m*baseMultiplier+casterAttackForDamage(skill,stats,'matk'):0)*magicalMultiplier+extraSkillBase+extraFlatDamage;
  let weight=1;
  if(execution.meteorWaveSequence?.length)weight=execution.meteorWaveSequence.reduce((a,h)=>a+h.damageFraction,0);
  else if(execution.hitSequence?.length&&skill.nr!==56)weight=execution.hitSequence.reduce((a,h)=>a+h.damageMultiplier,0);
  else if(execution.projectileWavesByLevel?.[level-1]?.counts)weight=execution.projectileWavesByLevel[level-1].counts.reduce((a,b)=>a+b,0);
  else weight=execution.empoweredBasicAttacks?(execution.hitCount??0)+execution.empoweredBasicAttacks:curveValue(execution.hitCountScaling,level)??execution.hitCount??1;
  if(execution.guaranteedCriticalHit){weight*=1+stats.criticalDamageBonus;notes.push('Garantierter Crit ×1,8 eingerechnet.');}
  if((skill.effects??[]).some(e=>e.type==='conditionalCriticalHit')){weight+=stats.criticalDamageBonus;notes.push('Erster Treffer normal, zweiter garantiert kritisch; keine zufälligen Crits.');}
  let initial=periodicOnly?0:single*weight,periodicDamage=0,uncertainCasterAttackContribution=0;
  if(execution.damagePhases?.length){
    initial=execution.damagePhases.reduce((sum,phase)=>sum+evaluateDamagePhase(skill,stats,phase)*(phase.stat==='patk'?physicalMultiplier:magicalMultiplier),0);
    notes.push('Getrennte physische/magische Schadensphasen; ein Ziel in allen Phasen angenommen.');
  }
  if(execution.physicalHitBaseScaling?.length){
    initial=execution.physicalHitBaseScaling.reduce((sum,hit)=>sum+((hit.base+(level-1)*hit.perLevel)*baseMultiplier+extraSkillBase+casterAttackForDamage(skill,stats,'patk')+extraFlatDamage)*physicalMultiplier,0);
    notes.push('Individuelle Grundschäden und voller P-Angriff je Treffer.');
  }
  if(execution.sequenceScalesSkillBaseOnly){
   initial=execution.hitSequence.reduce((sum,phase)=>sum+evaluateSequenceHit(skill,stats,phase,{extraSkillBase,extraFlatDamage,baseMultiplier,physicalMultiplier,magicalMultiplier}),0);
   notes.push('Skill-Grundschaden auf drei Phasen verteilt; voller Charakterangriff je Treffer.');
  }
  const ticks=[];
  for(const e of periodic){
    const duration=curveValue(e.durationScaling,level)??e.durationSeconds;
    const count=Math.max(0,Math.floor((duration-e.firstTickAfterSeconds+1e-8)/e.intervalSeconds)+1);
    let perTick;
    if(e.initialCalculatedDamageFraction!==undefined)perTick=initial*e.initialCalculatedDamageFraction;
    else {
      perTick=curveValue(e.valueScaling,level)??e.value;
      if(e.addsCasterMagicalAttack===true)perTick+=casterAttackForDamage(skill,stats,'matk');
      else if(e.addsCasterMagicalAttack===undefined){notes.push('Charakterangriff je DoT-Tick nicht definiert: Hauptwert zählt nur den gespeicherten Tick-Grundschaden.');uncertainCasterAttackContribution+=count*stats.magicalAttack;}
      perTick*=e.damageTypes?.includes('physical')&&!e.damageTypes.includes('magical')?physicalMultiplier:magicalMultiplier;
    }
    periodicDamage+=count*perTick;ticks.push({count,perTick});
  }
  if(skill.nr===211)notes.push('Aurora-Welle vorläufig einmal im Zentrum; Trefferzahl noch offen.');
  if([227,234].includes(skill.nr)&&!skill.statScaling?.patk)notes.push('Nur gespeicherter Grundwert; keine Max-Level-Steigerung hinterlegt.');
  if(skill.nr===99)notes.push('Charakter-M-Angriff vorläufig addiert; endgültige Beteiligung noch offen.');
  if(execution.empoweredBasicAttacks)notes.push('Drei ausgelöste Explosionspfeile enthalten; keine zusätzlichen normalen Auto-Attacks.');
  const total=(initial+periodicDamage)*totalMultiplier;
  if(!Number.isFinite(total)||total<0)throw Error('Invalid damage for '+skill.nr);
  return {nr:skill.nr,name:skill.skillName_de,level,cooldownSeconds:curveValue(skill.cooldownScaling,level)??skill.cd??null,physicalBase:p,magicalBase:m,characterPhysicalAttack:stats.physicalAttack,characterMagicalAttack:stats.magicalAttack,hitWeight:weight,initialDamage:initial*totalMultiplier,periodicDamage:periodicDamage*totalMultiplier,ticks,damage:total,uncertainCasterAttackContribution:uncertainCasterAttackContribution*totalMultiplier,notes};
}
