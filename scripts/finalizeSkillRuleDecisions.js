import 'dotenv/config';
import fs from 'node:fs/promises';
import assert from 'node:assert/strict';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';
const catalog=JSON.parse(await fs.readFile('data/skills.json','utf8'));
const originals=[70,83,108].map(n=>catalog.find(s=>s.nr===n));
const updated=originals.map(s=>structuredClone(s));
const [kunai,sacrifice,aura]=updated;
Object.assign(kunai.burstUsage,{partialBurstResetStatus:'defined',cooldownStartPolicy:'afterApplicationWindowRegardlessOfUses'});
kunai.description_de=kunai.description_de.replace('Zwischen Anwendungen liegen 0,5 Sekunden, nach der Folge 16 Sekunden Cooldown.','Zwischen Anwendungen liegen 0,5 Sekunden. Nach Ablauf des Anwendungsfensters beginnt der reguläre Cooldown von 16 Sekunden, unabhängig davon, ob nur ein Stoß oder die gesamte verfügbare Folge genutzt wurde.');
kunai.description_de=kunai.description_de.replace('Verhalten bei Heilung des Ziels über die Schwelle, Unterbrechung und unvollständigen Folgen bleibt offen.','Die Restnutzung verfällt mit dem Anwendungsfenster; eine unvollständige Folge verschiebt oder verhindert den regulären Cooldown nicht. Die genaue Länge des Anwendungsfensters und das Verhalten bei Heilung des Ziels über die Lebensschwelle bleiben separat festzulegen.');
kunai.description_eng=kunai.description_eng.replace('Uses are separated by 0.5 seconds, followed by a 16-second cooldown.','Uses are separated by 0.5 seconds. The regular 16-second cooldown starts when the application window expires, whether one use or the full available sequence was used.');
kunai.description_eng=kunai.description_eng.replace('Target healing above threshold, interruption and partial-sequence behavior remain pending.','Unused applications expire with the window; an incomplete sequence does not postpone or prevent the regular cooldown. The exact application-window duration and target healing above the health threshold remain separate details to define.');
Object.assign(sacrifice.attackSacrificeSettings,{nonAttackSkillInteractionStatus:'defined',excludesNonAttackSkills:true,damageBonusCalculationStatus:'defined',damageBonusCalculation:'normalAttackSkillDamageBonus'});
sacrifice.description_de=sacrifice.description_de.replace('vor etwaigen noch offenen Verrechnungsregeln.','im regulären Schadensablauf für Angriffsskills.');
sacrifice.description_de=sacrifice.description_de.replace('Nicht offensive Skills und die genaue Reihenfolge der Schadensmultiplikatoren bleiben offen.','Nicht offensive Fähigkeiten lösen weder Lebenspreis noch Schadensbonus aus. Der Bonus erhöht ausschließlich den gesamten Schaden offensiver Skills einschließlich des Waffen-/Charakteranteils über die normale Skill-Schadensberechnung; Auto-Attacks werden nicht verstärkt.');
sacrifice.description_eng=sacrifice.description_eng.replace('subject to damage-order rules still pending.','through the normal attack-skill damage calculation.');
sacrifice.description_eng=sacrifice.description_eng.replace('Non-offensive skill interaction and multiplier order remain pending.','Non-offensive abilities trigger neither this health cost nor this damage bonus. Apply the bonus to total offensive skill damage, including weapon/character contribution, through the normal skill-damage calculation; basic attacks are not enhanced.');
Object.assign(aura.sustainedActionSettings,{cancelsOnAnyOtherActiveAbility:true,cancelsOnStun:true,otherActionCancellationStatus:'defined'});
aura.description_de=aura.description_de.replace('Bewegung ist erlaubt; ein eigener Angriff oder eine andere aktive Heilung bricht das gesamte Feld und alle verbleibenden Ticks ab.','Bewegung ist erlaubt. Ein eigener Angriff, jede andere aktive Fähigkeit sowie Betäubung beenden das gesamte Aurafeld und alle verbleibenden Heilticks. Ohne vorzeitigen Abbruch endet es nach seiner regulären Laufzeit.');
aura.description_de=aura.description_de.replace('Regeln für andere Aktionen und ausdrückliche Unterbrechungseffekte bleiben zu prüfen.','');
aura.description_eng=aura.description_eng.replace('Movement is allowed; an own attack or another active healing action cancels the whole field and all remaining ticks.','Movement is allowed. An own attack, any other active ability or stun cancels the entire field and all remaining healing ticks. Otherwise it ends at its normal duration.');
aura.description_eng=aura.description_eng.replace('Other actions and explicit interruption effects remain to be reviewed.','');
for(const s of updated){s.description_de=s.description_de.replaceAll('  ',' ');s.description_eng=s.description_eng.replaceAll('  ',' ');await new SkillDataModel(s).validate();assert.notEqual(s.description_de,originals.find(o=>o.nr===s.nr).description_de);}
await fs.mkdir('tmp',{recursive:true});await fs.writeFile('tmp/final-skill-rule-proposals.json',JSON.stringify(updated,null,2)+'\n');
if(!process.argv.includes('--apply')){console.log('Validated Kunai window policy, aura interruption and offensive-only sacrifice rules. No writes.');process.exit(0);}
try{
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const normalize=r=>{const copy=JSON.parse(JSON.stringify(r));delete copy.__v;return copy;};
 const current=await SkillDataModel.collection.find({nr:{$in:[70,83,108]}}).toArray();assert.equal(current.length,3);
 for(const s of current)assert.deepEqual(normalize(s),originals.find(o=>o.nr===s.nr));
 const backup='data/balancing/history/before-final-skill-rules-20261031-'+Date.now();await fs.mkdir(backup,{recursive:true});await fs.writeFile(backup+'/skills.json',JSON.stringify(current.map(normalize),null,2)+'\n');
 for(const s of updated){
  const original=current.find(o=>o.nr===s.nr),fields={description_de:s.description_de,description_eng:s.description_eng};
  for(const key of ['burstUsage','attackSacrificeSettings','sustainedActionSettings'])if(s[key])fields[key]=s[key];
  const result=await SkillDataModel.collection.updateOne({_id:original._id,description_de:original.description_de},{$set:fields});assert.equal(result.matchedCount,1);
  assert.deepEqual(normalize(await SkillDataModel.collection.findOne({_id:original._id})),s);
 }
 console.log('Verified finalized rules for skills 70, 83, 108; backup: '+backup);
}catch(error){console.error('Final skill rule migration failed ('+error.name+'); credentials omitted.');process.exitCode=1;}
finally{await mongoose.disconnect();}
