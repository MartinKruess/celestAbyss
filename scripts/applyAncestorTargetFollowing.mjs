import 'dotenv/config';
import fs from 'node:fs/promises';
import mongoose from 'mongoose';
import {isDeepStrictEqual} from 'node:util';
import {SkillDataModel} from '../models/skillSchema.js';

// Staged definition update. Default/check never writes to the database.
try{
 const apply=process.argv.includes('--apply');
 if(process.argv.slice(2).some(v=>!['--check','--apply'].includes(v)))throw Error('Use --check or --apply');
 if(process.env.MONGODB_DB_NAME!=='celestabyss_dev')throw Error('Development database required');
 const catalog=JSON.parse(await fs.readFile('data/skills.json','utf8')),local=catalog.find(s=>s.nr===157);
 if(local.cd!==90||local.dur!==12||local.effects[0].additionalProjectileCount!==2||local.effects[0].requiresOriginalTarget!==false)throw Error('Unexpected staged ancestor definition');
 await new SkillDataModel(local).validate();
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const before=await SkillDataModel.collection.findOne({nr:157});if(!before)throw Error('Missing skill');
 const keys=['effects','description_de','description_eng'];
 const unchanged=JSON.parse(JSON.stringify(before));delete unchanged.__v;const expected={...local};
 for(const k of keys){delete unchanged[k];delete expected[k];}
 if(!isDeepStrictEqual(unchanged,expected))throw Error('Unrelated ancestor definition changed');
 const patch=Object.fromEntries(keys.map(k=>[k,local[k]]));
 if(keys.every(k=>isDeepStrictEqual(JSON.parse(JSON.stringify(before[k])),local[k]))){console.log('Ancestor target following definition already matches.');}
 else if(!apply){console.log('Ancestor target-following update checked; pending installation. No database writes.');}
 else{
  await fs.mkdir('tmp',{recursive:true});await fs.writeFile(`tmp/ancestor-target-before-${Date.now()}.json`,JSON.stringify(before,null,2));
  const result=await SkillDataModel.collection.updateOne({_id:before._id,nr:157,effects:before.effects,description_de:before.description_de,description_eng:before.description_eng},{$set:patch});
  if(result.matchedCount!==1)throw Error('Definition changed during update');
  console.log('Updated only ancestor targeting text/effects; previous definition backed up. Export the catalog after installation.');
 }
}catch(error){console.error('Ancestor update check failed:',error.name);process.exitCode=1;}finally{await mongoose.disconnect();}
