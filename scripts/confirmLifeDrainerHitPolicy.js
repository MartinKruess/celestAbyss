import 'dotenv/config';
import fs from 'node:fs/promises';
import assert from 'node:assert/strict';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';
const original=JSON.parse(await fs.readFile('data/skills.json','utf8')).find(s=>s.nr===72);
const description_de=original.description_de.replace('Heil-Auslösung bei verfehltem oder vollständig abgewehrtem Angriff wird noch geklärt.','Beide Heilanteile werden gemeinsam nur nach tatsächlich verursachtem Lebensschaden ausgelöst. Verfehlen, vollständiger Block und Schadensimmunität gewähren keine Heilung.');
const description_eng=original.description_eng.replace('Healing on missed or fully blocked attacks remains pending.','Both healing components trigger together only after actual health damage. Misses, fully blocked attacks and damage immunity grant no healing.');
const effects=original.effects.map(e=>({...e,requiresSuccessfulHit:true}));
await new SkillDataModel({...original,description_de,description_eng,effects}).validate();
try {
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const current=await SkillDataModel.collection.findOne({nr:72});assert.equal(current.description_de,original.description_de);assert.equal(current.description_eng,original.description_eng);
 const backup='data/balancing/history/before-life-drainer-hit-policy-'+Date.now();await fs.mkdir(backup,{recursive:true});await fs.writeFile(backup+'/skill.json',JSON.stringify(current,null,2)+'\n');
 const result=await SkillDataModel.collection.updateOne({_id:current._id,description_de:current.description_de},{$set:{description_de,description_eng,effects}});assert.equal(result.matchedCount,1);
 const checked=await SkillDataModel.collection.findOne({_id:current._id});assert.equal(checked.description_de,description_de);assert.deepEqual(JSON.parse(JSON.stringify(checked.effects)),effects);
 console.log('Verified life-drainer healing requires actual health damage. Backup: '+backup);
} catch(e){console.error('Life-drainer policy update failed ('+e.name+'); credentials omitted.');process.exitCode=1;}finally{await mongoose.disconnect();}
