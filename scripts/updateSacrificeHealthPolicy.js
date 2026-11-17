import 'dotenv/config';
import fs from 'node:fs/promises';
import assert from 'node:assert/strict';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';
const original=JSON.parse(await fs.readFile('data/skills.json','utf8')).find(s=>s.nr===83);
assert.equal(original?.skillName_de,'Opfergabe');
const updated=structuredClone(original);
Object.assign(updated.attackSacrificeSettings,{lethalCostPolicyStatus:'defined',lethalCostPolicy:'rejectApplicationWhenCostWouldKill',healthCostTiming:'onSuccessfulReleaseWithMana'});
updated.description_de=updated.description_de.replace('Nicht offensive Skills, tödlicher Lebenspreis, genaue Reihenfolge der Schadensmultiplikatoren sowie HP-Regeneration werden noch geprüft.','Der Lebenspreis wird einmal bei erfolgreicher Auslösung zusammen mit den Manakosten bezahlt. Würde der Lebenspreis den Anwender töten, wird die gesamte Anwendung verhindert: Aktuelle HP müssen strikt größer als die HP-Kosten sein. Eine so verhinderte Anwendung verbraucht weder HP noch Mana und startet keinen Cooldown. Nicht offensive Skills und die genaue Reihenfolge der Schadensmultiplikatoren bleiben offen. Normale Heilung und HP-Regeneration bleiben erhalten.');
updated.description_eng=updated.description_eng.replace('Non-offensive skill interaction, lethal health costs, exact multiplier order and health regeneration remain pending.','Pay the health cost once on successful release together with Mana. Reject the whole application if its health cost would kill the caster: current HP must strictly exceed the health cost. Such a rejected release spends neither health nor Mana and starts no cooldown. Non-offensive skill interaction and multiplier order remain pending. Normal healing and HP regeneration remain available.');
assert.notEqual(updated.description_de,original.description_de);
await new SkillDataModel(updated).validate();
try{
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const normalize=r=>{const copy=JSON.parse(JSON.stringify(r));delete copy.__v;return copy;};
 const current=await SkillDataModel.collection.findOne({nr:83});
 assert.deepEqual(normalize(current),original);
 const backup='data/balancing/history/before-sacrifice-health-20261031-'+Date.now();
 await fs.mkdir(backup,{recursive:true});await fs.writeFile(backup+'/skill.json',JSON.stringify(normalize(current),null,2)+'\n');
 const result=await SkillDataModel.collection.updateOne({_id:current._id,description_de:current.description_de,attackSacrificeSettings:current.attackSacrificeSettings},{$set:{attackSacrificeSettings:updated.attackSacrificeSettings,description_de:updated.description_de,description_eng:updated.description_eng}});
 assert.equal(result.matchedCount,1);
 assert.deepEqual(normalize(await SkillDataModel.collection.findOne({_id:current._id})),updated);
 console.log('Updated and verified sacrifice health policy; backup: '+backup);
}catch(error){console.error('Sacrifice migration failed ('+error.name+'); credentials omitted.');process.exitCode=1;}
finally{await mongoose.disconnect();}
