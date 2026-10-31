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
 if(!before||before.maxSkillLv!==10)throw Error('Unexpected definition');
 const after=structuredClone(before);after._id=before._id;
 const index=after.effects.findIndex(e=>e.key==='shield-breaker-defense');
 if(index<0)throw Error('Missing modifier');
 after.effects[index].valueScaling={type:'linear',base:-.01,perLevel:-.01};
 const path=['effects',String(index),'valueScaling'];
 const existing=after.levelProgression.rules.find(e=>e.path.join('.')===path.join('.'));
 const rule={kind:'linear',base:-.01,perLevel:-.01};
 if(existing)existing.rule=rule;
 else after.levelProgression.rules.push({path,rule,source:'userConfirmedShieldBreakerScaling'});
 after.description_de=after.description_de.replace('ihre Stärke bleibt bei 1 Prozent','die Stärke steigt um einen Prozentpunkt je Skillstufe von 1 Prozent auf Stufe 1 auf 10 Prozent auf Stufe 10');
 after.description_eng=after.description_eng.replace('reduction strength remains at 1 percent','reduction strength increases by one percentage point per skill level, from 1 percent at level 1 to 10 percent at level 10');
 stage='validate';await new SkillDataModel(after).validate();
 const verify=s=>{
  for(const key of ['knight','templar']){
   const ranks=buildProjectileRanks(s,key);
   for(const [i,r] of ranks.entries())if(Math.abs(r.debuffs.find(e=>e.stat==='physicalDefense').value-(i+1)*.01)>1e-9)throw Error('Rank mismatch');
   if(ranks.at(-1).debuffs[0].seconds!==30)throw Error('Duration changed');
  }
 };
 stage='rank-check';verify(after);
 const backup='tmp/shield-breaker-reduction/'+Date.now();await fs.mkdir(backup,{recursive:true});
 await fs.writeFile(backup+'/before.json',JSON.stringify(before,null,2));
 stage='write';
 const fields=['effects','levelProgression','description_de','description_eng'];
 const result=await SkillDataModel.collection.updateOne({_id:before._id,effects:before.effects,levelProgression:before.levelProgression},{$set:Object.fromEntries(fields.map(k=>[k,after[k]]))});
 if(result.matchedCount!==1)throw Error('Concurrent change');
 stage='read-back';verify(await SkillDataModel.findOne({nr:19}).lean());
 console.log('Brecher der Deckung verified: 1–10 percent over ten ranks; maximum duration stays 30 seconds.');
}catch(e){console.error('Breaker reduction update failed at '+stage+' ('+e.name+').');process.exitCode=1;}
finally{await mongoose.disconnect();}
