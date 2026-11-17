import 'dotenv/config';
import fs from 'node:fs/promises';import assert from 'node:assert/strict';import mongoose from 'mongoose';import {SkillDataModel} from '../models/skillSchema.js';
try{
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const old=await SkillDataModel.collection.findOne({nr:14});assert.ok(old);
 const backup='data/balancing/history/before-original-roll-'+Date.now();await fs.mkdir(backup,{recursive:true});await fs.writeFile(backup+'/14.json',JSON.stringify(old,null,2));
 // Display measurements only: execution obtains duration and trajectory from the original asset.
 const set={movement:{type:'directionalRoll',distanceMeters:4.28268346},dur:142/60,
 description_de:'Unveränderte Stand-To-Roll-Vorlage in originalem Tempo und mit ihrer eigenen Bewegungsbahn (rund 2,37 Sekunden und 4,28 Meter). WASD bestimmt beim Auslösen die kamerarelative Richtung. Ohne Eingabe gilt Bewegung, sonst Blickrichtung. Die Messwerte sind keine zusätzliche Strecken- oder Zeitbegrenzung. Bestehende Ausdauerkosten und Cooldowns bleiben erhalten; keine zusätzliche Unverwundbarkeit.',
 description_eng:'Original Stand To Roll at authored speed and trajectory (approximately 2.37 seconds and 4.28 meters). Held camera-relative WASD selects direction, otherwise movement or facing. These measurements are not additional limits. Existing stamina cost and cooldown remain; no added invulnerability.'};
 await new SkillDataModel({...old,...set}).validate();const r=await SkillDataModel.collection.updateOne({_id:old._id,description_de:old.description_de},{$set:set});assert.equal(r.matchedCount,1);
 const after=await SkillDataModel.collection.findOne({_id:old._id});for(const[k,v]of Object.entries(set))assert.deepEqual(after[k],v);console.log('Original roll display metadata saved; backup: '+backup);
}catch(e){console.error('Roll metadata update failed: '+e.name);process.exitCode=1;}finally{await mongoose.disconnect();}
