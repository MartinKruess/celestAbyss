import 'dotenv/config';
import fs from 'node:fs/promises';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';
try {
 if(process.env.MONGODB_DB_NAME!=='celestabyss_dev')throw Error('Development database required');
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,serverSelectionTimeoutMS:10000});
 const before=await SkillDataModel.findOne({nr:19}).lean();
 if(!before||!['Brecher der Deckung','Rüstungsbrecher'].includes(before.skillName_de))throw Error('Unexpected existing name');
 await fs.mkdir('tmp/armor-breaker-rename',{recursive:true});
 await fs.writeFile('tmp/armor-breaker-rename/before.json',JSON.stringify(before,null,2));
 const after={...before,skillName_de:'Rüstungsbrecher'};await new SkillDataModel(after).validate();
 const result=await SkillDataModel.collection.updateOne({_id:before._id,skillName_de:before.skillName_de},{$set:{skillName_de:after.skillName_de}});
 if(result.matchedCount!==1)throw Error('Concurrent change');
 if((await SkillDataModel.findOne({nr:19}).lean()).skillName_de!=='Rüstungsbrecher')throw Error('Readback failed');
 console.log('Skill 19 renamed to Rüstungsbrecher; skill 55 unchanged.');
} catch(error) {console.error('Rename failed ('+error.name+'); connection details omitted.');process.exitCode=1;}
finally {await mongoose.disconnect();}
