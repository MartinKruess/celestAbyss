import 'dotenv/config';
import fs from 'node:fs/promises';import assert from 'node:assert/strict';import mongoose from 'mongoose';import {SkillDataModel} from '../models/skillSchema.js';
try{
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const old=await SkillDataModel.collection.findOne({nr:51});assert.ok(old);
 const backup='data/balancing/history/before-fire-arrow-windup-'+Date.now();await fs.mkdir(backup,{recursive:true});await fs.writeFile(backup+'/51.json',JSON.stringify(old,null,2)+'\n');
 const set={castTimeSeconds:.25,description_de:old.description_de.replace('Zusätzliche Castzeit 0 Sekunden','Zusätzliche Castzeit 0,25 Sekunden'),description_eng:old.description_eng.replace('Additional cast time is 0 seconds','Additional cast time is 0.25 seconds')};
 await new SkillDataModel({...old,...set}).validate();const result=await SkillDataModel.collection.updateOne({_id:old._id,castTimeSeconds:old.castTimeSeconds},{$set:set});assert.equal(result.matchedCount,1);
 const after=await SkillDataModel.collection.findOne({_id:old._id});for(const[k,v]of Object.entries(set))assert.deepEqual(after[k],v);
 console.log('Fire Arrow preparation set to 0.25 seconds. Backup: '+backup);
}catch(e){console.error('Fire Arrow update failed: '+e.name);process.exitCode=1;}finally{await mongoose.disconnect();}
