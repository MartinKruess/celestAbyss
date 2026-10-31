import 'dotenv/config';
import fs from 'node:fs/promises';
import mongoose from 'mongoose';
import assert from 'node:assert/strict';
import {SkillDataModel} from '../models/skillSchema.js';
import {buildHealingRanks} from '../services/healingSkills.js';
try {
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const before=await SkillDataModel.findOne({nr:124}).lean();assert.equal(before.maxSkillLv,20);
 const after=structuredClone(before);after._id=before._id;
 const duration=l=>l>=20?15:l>=15?12:l>=10?9:l>=5?6:3;
 const curve=()=>({type:'table',values:Array.from({length:20},(_,i)=>duration(i+1))});
 after.durationScaling=curve();after.dur=3;
 const e=after.effects.find(e=>e.key==='recovery-periodic-heal');assert.ok(e);
 e.intervalSeconds=3;e.firstTickAfterSeconds=3;e.durationSeconds=3;e.durationScaling=curve();
 for(const r of after.levelProgression.rules)if(r.path.at(-1)==='durationScaling')r.rule={kind:'thresholds',base:3,changes:[{level:5,value:6},{level:10,value:9},{level:15,value:12},{level:20,value:15}]};
 const ranks=buildHealingRanks(after,'healer');
 const costs=ranks.map(r=>r.mana);after.mana=costs[0];
 after.resourceCosts.find(c=>c.resource==='mana').scaling={type:'table',base:costs[0],values:costs};
 after.description_de=`Heilt zunächst den Anwender über Zeit; gezielte Verbündetenheilung folgt mit dem Gruppensystem. 20 lernbare Stufen. Heilwert je Tick = Stufe × (Stufe + 10), von 11 auf Stufe 1 bis 600 auf Stufe 20. Ein Tick alle 3 Sekunden, erster Tick nach 3 Sekunden, kein Sofort-Tick. Dauer: 3 Sekunden auf Stufe 1–4, 6 auf Stufe 5–9, 9 auf Stufe 10–14, 12 auf Stufe 15–19 und 15 auf Stufe 20. Auf Stufe 20 fünfmal 600 HP, insgesamt 3000 HP. Mana-Kosten nach der bestehenden 35-Prozent-Regel aus der Gesamtheilung: ${costs.join(', ')} auf Stufe 1–20. Castzeit 0,2 Sekunden. Cooldown 41 Sekunden minus 1 je weiterer Stufe, auf Stufe 20 22 Sekunden. Auch bei vollem Leben anwendbar; spätere Ticks heilen später fehlendes Leben. Keine kritische Heilung, keine zusätzliche Skalierung mit Charakterangriff.`;
 after.description_eng='Heal over time, initially on the caster; allied targeting follows with the group system. Twenty learnable ranks. Healing per tick = rank * (rank + 10), from 11 to 600 HP. One tick every 3 seconds, first after 3 seconds, no immediate tick. Duration is 3 seconds at ranks 1–4, 6 at 5–9, 9 at 10–14, 12 at 15–19 and 15 at rank 20. Rank 20 heals five times for 600 HP (3000 total), costing 1050 Mana under the existing 35 percent pricing rule. Cast time 0.2 seconds; cooldown 41 minus one per additional rank, reaching 22 seconds. Usable at full health; later ticks can restore health lost afterwards. Healing cannot critically hit and has no additional character attack scaling.';
 const verify=s=>{const rs=buildHealingRanks(s,'healer');assert.deepEqual(rs.at(-1).pulses.map(p=>p.delay),[3,6,9,12,15]);assert.equal(rs.at(-1).mana,1050);for(let i=0;i<20;i++){assert.equal(rs[i].pulses.length,duration(i+1)/3);assert.equal(rs[i].pulses[0].flat,(i+1)*(i+11));assert.equal(rs[i].castSeconds,.2);assert.equal(rs[i].cooldownSeconds,41-i);}};
 await new SkillDataModel(after).validate();verify(after);
 const backup=`tmp/recovery-before-${Date.now()}.json`;await fs.writeFile(backup,JSON.stringify(before,null,2));
 const fields=['durationScaling','dur','effects','levelProgression','resourceCosts','mana','description_de','description_eng'];
 const result=await SkillDataModel.collection.updateOne({_id:before._id,effects:before.effects,levelProgression:before.levelProgression},{$set:Object.fromEntries(fields.map(k=>[k,after[k]]))});assert.equal(result.matchedCount,1);
 verify(await SkillDataModel.findOne({nr:124}).lean());console.log('Recovery verified across 20 ranks: up to 15 seconds, three-second ticks, 3000 HP / 1050 Mana maximum. Backup: '+backup);
}catch(e){console.error('Recovery update failed ('+e.name+'); credentials omitted.');process.exitCode=1;}finally{await mongoose.disconnect();}
