import 'dotenv/config';
import fs from 'node:fs/promises';
import assert from 'node:assert/strict';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';
const catalog=JSON.parse(await fs.readFile('data/skills.json','utf8'));
const originals=[46,69,108].map(n=>catalog.find(s=>s.nr===n));
assert(originals.every(Boolean));
const updates=originals.map(s=>structuredClone(s));
const ice=updates[0],lightning=updates[1],aura=updates[2];
delete ice.conditionalProcBonus;
ice.description_de=ice.description_de.replace(' Ein vorheriger Treffer durch einen Wasserspruch erhöht die Einfrierchance über die Grundchance von 50 Prozent hinaus. Die Höhe dieses Bonus und das Zeitfenster nach dem Wasserspruch werden später festgelegt. Der Wasserspruch ist keine Voraussetzung für Aktivierung oder Einfrieren.','');
ice.description_eng=ice.description_eng.replace(' A previous water-spell hit increases freeze chance above the 50 percent base chance. The bonus amount and qualifying time window will be defined later. A water-spell hit is not required to activate the skill or freeze the target.','');
lightning.description_de=lightning.description_de.replace(' Die alte Beschreibung nennt zusätzlich 15 Prozent mehr Schaden elektrischer Fähigkeiten nach einem vorherigen Wasserspruch auf dem Ziel; genaue Zuordnung und Ausgestaltung dieses alten Zusatzeffekts sind noch zu prüfen.','');
lightning.description_eng=lightning.description_eng.replace(' The old description also mentions 15 percent additional electric skill damage after a previous water spell hit on the target; exact ownership and behavior of this legacy effect remain to be reviewed.','');
Object.assign(aura.sustainedActionSettings,{cancelsOnIncomingDamage:false,incomingDamageCancellationStatus:'defined'});
aura.description_de=aura.description_de.replace('Regeln für andere Aktionen, erlittenen Schaden und Unterbrechungseffekte werden später geprüft.','Eingehende Angriffe und erlittener Schaden brechen das Aurafeld nicht ab. Regeln für andere Aktionen und ausdrückliche Unterbrechungseffekte bleiben zu prüfen.');
aura.description_eng=aura.description_eng.replace('Other actions, incoming damage and interruption effects remain to be reviewed.','Incoming attacks and damage do not cancel the aura. Other actions and explicit interruption effects remain to be reviewed.');
for(const s of updates){assert.notEqual(s.description_de,originals.find(o=>o.nr===s.nr).description_de);await new SkillDataModel(s).validate();}
try{
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const normalize=r=>{const copy=JSON.parse(JSON.stringify(r));delete copy.__v;return copy;};
 const current=await SkillDataModel.collection.find({nr:{$in:[46,69,108]}}).toArray();
 assert.equal(current.length,3);
 for(const s of current)assert.deepEqual(normalize(s),originals.find(o=>o.nr===s.nr));
 const backup='data/balancing/history/before-water-aura-rules-20261031-'+Date.now();
 await fs.mkdir(backup,{recursive:true});await fs.writeFile(backup+'/skills.json',JSON.stringify(current.map(normalize),null,2)+'\n');
 for(const s of updates){
  const previous=current.find(c=>c.nr===s.nr);
  const fields={description_de:s.description_de,description_eng:s.description_eng};
  if(s.nr===108)fields.sustainedActionSettings=s.sustainedActionSettings;
  const changes={$set:fields};if(s.nr===46)changes.$unset={conditionalProcBonus:''};
  const result=await SkillDataModel.collection.updateOne({_id:previous._id,description_de:previous.description_de},changes);
  assert.equal(result.matchedCount,1);
  assert.deepEqual(normalize(await SkillDataModel.collection.findOne({_id:previous._id})),s);
 }
 console.log('Verified water bonus removal and aura damage policy for skills 46, 69, 108; backup: '+backup);
}catch(error){console.error('Water/aura rule migration failed ('+error.name+'); credentials omitted.');process.exitCode=1;}
finally{await mongoose.disconnect();}
