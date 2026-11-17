import 'dotenv/config';
import fs from 'node:fs/promises';
import assert from 'node:assert/strict';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';
const original=JSON.parse(await fs.readFile('data/skills.json','utf8')).find(s=>s.nr===108),updated=structuredClone(original);
Object.assign(updated.sustainedActionSettings,{cancelsOnActionInterruptingControl:true,cancelsOnMovementOnlyControl:false});
updated.description_de=updated.description_de.replace('Ein eigener Angriff, jede andere aktive Fähigkeit sowie Betäubung beenden das gesamte Aurafeld und alle verbleibenden Heilticks.','Ein eigener Angriff, jede andere aktive Fähigkeit sowie jede Betäubung und andere Kontrollwirkungen, die aktive Angriffe oder aktive Fähigkeiten unterbrechen, beenden das gesamte Aurafeld und alle verbleibenden Heilticks. Reine Bewegungssperren wie Festhalten oder Fesseln brechen es nicht ab, solange sie keine aktive Handlung unterbrechen.');
updated.description_eng=updated.description_eng.replace('An own attack, any other active ability or stun cancels the entire field and all remaining healing ticks.','An own attack, any other active ability, every stun and other control effects that interrupt active attacks or abilities cancel the entire field and all remaining healing ticks. Movement-only restrictions such as roots or snares do not cancel it unless they also interrupt active actions.');
assert.notEqual(updated.description_de,original.description_de);await new SkillDataModel(updated).validate();
try{
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const normalize=r=>{const c=JSON.parse(JSON.stringify(r));delete c.__v;return c;};
 const current=await SkillDataModel.collection.findOne({nr:108});assert.deepEqual(normalize(current),original);
 const backup='data/balancing/history/before-aura-control-20261031-'+Date.now();await fs.mkdir(backup,{recursive:true});await fs.writeFile(backup+'/skill.json',JSON.stringify(normalize(current),null,2)+'\n');
 const result=await SkillDataModel.collection.updateOne({_id:current._id,description_de:current.description_de},{$set:{sustainedActionSettings:updated.sustainedActionSettings,description_de:updated.description_de,description_eng:updated.description_eng}});assert.equal(result.matchedCount,1);
 assert.deepEqual(normalize(await SkillDataModel.collection.findOne({_id:current._id})),updated);
 console.log('Verified aura action-interruption rule; movement-only roots excluded. Backup: '+backup);
}catch(error){console.error('Aura control migration failed ('+error.name+'); credentials omitted.');process.exitCode=1;}
finally{await mongoose.disconnect();}
