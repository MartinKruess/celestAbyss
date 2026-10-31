import { resolveSkillAtLevel } from './skillLevel.js';
import { learnableSkillLevel } from './skillLearningLimits.js';
import { characterError } from './characterPolicy.js';
import catalog from '../data/skills.json' with { type: 'json' };
import { curveValue } from './skillProgression.js';
import {arrowEffects,isArrowBuffEffect} from './hunterExecutionEffects.js';

const keys={vita:'vitality',str:'strength',int:'intelligence',wis:'wisdom',dex:'dexterity',agi:'agility',luck:'luck',amb:'ambush',
  patk:'physicalAttack',matk:'magicalAttack',pdef:'physicalDefense',mdef:'magicalDefense',atkSpeed:'attackSpeed',
  health:'maxHealth',maxHealth:'maxHealth',maxMana:'maxMana',healthRegen:'healthRegen',manaRegen:'manaRegen',
  accuracy:'accuracy',dodge:'dodge',critChanceRating:'critChanceRating',critDamageBonus:'criticalDamageBonus',criticalDamageBonus:'criticalDamageBonus',block:'block',additionalBlockChance:'additionalBlockChance',penetration:'penetration'};
export function buffUnavailableReason(s) {
  if(!['buff','selfBuff'].includes(s.type))return '';
  if(s.effectKind==='movement')return 'Bewegungsfähigkeit: benötigt ihren eigenen Bewegungsablauf.';
  if(s.target==='companions')return 'Begleiterbuff: benötigt die Begleiter-Ausführung.';
  if(s.activation==='toggle')return 'Toggle mit laufendem Verbrauch: benötigt den eigenen Umschalt-/Verbrauchsablauf.';
  if(s.attributeExchangeSettings?.sourceStat)return 'Attributtausch: Umgang mit aktuellen Lebenspunkten ist noch offen.';
  if(s.stealthSettings?.preventsDirectTargeting)return 'Tarnung: Zielauswahl, Aufdeckung und Aggro müssen gemeinsam umgesetzt werden.';
  const unsupported=(s.effects??[]).filter(e=>!isArrowBuffEffect(e)&&!(e.type==='statModifier'&&e.target==='self'&&keys[e.stat])&&!(e.type==='damageBonus'&&e.target==='self'&&e.appliesTo==='allSkills'&&e.unit==='flat'&&(e.damageTypes?.length||e.eligibleSkillNumbers?.length)));
  const effectNames={shield:'Schild',damageBonus:'gebundener Angriffsbonus',resourceDrain:'laufender Verbrauch',periodicDamage:'trefferabhängiger Giftschaden',triggeredAttack:'ausgelöste Zusatzangriffe',resourceGain:'Ressourcengewinn durch Angriffe',threatMultiplier:'Aggroänderung',statusResistance:'Zustandsresistenz',randomDamageBonus:'wechselnder Schadensbonus',resourceCostReduction:'Skill-Verbrauchsrabatt'};
  if(unsupported.length)return 'Diese Wirkung ist im Spiel noch nicht verfügbar: '+[...new Set(unsupported.map(e=>effectNames[e.type]??'Sonderwirkung'))].join(', ')+'.';
  const first=resolveSkillAtLevel(s,1);
  if(!Number.isFinite(first.castTimeSeconds)||!Number.isFinite(first.mana)||!Number.isFinite(first.dur)||first.dur<=0)return 'Aktivierungskosten, Castzeit oder Wirkung noch nicht vollständig definiert.';
  return '';
}
// Historic transport name retained for compatibility with the first buff.
export function buildMovementBuffRanks(skill,classKey) {
  if(!['buff','selfBuff'].includes(skill.type)||buffUnavailableReason(skill))return [];
  return Array.from({length:learnableSkillLevel(skill,classKey)},(_,i)=>{
    const s=resolveSkillAtLevel(skill,i+1,{classKey}), bonuses=[];
    const add=(key,amount,fraction=false)=>{if(!key||!Number.isFinite(amount))throw Error('Invalid buff stat');if(amount!==0)bonuses.push({key,amount,fraction,sourceAttribute:''});};
    for(const [legacy,key]of Object.entries(keys))if(Number.isFinite(s[legacy])) {
      // Speed fractions are stored raw speed accumulators, not percentages of the total.
      const amount=legacy==='atkSpeed'&&s.statBonusUnits?.[legacy]==='ratingPoints'?s[legacy]/100:s[legacy];
      add(key,key==='additionalBlockChance'&&s.statBonusUnits?.[legacy]==='percentagePoints'?amount/100:amount,legacy!=='atkSpeed'&&!['critDamageBonus','criticalDamageBonus','additionalBlockChance'].includes(legacy)&&s.statBonusUnits?.[legacy]==='fraction');
    }
    if(s.statScaling?.mana?.type)add('maxMana',curveValue(s.statScaling.mana,i+1));
    const damageBonuses=[];
    for(const e of s.effects??[]) {
      if((e.minimumSkillLevel??1)>i+1)continue;
      if(e.type==='statModifier'&&!Number.isFinite(s[e.stat])&&!s.statScaling?.[e.stat])add(keys[e.stat],e.stat==='additionalBlockChance'&&e.unit==='percentagePoints'?e.value/100:e.value,e.unit==='fraction'&&!['atkSpeed','critDamageBonus','criticalDamageBonus','additionalBlockChance'].includes(e.stat));
      if(e.type==='damageBonus')damageBonuses.push({amount:e.value,physical:e.damageTypes?.includes('physical')??false,magical:e.damageTypes?.includes('magical')||Boolean(e.damageSchool),skillNumbers:e.eligibleSkillNumbers??[]});
    }
    const fraction=s.statBonusUnits?.movementSpeed==='fraction';
    const rank={movementPoints:fraction?0:s.movementSpeed??0,movementFraction:fraction?s.movementSpeed??0:0,mana:s.mana,castSeconds:s.castTimeSeconds,cooldownSeconds:s.cd,durationSeconds:s.dur,bonuses,damageBonuses};
    if(s.effects?.some(isArrowBuffEffect))rank.arrowEffects=arrowEffects(s);
    if([rank.movementPoints,rank.movementFraction,rank.mana,rank.castSeconds,rank.cooldownSeconds,rank.durationSeconds].some(v=>!Number.isFinite(v)||v<0||v>1e9)||rank.durationSeconds<=0||rank.durationSeconds>86400
      ||bonuses.some(b=>Math.abs(b.amount)>1e9)||damageBonuses.some(b=>!Number.isFinite(b.amount)||b.amount<0||b.amount>1e9))throw Error('Invalid buff rank');
    return rank;
  });
}
const supported=new Map(catalog.filter(s=>['buff','selfBuff'].includes(s.type)&&!buffUnavailableReason(s)).map(s=>[s.nr,s]));
export function normalizeActiveBuffs(value,learned=[]) {
  if(!Array.isArray(value)||value.length>64)throw characterError('INVALID_ACTIVE_BUFFS',400);
  const seen=new Set();
  return value.map(b=>{
    const definition=supported.get(b?.number);
    if(!b||Object.keys(b).sort().join(',')!=='level,number,remainingSeconds'||!definition||seen.has(b.number)
      ||!Number.isInteger(b.level)||b.level<1||b.level>definition.maxSkillLv
      ||!Number.isFinite(b.remainingSeconds)||b.remainingSeconds<=0||b.remainingSeconds>86400
      ||!learned.some(s=>s.number===b.number&&s.level>=b.level))throw characterError('INVALID_ACTIVE_BUFFS',400);
    const duration=resolveSkillAtLevel(definition,b.level).dur;
    if(b.remainingSeconds>duration)throw characterError('INVALID_ACTIVE_BUFFS',400);
    seen.add(b.number);return {number:b.number,level:b.level,remainingSeconds:b.remainingSeconds};
  });
}
