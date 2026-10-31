import 'dotenv/config';
import fs from 'node:fs/promises';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';
import {buildProjectileRanks} from '../services/projectileSkills.js';
let stage='connect';
try{
 if(process.env.MONGODB_DB_NAME!=='celestabyss_dev')throw Error('Development database required');
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,serverSelectionTimeoutMS:10000});
 stage='read';
 const before=await SkillDataModel.findOne({nr:19}).lean();
 if(!before||before.maxSkillLv!==10)throw Error('Unexpected skill definition');
 stage='prepare';
 const after=structuredClone(before);after._id=before._id;
 const index=after.effects.findIndex(e=>e.key==='shield-breaker-defense');if(index<0)throw Error('Missing defense modifier');
 const curve={type:'linear',base:15,perLevel:15/9};
 after.durationScaling=structuredClone(curve);after.effects[index].durationScaling=structuredClone(curve);
 for(const path of [['durationScaling'],['effects',String(index),'durationScaling']]){
  const entry=after.levelProgression.rules.find(e=>e.path.join('.')===path.join('.'));if(!entry)throw Error('Missing progression rule');
  entry.rule={kind:'linear',base:15,perLevel:15/9};
 }
 after.description_de=after.description_de.replace('steigt um 1 Sekunde je weiterer Stufe auf 24 Sekunden','steigt gleichmäßig von 15 Sekunden auf Stufe 1 auf 30 Sekunden auf Stufe 10');
 after.description_eng=after.description_eng.replace('increases by 1 second per additional level to 24 seconds','increases evenly from 15 seconds at level 1 to 30 seconds at level 10');
 stage='validate';
 await new SkillDataModel(after).validate();
 stage='rank-verification';
 for(const key of ['knight','templar'])if(buildProjectileRanks(after,key).at(-1).debuffs[0].seconds!==30)throw Error('Duration verification failed');
 await fs.mkdir('tmp/shield-breaker-duration',{recursive:true});
 await fs.writeFile('tmp/shield-breaker-duration/before.json',JSON.stringify(before,null,2));
 const set=Object.fromEntries(['effects','durationScaling','levelProgression','description_de','description_eng'].map(k=>[k,after[k]]));
 stage='write';
 const result=await SkillDataModel.collection.updateOne({_id:before._id,effects:before.effects,levelProgression:before.levelProgression},{$set:set});
 if(result.matchedCount!==1)throw Error('Concurrent skill change');
 stage='read-back';
 for(const nr of [19,55]){
  const saved=await SkillDataModel.findOne({nr}).lean();
  for(const key of ['knight','templar'])if(buildProjectileRanks(saved,key).at(-1).debuffs[0].seconds!==30)throw Error('Read-back failed');
 }
 console.log('Both breakers verified at 30 seconds on rank 10; only #19 duration and descriptions changed.');
}catch(e){console.error('Breaker duration update failed at '+stage+' ('+e.name+').');if(stage==='rank-verification')console.error(e.message);if(e.name==='ValidationError')console.error(Object.keys(e.errors).join(', '));process.exitCode=1;}
finally{await mongoose.disconnect();}
