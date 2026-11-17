import 'dotenv/config';
import fs from 'node:fs/promises';
import assert from 'node:assert/strict';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';
try {
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const old=await SkillDataModel.collection.findOne({nr:53});assert.ok(old?.groundTether);
 const backup='data/balancing/history/before-ground-tether-3m-'+Date.now();await fs.mkdir(backup,{recursive:true});await fs.writeFile(backup+'/53.json',JSON.stringify(old,null,2)+'\n');
 const set={groundTether:{...old.groundTether,radiusMeters:3,smallSlowFraction:.6,mediumSlowFraction:.3},
 description_de:old.description_de.replace('1,5 Metern','3 Metern').replace('Small um 40 Prozent','Small um 60 Prozent').replace('Medium um 20 Prozent','Medium um 30 Prozent'),
 description_eng:old.description_eng.replace('1.5 meters','3 meters').replace('Small 40 percent','Small 60 percent').replace('Medium 20 percent','Medium 30 percent')};
 await new SkillDataModel({...old,...set}).validate();
 const result=await SkillDataModel.collection.updateOne({_id:old._id,groundTether:old.groundTether},{$set:set});assert.equal(result.matchedCount,1);
 const after=await SkillDataModel.collection.findOne({_id:old._id});for(const [key,value]of Object.entries(set))assert.deepEqual(after[key],value);
 assert.match(after.description_de,/3 Metern/);assert.match(after.description_de,/60 Prozent/);assert.match(after.description_de,/30 Prozent/);
 console.log('Bound Shot #53 saved: radius 3 m, small 60%, medium 30%. Backup: '+backup);
}catch(error){console.error('Ground tether update failed: '+error.name);process.exitCode=1;}finally{await mongoose.disconnect();}
