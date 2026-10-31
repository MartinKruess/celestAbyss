// Resolved rank effects, independent of presentation and target actor class.
const stats={pdef:'physicalDefense',mdef:'magicalDefense',patk:'physicalAttack',matk:'magicalAttack',atkSpeed:'attackSpeed',movementSpeed:'movementSpeed'};
export function targetDebuffs(s){
 const effects=[...(s.effects??[])];
 // Reviewed legacy definitions predate structured effects; never parse tooltips at runtime.
 if(s.nr===16)effects.push({key:'water-chains-root',type:'control',target:'enemy',controlKind:'root',durationSeconds:s.dur});
 if(s.nr===29)effects.push({key:'ice-lance-armor',type:'statModifier',target:'enemy',stat:'pdef',unit:'fraction',value:-.05,durationSeconds:5});
 const out=[];
 for(const e of effects){
  if(e.target!=='enemy'||e.applicationTrigger||e.minimumSkillLevel>(s.effectiveSkillLevel??s.currentSkillLv??0))continue;
  const d={damageSchool:e.damageSchool??'',status:e.damageSchool==='poison'&&e.type==='periodicDamage'?'poison':'',key:e.key,kind:'',stat:'',value:0,seconds:e.durationSeconds,chance:e.hitChance??1,interval:1,firstTick:1,group:e.endWith??e.key};
  if(e.type==='statModifier'&&stats[e.stat]&&e.unit==='fraction'&&e.value<=0){d.kind='stat';d.stat=stats[e.stat];d.value=-e.value;}
  else if(e.type==='control'&&['root','stun','dazed','freeze','paralysis','taunt','spellSuppression'].includes(e.controlKind)){d.kind=e.controlKind;}
  else if(e.type==='periodicDamage'&&e.unit==='flat'&&e.addsCasterMagicalAttack===false){d.kind='dot';d.value=e.value;d.interval=e.intervalSeconds;d.firstTick=e.firstTickAfterSeconds;}
  else if(e.type==='damageTakenBonus'&&e.unit==='fraction'&&e.damageSchool==='light'){d.kind='lightVulnerability';d.value=e.value;}
  else if(e.type==='damageReduction'&&e.unit==='fraction'){d.kind='reduction';d.value=e.value;}
  else continue;
  if(!d.key||!d.group||![d.value,d.seconds,d.chance,d.interval,d.firstTick].every(Number.isFinite)
    ||d.seconds<=0||d.seconds>86400||d.value<0||d.value>1e9||d.chance<0||d.chance>1||d.interval<=0||d.firstTick<=0
    ||(d.kind!=='dot'&&d.value>1))throw Error(`Invalid debuff ${s.nr}:${e.key}`);
  out.push(d);
 }
 return out;
}

// Only simple, reviewed single-target deliveries; special resource costs and areas stay gated.
export const debuffAttackExecution=[
 {number:72,classes:['ritualist','bloodmage'],physical:false},
 {number:89,classes:['butcher','destroyer'],physical:true},
 {number:111,classes:['villian','shadowwarrior'],physical:true},
 {number:115,classes:['villian','shadowwarrior'],physical:true},
 {number:30,classes:['druid','alchemist','healer','priest'],physical:false},
 {number:46,classes:['herbalist','witcher'],physical:false},
 {number:61,classes:['gladiator','berserker'],physical:true},
 {number:220,classes:['druid','alchemist'],physical:false},
];
