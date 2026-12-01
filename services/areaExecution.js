import {curveValue} from './skillProgression.js';
// Dedicated execution plans. No tooltip parsing and no replication of rank plans.
export const batchAreaNumbers=[8,9,31,40,48,56,62,99,101,106,109,110,112,117,118,127,180,211,212,213,216,217,219,227,235,239,256,258];
const lightmage=['luminet','lightmage'];
export const batchAreaClasses={8:['luminet'],9:['druid'],31:['herbalist'],40:['knight'],48:['ritualist'],56:['herbalist'],62:['shaman'],99:['ritualist'],101:['healer','priest',...lightmage],106:['gladiator','adventurer','shaman'],109:['gladiator'],110:['ritualist'],112:['herbalist'],117:lightmage,118:['druid'],127:['gladiator'],180:['ritualist'],211:lightmage,212:['druid','luminet'],213:lightmage,216:lightmage,217:['luminet','healer'],219:['druid'],227:['butcher'],235:['ritualist'],239:['healer'],256:['shaman'],258:['shaman']};
export function areaExecution(s){
 if(!batchAreaNumbers.includes(s.nr))return undefined;
 const n=s.nr,level=s.effectiveSkillLevel??s.currentSkillLv??1,a={...s.attackArea},x=s.attackExecution??{};
 if(a.radiusScaling)a.radiusMeters=curveValue(a.radiusScaling,level);if(a.maxTargetsScaling)a.maxTargets=curveValue(a.maxTargetsScaling,level);
 const p={version:1,number:n,shape:a.shape??'circle',center:a.center??(n===40?'caster':'selectedTarget'),radius:100*(a.radiusMeters??a.rangeMeters??s.areaSettings?.radiusMeters??0),length:100*(a.lengthMeters??0),width:100*(a.widthMeters??0),angle:a.halfAngleDegrees??0,maxTargets:a.maxTargets??a.maxTargetsPerWave??0,random:a.targetSelection?.startsWith('random')??false,followSpeed:a.trackingSpeedFractionOfStandardMovement??0,duration:s.dur??0,healFraction:n===9?0.15:0,groupTargets:n===9,healthFraction:0,knockback:100*(x.knockbackMeters??0),threat:n===40?5000:0,phases:[],effects:[]};
 if(n===40)p.alliedMagicBonus=s.effects.find(e=>e.key==='redeeming-field-magic')?.value??0;
 if(n===256){p.radius=0;p.splinters={near:200,far:300,depth:250,max:4,fraction:.1};}
 const physical=['physical','mixed'].includes(s.damageType)||[40,106,109,127,256,258].includes(n);
 const add=(at,base=s[physical?'patk':'matk']??0,physicalDamage=physical,multiplier=1,mode='area',attack=true)=>p.phases.push({at,base,physical:physicalDamage,multiplier,mode,attack});
 if([109,127,180].includes(n))p.resourceGate=true;
 if(n===101){
  const field=s.effects.find(e=>e.key==='swords-light-intelligence-field');
  p.fieldIntelligence=field.value;
  p.fieldStartSeconds=.52;
  p.duration=field.durationSeconds+p.fieldStartSeconds;
  add(.38,s.matk,false,1,'primary');
 }
 else if(n===99){p.healthFraction=.25;add(2,(s.matk??666),false);p.sacrificeMultiplier=curveValue(x.additionalDamageFromSacrificedHealth,s.effectiveSkillLevel??s.currentSkillLv??1);p.knockback=100;}
 else if(n===118){add(0,s.patk,true,1,'primary');add(s.dur,s.matk,false);p.pullRadius=100*s.areaSettings.radiusMeters;p.pullSpeeds=[1.1,1,.9];p.pullZones=[.3,.7,1];}
 else if(n===212){
  p.magicalBaseDamage=s.matk;
  for(const hit of x.hitSequence)add(hit.offsetSeconds,s.patk,true,hit.damageMultiplier,'primary');
 }
 else if(n===211){
  const first=s.waveDamageProfile.visualPreludeSeconds;
  for(let wave=0;wave<x.hitCount;wave++)add(first+wave*.75,s.matk,false,1/x.hitCount);
  p.duration=p.phases.at(-1).at;
 }
 else if(n===117){
  p.radius=175;
  for(const hit of x.hitSequence)add(hit.offsetSeconds,s.matk,false,hit.damageMultiplier);
  p.duration=p.phases.at(-1).at;
 }
 else if(n===213){
  p.duration=(s.animationDurationSeconds??1)+.16;
  add(p.duration,s.matk,false,1,'primary');
 }
 else if(n===216){
  for(const at of [.15,.325,.50])add(at,s.matk,false,1,'primary');
  p.duration=p.phases.at(-1).at;
 }
 else if(n===219){
  p.center='caster';
  p.radius=235; // Development radius from the approved hip-height burst preview.
  add(0,s.matk,false,1,'area',false);
 }
 else if(n===256){for(const at of [0,.4,.8,1.2,2])add(at,s.patk,true,1,'plate');}
 else if(n===235){for(const w of x.meteorWaveSequence)add(w.offsetSeconds,s.patk??s.matk,true,w.damageFraction);p.attackUsesMagic=true;}
 else if(n===56&&x.hitSequence?.length){
  for(const pulse of x.hitSequence)add(pulse.offsetSeconds,s.matk,false,pulse.damageMultiplier);
 }
 else if(n===258){add(0,s.patk,true);if((s.effectiveSkillLevel??s.currentSkillLv)>=6)add(.85,273,true,1,'area',false);p.platform=true;p.innerRadius=100;p.duration=5.85;}
 else{
  if(![9,112,239].includes(n))add(n===110?.5:n===217?2:0,s[physical?'patk':'matk']??0,physical,1,n===62?'primary':'area');
  for(const e of s.effects??[])if(e.type==='periodicDamage')for(let at=e.firstTickAfterSeconds;at<=e.durationSeconds+1e-6;at+=e.intervalSeconds)add(at,e.initialCalculatedDamageFraction?(s.matk??0):e.value,false,e.initialCalculatedDamageFraction??1);
 }
 for(const e of s.effects??[])if(['statModifier','control','damageTakenBonus'].includes(e.type)&&['enemy','enemiesInArea'].includes(e.target)&&e.controlKind!=='pull'){
  // This freeze travels in the landed-hit debuffs, where it can share the passive chance roll.
  if(e.key==='frost-shower-freeze')continue;
  p.effects.push({key:e.key,kind:e.type==='control'?e.controlKind:e.type==='damageTakenBonus'?'electricVulnerability':e.unit==='flat'?'flatStat':'stat',stat:({pdef:'physicalDefense',mdef:'magicalDefense',accuracy:'accuracy',movementSpeed:'movementSpeed'})[e.stat]??'',value:Math.abs(e.value??0),seconds:e.durationSeconds??1,aura:!!e.onlyWhileTargetInsideArea,stack:e.additionalSlowFractionPerHit??0,cap:e.maximumSlowFraction??0});
 }
 if(!p.phases.length||p.phases.some(x=>![x.at,x.base,x.multiplier].every(Number.isFinite)))throw Error('Invalid area phases '+n);
 return p;
}
