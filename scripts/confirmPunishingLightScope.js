import 'dotenv/config';
import fs from 'node:fs/promises';
import assert from 'node:assert/strict';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';
const original=JSON.parse(await fs.readFile('data/skills.json','utf8')).find(s=>s.nr===213);
const description_de=original.description_de.replace(' Weitere berechtigte Gegnertypen sind noch nicht festgelegt.','');
const description_eng=original.description_eng.replace(' Additional eligible creature types remain undefined.','');
try {
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const current=await SkillDataModel.collection.findOne({nr:213});
 assert.equal(current.description_de,original.description_de);assert.equal(current.description_eng,original.description_eng);
 const backup='data/balancing/history/before-punishing-light-scope-'+Date.now();await fs.mkdir(backup,{recursive:true});await fs.writeFile(backup+'/skill.json',JSON.stringify(current,null,2)+'\n');
 const result=await SkillDataModel.collection.updateOne({_id:current._id,description_de:current.description_de},{$set:{description_de,description_eng}});assert.equal(result.matchedCount,1);
 const checked=await SkillDataModel.collection.findOne({_id:current._id});assert.equal(checked.description_de,description_de);assert.equal(checked.description_eng,description_eng);
 console.log('Confirmed exclusive dark/demon bonus; removed obsolete open-type wording. Backup: '+backup);
} catch(e){console.error('Punishing light scope update failed ('+e.name+'); credentials omitted.');process.exitCode=1;}finally{await mongoose.disconnect();}
