import 'dotenv/config';
import fs from 'node:fs/promises';
import assert from 'node:assert/strict';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';
import {resolveSkillAtLevel} from '../services/skillLevel.js';
const original=JSON.parse(await fs.readFile('data/skills.json','utf8')).find(s=>s.nr===84),updated=structuredClone(original);
updated.triggerCondition.chancePerCheck=.01;
updated.triggerCondition.chancePerCheckScaling={type:'linear',base:.01,perLevel:.01};
updated.levelProgression.rules=updated.levelProgression.rules.filter(r=>r.path.join('.')!=='triggerCondition.chancePerCheckScaling');
updated.levelProgression.rules.push({path:['triggerCondition','chancePerCheckScaling'],rule:{kind:'linear',base:.01,perLevel:.01},source:'Confirmed 2026-10-31: one percent per learned rank'});
updated.description_de='Permanenter passiver Effekt. Eigene elektrische Angriffe können getroffene Gegner für 3 Sekunden paralysieren, sofern der interne Cooldown bereit ist. Die Auslösechance beträgt 1 Prozent auf Stufe 1 und steigt je weiterer Stufe um 1 Prozentpunkt bis auf 10 Prozent auf Stufe 10. Einzelzielangriffe betreffen nur ihr Ziel; bei elektrischen Flächenangriffen sind die davon getroffenen Gegner mögliche Empfänger. Kein Überspringen auf unbeteiligte Gegner. Periodischer Elektroschaden gehört zum verursachenden Elektroangriff und ist kein eigener Schadenseffekt von Lähmung. Begleiterangriffe zählen nicht. Interner Cooldown unverändert 30 Sekunden. Keine Aktivierungskosten.';
updated.description_eng='Permanent passive. Own electric attacks can paralyse affected enemies for 3 seconds while the internal cooldown is ready. Proc chance is 1 percent at rank 1, increasing by one percentage point per rank to 10 percent at rank 10. Single-target attacks affect only their target; electric area attacks may apply it to the enemies they hit. Does not jump to unrelated enemies. Periodic electric damage belongs to its originating electric attack; paralysis itself deals no additional electric damage. Companion attacks are excluded. Internal cooldown remains 30 seconds. No activation costs.';
await new SkillDataModel(updated).validate();
for(let rank=1;rank<=10;rank++)assert(Math.abs(resolveSkillAtLevel(updated,rank).triggerCondition.chancePerCheck-rank*.01)<1e-12);
try{
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const normalize=r=>{const s=JSON.parse(JSON.stringify(r));delete s.__v;return s;};const current=await SkillDataModel.collection.findOne({nr:84});assert.deepEqual(normalize(current),original);
 const backup='data/balancing/history/before-paralysis-ranks-20261031-'+Date.now();await fs.mkdir(backup,{recursive:true});await fs.writeFile(backup+'/skill.json',JSON.stringify(normalize(current),null,2)+'\n');
 const fields={triggerCondition:updated.triggerCondition,levelProgression:updated.levelProgression,description_de:updated.description_de,description_eng:updated.description_eng};
 const result=await SkillDataModel.collection.updateOne({_id:current._id,description_de:current.description_de},{$set:fields});assert.equal(result.matchedCount,1);assert.deepEqual(normalize(await SkillDataModel.collection.findOne({_id:current._id})),updated);
 console.log('Verified paralysis chance ranks 1–10: 1–10 percent; backup: '+backup);
}catch(error){console.error('Paralysis rank migration failed ('+error.name+'); credentials omitted.');process.exitCode=1;}
finally{await mongoose.disconnect();}
