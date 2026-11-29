import {buildRemainingBuffRanks} from './remainingSkillMechanics.js';
import {canonicalClassKey} from './classIdentity.js';
import { resolveSkillAtLevel } from './skillLevel.js';
import { learnableSkillLevel } from './skillLearningLimits.js';
import { characterError } from './characterPolicy.js';
import catalog from '../data/skills.json' with { type: 'json' };
import { curveValue } from './skillProgression.js';
import {arrowEffects,isArrowBuffEffect} from './hunterExecutionEffects.js';
import {attackTriggeredPassiveNumbers,buildAttackTriggeredPassiveRanks} from './attackTriggeredPassives.js';
import {buildPermafrostRanks} from './combatToggles.js';
import {buildReactiveCritRanks,buildSuccessfulAttackRanks} from './combatProtection.js';
import {buildElementalEnergyBuffRanks} from './targetPassives.js';

const keys={vita:'vitality',str:'strength',int:'intelligence',wis:'wisdom',dex:'dexterity',agi:'agility',luck:'luck',amb:'ambush',
  patk:'physicalAttack',matk:'magicalAttack',pdef:'physicalDefense',mdef:'magicalDefense',atkSpeed:'attackSpeed',
  health:'maxHealth',maxHealth:'maxHealth',maxMana:'maxMana',healthRegen:'healthRegen',manaRegen:'manaRegen',
  accuracy:'accuracy',dodge:'dodge',critChanceRating:'critChanceRating',critDamageBonus:'criticalDamageBonus',criticalDamageBonus:'criticalDamageBonus',block:'block',additionalBlockChance:'additionalBlockChance',penetration:'penetration'};
const usesActiveBuffRanks=s=>['buff','selfBuff'].includes(s.type)||s.nr===228;
export function buffUnavailableReason(s) {
  if(!usesActiveBuffRanks(s))return '';
  if(s.effectKind==='movement')return 'Bewegungsfähigkeit: benötigt ihren eigenen Bewegungsablauf.';
  if(s.target==='companions')return 'Begleiterbuff: benötigt die Begleiter-Ausführung.';
  if([188,34,165,228].includes(s.nr))return '';
  if([240,158].includes(s.nr)&&s.activation==='toggle')return '';
  if(s.activation==='toggle')return 'Toggle mit laufendem Verbrauch: benötigt den eigenen Umschalt-/Verbrauchsablauf.';
  if(s.nr!==175&&s.attributeExchangeSettings?.sourceStat)return s.attributeExchangeSettings.currentHealthAdjustmentStatus==='defined'
    ? 'Attributtausch: benötigt den eigenen Ausführungsablauf mit Begrenzung der aktuellen Lebenspunkte.'
    : 'Attributtausch: Umgang mit aktuellen Lebenspunkten ist noch offen.';
  if(s.stealthSettings?.preventsDirectTargeting)return 'Tarnung: Zielauswahl, Aufdeckung und Aggro müssen gemeinsam umgesetzt werden.';
  const unsupported=(s.effects??[]).filter(e=>!(s.nr===183&&e.type==='resourceCostReduction'&&e.resource==='stamina'&&e.targetSkillNumber===21&&e.unit==='flat')&&!isArrowBuffEffect(e)&&!(s.nr===189&&e.type==='resourceGain'&&e.resource==='mana'&&e.gainTrigger==='ownBasicAttack'&&e.oncePerAttackAction)&&!(s.nr===167&&e.type==='statusResistance'&&e.resistedStatus==='poison')&&!(s.nr===169&&e.type==='randomDamageBonus')&&!(e.type==='statModifier'&&e.target==='self'&&keys[e.stat])&&!(e.type==='damageBonus'&&e.target==='self'&&e.appliesTo==='allSkills'&&e.unit==='flat'&&(e.damageTypes?.length||e.eligibleSkillNumbers?.length)));
  const effectNames={shield:'Schild',damageBonus:'gebundener Angriffsbonus',resourceDrain:'laufender Verbrauch',periodicDamage:'trefferabhängiger Giftschaden',triggeredAttack:'ausgelöste Zusatzangriffe',resourceGain:'Ressourcengewinn durch Angriffe',threatMultiplier:'Aggroänderung',statusResistance:'Zustandsresistenz',randomDamageBonus:'wechselnder Schadensbonus',resourceCostReduction:'Skill-Verbrauchsrabatt'};
  if(unsupported.length)return 'Diese Wirkung ist im Spiel noch nicht verfügbar: '+[...new Set(unsupported.map(e=>effectNames[e.type]??'Sonderwirkung'))].join(', ')+'.';
  const first=resolveSkillAtLevel(s,1);
  if(!Number.isFinite(first.castTimeSeconds)||!Number.isFinite(first.mana)||!Number.isFinite(first.dur)||first.dur<=0)return 'Aktivierungskosten, Castzeit oder Wirkung noch nicht vollständig definiert.';
  return '';
}
// Historic transport name retained for compatibility with the first buff.
export function buildMovementBuffRanks(skill,classKey) {
  const special=buildRemainingBuffRanks(skill,classKey);if(special)return special;
  if(skill.nr===240)return buildPermafrostRanks(skill,classKey);
  if(skill.nr===257&&skill.type==='passive')return buildSuccessfulAttackRanks(skill,classKey).map(r=>r.buff);
  if(skill.nr===247&&skill.type==='passive')return buildReactiveCritRanks(skill,classKey).map(r=>r.buff);
  if(skill.nr===32&&skill.type==='passive')return buildElementalEnergyBuffRanks(skill,classKey);
  if(attackTriggeredPassiveNumbers.includes(skill.nr)&&skill.type==='passive')return buildAttackTriggeredPassiveRanks(skill,classKey).map(r=>r.buff);
  if(!usesActiveBuffRanks(skill)||buffUnavailableReason(skill))return [];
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
    if(s.nr===189){const e=s.effects.find(e=>e.type==='resourceGain');rank.basicAttackManaGain=i+1>=(e.minimumSkillLevel??1)?e.value:0;rank.requiredActiveSkills=e.requiredActiveSkillNumbers;}
    if(s.nr===188)Object.assign(rank,{stealth:true,stealthDelaySeconds:s.stealthSettings.activationDelaySeconds});
    if(s.nr===183)rank.dashStaminaReduction=s.effects.find(e=>e.key==='good-reflexes-dash-efficiency').value;
    if(s.nr===165)rank.threatMultiplier=s.effects.find(e=>e.type==='threatMultiplier').value;
    if(s.nr===167)rank.poisonResistance=s.effects.find(e=>e.type==='statusResistance').value;
    if(s.nr===169){const e=s.effects.find(e=>e.type==='randomDamageBonus'),v=e.randomDamageRange;rank.randomDamageMinimum=v.minimum+i*v.minimumPerAdditionalLevel;rank.randomDamageMaximum=v.maximum+i*v.maximumPerAdditionalLevel;}
    if(s.nr===175)rank.vitalityExchangeFraction=curveValue(s.attributeExchangeSettings.sourceFractionScaling,i+1);
    if(s.effects?.some(isArrowBuffEffect))rank.arrowEffects=arrowEffects(s);
    if([rank.movementPoints,rank.movementFraction,rank.mana,rank.castSeconds,rank.cooldownSeconds,rank.durationSeconds].some(v=>!Number.isFinite(v)||v<0||v>1e9)||rank.durationSeconds<=0||rank.durationSeconds>86400
      ||bonuses.some(b=>Math.abs(b.amount)>1e9)||damageBonuses.some(b=>!Number.isFinite(b.amount)||b.amount<0||b.amount>1e9))throw Error('Invalid buff rank');
    return rank;
  });
}
const supported=new Map(catalog.filter(s=>(usesActiveBuffRanks(s)||s.type==='passive'&&(s.nr===177||s.nr===32||s.nr===247||s.nr===257||attackTriggeredPassiveNumbers.includes(s.nr)))&&!buffUnavailableReason(s)).map(s=>[s.nr,s]));
export function normalizeActiveBuffs(value,learned=[]) {
  if(!Array.isArray(value)||value.length>64)throw characterError('INVALID_ACTIVE_BUFFS',400);
  const seen=new Set();
  return value.map(b=>{
    let definition=supported.get(b?.number);
    const bonus=b?.bonusLevels??0;
    if(!Number.isInteger(bonus)||bonus<0||bonus>1||bonus&&(!learned.some(s=>s.number===222&&s.level>0)||!definition?.charClass?.some(c=>canonicalClassKey(c)==='druid')))throw characterError('INVALID_ACTIVE_BUFFS',400);
    if(bonus)definition={...definition,_runtimeLevelBonus:bonus};
    if(!b||Object.keys(b).some(k=>!['bonusLevels','level','number','remainingSeconds','rolledDamage','exchangedVitality','shieldRemaining','shieldSupport','stealthDelayRemaining','stealthRevealRemaining'].includes(k))||!definition||seen.has(b.number)
      ||!Number.isInteger(b.level)||b.level<1||b.level>definition.maxSkillLv
      ||!Number.isFinite(b.remainingSeconds)||([240,158].includes(b.number)?b.remainingSeconds!==0:b.remainingSeconds<=0)||b.remainingSeconds>86400
      ||!learned.some(s=>s.number===b.number&&s.level>=b.level))throw characterError('INVALID_ACTIVE_BUFFS',400);
    const rank=buildMovementBuffRanks(definition,bonus?'druid':undefined)[b.level-1];
    if(b.number===169?(!Number.isInteger(b.rolledDamage)||b.rolledDamage<rank.randomDamageMinimum||b.rolledDamage>rank.randomDamageMaximum):b.rolledDamage!=null)throw characterError('INVALID_ACTIVE_BUFFS',400);
    if(b.number===175?(!Number.isFinite(b.exchangedVitality)||b.exchangedVitality<0||b.exchangedVitality>1e9):b.exchangedVitality!=null)throw characterError('INVALID_ACTIVE_BUFFS',400);
    if(b.number===34?(!Number.isFinite(b.shieldRemaining)||b.shieldRemaining<=0||b.shieldRemaining>1e12||typeof b.shieldSupport!=='boolean'):b.shieldRemaining!=null||b.shieldSupport!=null)throw characterError('INVALID_ACTIVE_BUFFS',400);
    if(b.number===188?(!Number.isFinite(b.stealthDelayRemaining)||b.stealthDelayRemaining<0||b.stealthDelayRemaining>rank.stealthDelaySeconds||!Number.isFinite(b.stealthRevealRemaining)||b.stealthRevealRemaining<0||b.stealthRevealRemaining>1||b.stealthRevealRemaining>b.remainingSeconds||(b.stealthDelayRemaining>0&&b.stealthRevealRemaining>0)):b.stealthDelayRemaining!=null||b.stealthRevealRemaining!=null)throw characterError('INVALID_ACTIVE_BUFFS',400);
    const duration=rank.durationSeconds+(b.number===188?b.stealthDelayRemaining:0);
    if(![240,158].includes(b.number)&&b.remainingSeconds>duration)throw characterError('INVALID_ACTIVE_BUFFS',400);
    seen.add(b.number);return {number:b.number,level:b.level,...(bonus?{bonusLevels:bonus}:{}),remainingSeconds:b.remainingSeconds,...(b.number===188?{stealthDelayRemaining:b.stealthDelayRemaining,stealthRevealRemaining:b.stealthRevealRemaining}:{}),...(b.number===34?{shieldRemaining:b.shieldRemaining,shieldSupport:b.shieldSupport}:{}),...(b.number===169?{rolledDamage:b.rolledDamage}:{}),...(b.number===175?{exchangedVitality:b.exchangedVitality}:{})};
  });
}
