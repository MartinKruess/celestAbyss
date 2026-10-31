import 'dotenv/config';
import fs from 'node:fs/promises';
import assert from 'node:assert/strict';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';
const catalog=JSON.parse(await fs.readFile('data/skills.json','utf8'));
const original=catalog.find(s=>s.nr===169);
assert.equal(original?.skillName_de,'Innere Unruhe');
const updated=structuredClone(original),effect=updated.effects.find(e=>e.type==='randomDamageBonus');
assert(effect?.randomDamageRange);
Object.assign(effect.randomDamageRange,{rerollPerAttackAction:false,rerollPerSkillApplication:false,rollOnBuffActivation:true,reuseRollForEntireBuff:true,reuseRollForAllHitsAndTicks:true,distribution:'uniformIntegerInclusive',distributionStatus:'defined'});
updated.description_de='Eigenbuff mit zusätzlichem magischem Skillschaden. Beim erfolgreichen Aktivieren wird einmalig eine ganze Zahl im Wertebereich der gelernten Stufe ausgewürfelt. Alle ganzen Zahlen einschließlich Unter- und Obergrenze sind gleich wahrscheinlich. Dieser eine Wert bleibt für die gesamte Buffdauer unverändert und wird jedem eigenen magischen Skilltreffer sowie jedem zugehörigen magischen Schadenstick zusätzlich angerechnet, auch bei Mehrfachtreffern. Es wird weder je Skill noch je Treffer oder Tick neu gewürfelt. Normale Auto-Attacks und Begleiterangriffe sind ausgeschlossen. Auf Stufe 1 liegt der Bonus zwischen 13 und 31. Je weiterer Stufe steigt die Untergrenze um 5 und die Obergrenze um 10, bis zu 58 bis 121 auf Stufe 10. Beispiel: Wird beim Aktivieren 85 ausgewürfelt, erhalten alle berechtigten magischen Skilltreffer und Schadensticks während dieser Aktivierung jeweils 85 zusätzlichen Skillschaden. Der Buff gibt keine Stärke, Intelligenz oder Angriffsgeschwindigkeit. Dauer steigt gleichmäßig von 30 auf 35 Sekunden. Cooldown 70 Sekunden, minus 1 je weiterer Stufe, bis zu 61 Sekunden. Castzeit fest 0,1 Sekunden auf allen Stufen, unabhängig von Angriffs- oder Castgeschwindigkeit. Animationsdauer ist davon getrennt. Aktivierungskosten 50 Mana auf Stufe 1, plus 13 je weiterer Stufe, maximal 167 auf Stufe 10, vor Rabatten.';
updated.description_eng='Self buff granting additional magical skill damage. On successful activation, roll one uniformly distributed integer, including both endpoints, within the learned rank range. Retain that exact value throughout the entire buff and add it to each own magical skill hit and associated magical damage-over-time tick, including multi-hit skills. Never reroll per skill, hit or tick. Basic attacks and companion attacks are excluded. Rank 1 range is 13–31; each additional rank increases the minimum by 5 and maximum by 10, reaching 58–121 at rank 10. For example, an activation roll of 85 grants 85 additional skill damage to every eligible magical hit and tick during that activation. Grants no Strength, Intelligence or attack speed. Duration increases evenly from 30 to 35 seconds. Cooldown is 70 seconds minus 1 per additional rank, reaching 61. Cast time is fixed at 0.1 seconds and unaffected by attack or cast speed. Animation duration is separate. Activation cost is 50 Mana plus 13 per additional rank, reaching 167 before discounts.';
await new SkillDataModel(updated).validate();
await fs.mkdir('tmp',{recursive:true});
await fs.writeFile('tmp/inner-restlessness-proposed.json',JSON.stringify(updated,null,2)+'\n');
if(!process.argv.includes('--apply')){console.log('Validated one uniform integer roll per buff activation; no database writes.');process.exit(0);}
try{
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const normalize=r=>{const copy=JSON.parse(JSON.stringify(r));delete copy.__v;return copy;};
 const current=await SkillDataModel.collection.findOne({nr:169});
 assert.deepEqual(normalize(current),original,'Development skill changed since export');
 const backup='data/balancing/history/before-inner-restlessness-20261031-'+Date.now();
 await fs.mkdir(backup,{recursive:true});
 await fs.writeFile(backup+'/skill.json',JSON.stringify(normalize(current),null,2)+'\n');
 const fields={effects:updated.effects,description_de:updated.description_de,description_eng:updated.description_eng};
 const result=await SkillDataModel.collection.updateOne({_id:current._id,effects:current.effects,description_de:current.description_de},{$set:fields});
 assert.equal(result.matchedCount,1,'Concurrent update rejected');
 assert.deepEqual(normalize(await SkillDataModel.collection.findOne({_id:current._id})),updated,'Readback differs');
 console.log('Updated and verified skill 169 only; backup: '+backup);
}catch(error){console.error('Inner Restlessness migration failed ('+error.name+'); credentials omitted.');process.exitCode=1;}
finally{await mongoose.disconnect();}
