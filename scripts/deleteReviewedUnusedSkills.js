import 'dotenv/config';
import fs from 'node:fs/promises';
import assert from 'node:assert/strict';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';

// Explicit user deletion decision. Numbers remain unused; never renumber survivors.
const removed = new Map([[130,'Zielschuss'],[168,'Widerliches Gebräu'],[170,'Energie des Lebens'],[200,'Mana Umwandlung'],[210,'Lichtblitz']]);
try {
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');
 const local=JSON.parse(await fs.readFile('data/skills.json','utf8'));
 const targets=local.filter(s=>removed.has(s.nr));
 assert.equal(targets.length,5);
 for(const s of targets){assert.equal(s.skillName_de,removed.get(s.nr));assert.deepEqual(s.charClass,[]);}
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const collection=SkillDataModel.collection;
 const normalize=rows=>rows.map(s=>{const v=JSON.parse(JSON.stringify(s));delete v.__v;return v;});
 assert.deepEqual(normalize(await collection.find({}).sort({nr:1,_id:1}).toArray()),local,'Database and export must match before deletion');
 const ids=targets.map(s=>new mongoose.Types.ObjectId(s._id));
 const numbers=[...removed.keys()];
 const referenceQuery={$or:[{skills:{$in:ids}},{'learnedSkills.number':{$in:numbers}},{'toolbarSkills.number':{$in:numbers}},{'activeBuffs.number':{$in:numbers}},{forgottenSpellTarget:{$in:numbers}}]};
 const characterCollection=mongoose.connection.db.collection('characters');
 assert.equal(await characterCollection.countDocuments(referenceQuery),0,'Character references require explicit cleanup before deletion');
 const result=await collection.deleteMany({_id:{$in:ids},nr:{$in:numbers},charClass:{$size:0}});
 assert.equal(result.deletedCount,5);
 assert.equal(await collection.countDocuments({nr:{$in:numbers}}),0);
 assert.deepEqual(normalize(await collection.find({}).sort({nr:1,_id:1}).toArray()),local.filter(s=>!removed.has(s.nr)));
 await fs.writeFile('data/balancing/deleted-unused-skills.json',JSON.stringify({deletedAt:new Date().toISOString(),status:'permanentlyDeletedFromCatalogAndDevelopmentDatabase',skills:targets.map(s=>({number:s.nr,name:s.skillName_de})),numbersReserved:true,characterReferences:0},null,2)+'\n');
 console.log('Deleted exactly 5 unassigned definitions; all surviving records unchanged; no character references. Export the database next.');
} catch(error) {
 console.error(`Deletion failed (${error.name}); credentials omitted.`);process.exitCode=1;
} finally {await mongoose.disconnect();}
