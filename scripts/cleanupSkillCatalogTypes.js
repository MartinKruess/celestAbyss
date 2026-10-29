import 'dotenv/config';
import fs from 'node:fs/promises';
import assert from 'node:assert/strict';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';

// Reviewed cleanup: movement is not a buff; obsolete Aurora component blessings
// are archived, without renumbering remaining skills or changing class ownership.
try {
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:'celestabyss_dev',autoIndex:false,serverSelectionTimeoutMS:10000});
 const col=SkillDataModel.collection;
 const before=await col.find({nr:{$in:[14,21,25,195,196,197,198,199]}}).sort({nr:1}).toArray();
 const moving=before.filter(s=>[14,21,25].includes(s.nr));
 assert.equal(moving.length,3);
 for(const s of moving){assert.equal(s.target,'self');assert.equal(s.effectKind,'movement');assert(['buff','movement'].includes(s.type));await new SkillDataModel({...s,type:'movement'}).validate();}
 for(const nr of [195,196])assert.deepEqual(before.find(s=>s.nr===nr).charClass,[], 'Reserve skill ownership must remain empty');
 assert.match(before.find(s=>s.nr===197).description_de,/vereint/);
 const retired=before.filter(s=>[198,199].includes(s.nr));
 assert(retired.length===0||retired.length===2);
 for(const s of retired)assert.deepEqual(s.charClass,[], 'Cannot retire an assigned blessing');
 const backup='data/balancing/history/skill-types-cleanup-'+Date.now();
 await fs.mkdir(backup,{recursive:true});
 await fs.writeFile(backup+'/before.json',JSON.stringify(before,null,2)+'\n');
 await fs.writeFile(backup+'/retired-blessings.json',JSON.stringify(retired,null,2)+'\n');
 for(const s of moving){
  await col.updateOne({_id:s._id,type:s.type},{$set:{type:'movement'}});
  const after=await col.findOne({_id:s._id});assert.deepEqual(after,{...s,type:'movement'});
 }
 for(const s of retired){const result=await col.deleteOne({_id:s._id,nr:s.nr,charClass:[]});assert.equal(result.deletedCount,1);}
 assert.equal(await col.countDocuments({nr:{$in:[198,199]}}),0);
 await fs.writeFile('data/balancing/skill-types-cleanup-decision.json',JSON.stringify({status:'appliedAndVerified',backup,movementSkillNumbers:[14,21,25],retiredSkillNumbers:[198,199],replacementSkillNumber:197,unassignedReserveSkillNumbersUnchanged:[195,196],stableNumbersPreserved:true},null,2)+'\n');
 console.log('Verified movement classification and archived obsolete blessings. Reserve ownership unchanged.');
} catch(error){console.error('Skill cleanup failed ('+error.name+'); credentials omitted.');if(error.name==='AssertionError')console.error(error.message);process.exitCode=1;}
finally {await mongoose.disconnect();}
