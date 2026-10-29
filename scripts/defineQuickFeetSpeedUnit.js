import 'dotenv/config';
import fs from 'node:fs/promises';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';
try {
  if(process.env.MONGODB_DB_NAME!=='celestabyss_dev')throw Error('Wrong database');
  await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
  const before=await SkillDataModel.collection.findOne({nr:191});if(!before)throw Error('Missing skill');
  const set={
    description_de:'Gruppenbuff: +1 / +5,5 / +10 Laufgeschwindigkeitspunkte je Skillstufe. Ein Punkt erhöht sowohl Gehen als auch Laufen additiv um 1 cm/s. Bei den Grundwerten 240/600 cm/s ergibt Stufe 3 somit 250/610 cm/s. Dauer 10 Minuten, Cooldown 60 Sekunden, Castzeit 0,2 Sekunden. Mana-Kosten: 47 + 19 je weiterer Stufe. Erneutes Wirken erneuert die Dauer, ohne den Bonus zu stapeln.',
    description_eng:'Group buff: +1 / +5.5 / +10 movement-speed points by skill rank. Each point adds 1 cm/s to both walking and running. With base speeds of 240/600 cm/s, rank 3 gives 250/610 cm/s. Duration 10 minutes, cooldown 60 seconds, cast time 0.2 seconds. Mana cost: 47 + 19 per additional rank. Recasting refreshes duration without stacking the bonus.',
  };
  await fs.mkdir('tmp/quick-feet-before',{recursive:true});
  await fs.writeFile('tmp/quick-feet-before/skill.json',JSON.stringify(before,null,2)+'\n',{flag:'wx'}).catch(e=>{if(e.code!=='EEXIST')throw e;});
  const result=await SkillDataModel.collection.updateOne({_id:before._id,description_de:before.description_de,description_eng:before.description_eng},{$set:set});
  if(result.matchedCount!==1)throw Error('Concurrent catalog edit');
  const after=await SkillDataModel.collection.findOne({_id:before._id});
  for(const [key,value]of Object.entries(set))if(after[key]!==value)throw Error('Read-back mismatch');
  console.log('Quick Feet speed unit saved and verified. Numeric ranks and character skill levels unchanged.');
}catch(e){console.error('Quick Feet definition update failed ('+e.name+'); credentials omitted.');process.exitCode=1;}finally{await mongoose.disconnect();}
