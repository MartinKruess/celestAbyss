export function isArrowBuffEffect(e) {
  return (e.type==='periodicDamage'&&e.applicationTrigger==='ownArrowHit'&&e.damageSchool==='poison'
    &&e.intervalSeconds===1&&e.firstTickAfterSeconds===1&&e.maxStacksPerTarget===1)
    ||(e.type==='triggeredAttack'&&e.applicationTrigger==='ownBasicAttackHit'&&e.excludesTriggeredAttacks===true
      &&e.excludeCompanionAttacks===true&&e.addsCasterPhysicalAttack===false&&e.additionalProjectileCount===2);
}
export function arrowEffects(s) {
  const out={guaranteedCritical:s.attackExecution?.guaranteedCriticalHit===true,heal:0,stunChance:0,stunSeconds:0,
    attackSlowFraction:0,movementSlowFraction:0,slowSeconds:0,areaRadiusCentimeters:s.nr===88?400:0,
    poisonDamage:0,poisonChance:0,poisonSeconds:0,ancestorDamage:0,ancestorCount:0};
  for(const e of s.effects??[]) {
    if(e.type==='heal'&&e.target==='self'&&!e.intervalSeconds)out.heal+=e.value;
    if(e.type==='control'&&e.controlKind==='stun'){out.stunChance=e.hitChance??1;out.stunSeconds=e.durationSeconds;}
    if(e.type==='statModifier'&&e.target==='enemy'&&e.unit==='fraction'){
      if(e.stat==='atkSpeed')out.attackSlowFraction=Math.max(0,-e.value);
      if(e.stat==='movementSpeed')out.movementSlowFraction=Math.max(0,-e.value);
      out.slowSeconds=Math.max(out.slowSeconds,e.durationSeconds??0);
    }
    if(isArrowBuffEffect(e)&&e.type==='periodicDamage')Object.assign(out,{poisonDamage:e.value,poisonChance:e.applicationChance,poisonSeconds:e.durationSeconds});
    if(isArrowBuffEffect(e)&&e.type==='triggeredAttack')Object.assign(out,{ancestorDamage:e.value,ancestorCount:e.additionalProjectileCount});
  }
  for(const [key,value]of Object.entries(out))if(key!=='guaranteedCritical'&&(!Number.isFinite(value)||value<0||value>1e9))throw Error('Invalid arrow effect');
  for(const key of ['stunChance','poisonChance','attackSlowFraction','movementSlowFraction'])if(out[key]>1)throw Error('Invalid arrow effect chance');
  return out;
}
