import 'dotenv/config';
import fs from 'node:fs/promises';
import assert from 'node:assert/strict';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';
const original=JSON.parse(await fs.readFile('data/skills.json','utf8')).find(s=>s.nr===123),updated=structuredClone(original);
assert.equal(original.skillName_de,'Wiederaufladung');
updated.effects[0].valueScaling={type:'table',values:[5,8,12]};
const entry={path:['effects','0','valueScaling'],rule:{kind:'legacyTable',values:[5,8,12],beyond:'requiresDefinition'},source:'Confirmed 2026-10-31: permanent reduction 5/8/12 seconds; existing allSkills scope retained'};
updated.levelProgression.rules=updated.levelProgression.rules.filter(r=>r.path.join('.')!=='effects.0.valueScaling');updated.levelProgression.rules.push(entry);
updated.description_de='Permanente Passive des Kräuterkundlers und seiner Weiterentwicklung. Verkürzt die Abklingzeiten aller eigenen Skills auf Stufe 1 um 5 Sekunden, auf Stufe 2 um 8 Sekunden und auf Stufe 3 um 12 Sekunden. Keine manuelle Aktivierung, Aktivierungskosten oder begrenzte Wirkungsdauer. Keine Beschränkung auf eine bestimmte Skillliste.';
updated.description_eng='Permanent passive for the Herbalist and its advancement. Reduces all own skill cooldowns by 5 seconds at rank 1, 8 seconds at rank 2 and 12 seconds at rank 3. No manual activation, activation cost or limited duration. Not restricted to a particular skill list.';
await new SkillDataModel(updated).validate();
try{
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const normalize=r=>{const s=JSON.parse(JSON.stringify(r));delete s.__v;return s;};const current=await SkillDataModel.collection.findOne({nr:123});assert.deepEqual(normalize(current),original);
 const backup='data/balancing/history/before-recharge-ranks-20261031-'+Date.now();await fs.mkdir(backup,{recursive:true});await fs.writeFile(backup+'/skill.json',JSON.stringify(normalize(current),null,2)+'\n');
 const fields={effects:updated.effects,levelProgression:updated.levelProgression,description_de:updated.description_de,description_eng:updated.description_eng};const result=await SkillDataModel.collection.updateOne({_id:current._id,description_de:current.description_de},{$set:fields});assert.equal(result.matchedCount,1);assert.deepEqual(normalize(await SkillDataModel.collection.findOne({_id:current._id})),updated);
 console.log('Verified permanent all-skill recharge reduction: 5/8/12 seconds; backup: '+backup);
}catch(error){console.error('Recharge migration failed ('+error.name+'); credentials omitted.');process.exitCode=1;}
finally{await mongoose.disconnect();}
