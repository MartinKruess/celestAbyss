import 'dotenv/config';
import fs from 'node:fs/promises';
import assert from 'node:assert/strict';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';
const original=JSON.parse(await fs.readFile('data/skills.json','utf8')).find(s=>s.nr===70);
const updated=structuredClone(original);updated.burstUsage.applicationWindowSeconds=1;updated.burstUsage.recheckHealthThresholdEachUse=true;
updated.description_de=original.description_de.replace('Die genaue Länge des Anwendungsfensters und das Verhalten bei Heilung des Ziels über die Lebensschwelle bleiben separat festzulegen.','Das Anwendungsfenster dauert ab dem ersten Stoß 1 Sekunde, einschließlich des Endzeitpunkts. Jeder Stoß prüft die aktuelle Lebensschwelle neu. Oberhalb der Schwelle trifft er normal ohne Finisher-Multiplikator oder Rüstungsignorierung; die verfügbare Folge endet dadurch nicht vorzeitig.');
updated.description_eng=original.description_eng.replace(/The exact application-window (?:length|duration)[^.]*\./,'The application window lasts 1 second from the first strike, including its endpoint. Each strike rechecks current target Health. Above the threshold it hits normally without finisher multiplier or armor ignore; the available sequence does not end early.');
if(!updated.description_eng.includes('1 second from the first strike'))updated.description_eng+=' The application window lasts 1 second from the first strike, including its endpoint. Recheck current target Health on each strike; above the threshold hit normally without finisher multiplier or armor ignore, without ending the available sequence early.';
await new SkillDataModel(updated).validate();
try{
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const current=await SkillDataModel.collection.findOne({nr:70});assert.equal(current.description_de,original.description_de);
 const backup='data/balancing/history/before-kunai-window-'+Date.now();await fs.mkdir(backup,{recursive:true});await fs.writeFile(backup+'/skill.json',JSON.stringify(current,null,2)+'\n');
 const fields={burstUsage:updated.burstUsage,description_de:updated.description_de,description_eng:updated.description_eng};const result=await SkillDataModel.collection.updateOne({_id:current._id,description_de:current.description_de},{$set:fields});assert.equal(result.matchedCount,1);
 const checked=await SkillDataModel.collection.findOne({_id:current._id});assert.equal(checked.burstUsage.applicationWindowSeconds,1);assert.equal(checked.burstUsage.recheckHealthThresholdEachUse,true);
 const path='data/balancing/kunai-cooldown-decision.json',note=JSON.parse(await fs.readFile(path,'utf8'));Object.assign(note,{applicationWindowSeconds:1,recheckHealthThresholdEachUse:true,aboveThresholdPolicy:'normalHitWithoutFinisherBonusOrArmorIgnoreSequenceContinues',note:'Confirmed 2026-10-31: 1 second from first strike including endpoint; 0.5 seconds between strikes permits a third strike at exactly 1 second. Recheck target current Health on each strike.',status:'windowAndHealthRecheckConfirmedAndStored',runtime:'Execution is part of the special-mechanics integration; see its native test and installation manifests.'});await fs.writeFile(path,JSON.stringify(note,null,2)+'\n');
 console.log('Kunai window and per-strike health check saved and read back; backup: '+backup);
}catch(e){console.error('Kunai update failed ('+e.name+'); credentials omitted.');process.exitCode=1;}finally{await mongoose.disconnect();}
