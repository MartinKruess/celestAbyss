import 'dotenv/config';
import fs from 'node:fs/promises';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';
const path='data/skills.json';
const catalog=JSON.parse(await fs.readFile(path,'utf8'));
const sets=new Map();
const mark=catalog.find(s=>s.nr===185),collect=catalog.find(s=>s.nr===186);
sets.set(185,{dur:7,targetMarkSettings:{...mark.targetMarkSettings,durationSeconds:7},description_de:mark.description_de.replace('5 Sekunden','7 Sekunden'),description_eng:mark.description_eng.replace('5 seconds','7 seconds')});
sets.set(186,{cd:.25,castTimeSeconds:0,timingModifiers:{...collect.timingModifiers,castTimeIsFixed:true},description_de:'Nur gegen ein mit Seelenschuss markiertes Ziel einsetzbar. Ein sofortiger physischer Sammelschuss aus Charakter-P-Angriff plus Skill-Grundschaden (4 auf Stufe 1, +13 je Stufe bis 121). Jeder erfolgreiche Treffer gibt 1 Sammelpunkt, auch geblockte und kritische Treffer; verfehlte und ausgewichene Angriffe geben keinen. Fester Gesamttakt 0,25 Sekunden ohne zusätzliche Castzeit, unabhängig von Angriffstempo, Cast-Speed und Cooldown-Reduktion. Sieben Sekunden Sammelfenster, maximal 25 Schüsse. Gedrückthalten wiederholt den Schuss; Loslassen beendet die Folge. Rechtzeitig abgefeuerte Pfeile dürfen noch bis 1,5 Sekunden nach Markierungsende treffen. Keine zusätzlichen Manakosten: Seelenschuss bezahlt das bestehende Budget von 20 Anwendungen voraus. Spektralketten wird separat bezahlt.',description_eng:'Requires a target marked by Soulshot. Immediate physical collection shot using character physical attack plus skill base damage (4 at level 1, +13 per rank up to 121). Each successful hit grants one point, including blocks and critical hits; misses and dodges grant none. Fixed total shot interval 0.25 seconds with no additional cast time, unaffected by attack speed, cast speed or cooldown reduction. Seven-second collection window, maximum 25 shots. Hold to repeat and release to stop. Arrows released in time may hit for up to 1.5 seconds after mark expiry. No additional Mana cost: Soulshot prepays the existing budget for 20 applications. Spectral Chains is paid separately.'});
try{
 if(process.env.MONGODB_DB_NAME!=='celestabyss_dev')throw Error('Wrong database');
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const before=await SkillDataModel.collection.find({nr:{$in:[185,186]}}).toArray();
 if(before.length!==2)throw Error('Missing soul definitions');
 await fs.writeFile('tmp/soul-cadence-definitions-before.json',JSON.stringify(before,null,2)+'\n');
 for(const [nr,set]of sets){const old=before.find(s=>s.nr===nr);await new SkillDataModel({...old,...set}).validate();await SkillDataModel.collection.updateOne({nr},{$set:set});const after=await SkillDataModel.collection.findOne({nr});for(const[k,v]of Object.entries(set))if(JSON.stringify(after[k])!==JSON.stringify(v))throw Error('Read-back mismatch');Object.assign(catalog.find(s=>s.nr===nr),set);}
 await fs.writeFile(path,JSON.stringify(catalog,null,2)+'\n');
 console.log('Soul definitions 185/186 updated and verified: 7 seconds, immediate release, fixed .25 recovery.');
}catch(e){console.error('Soul timing update failed ('+e.name+'); credentials omitted.');process.exitCode=1;}finally{await mongoose.disconnect();}
