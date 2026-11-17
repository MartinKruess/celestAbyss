import 'dotenv/config';
import fs from 'node:fs/promises';
import assert from 'node:assert/strict';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';
import {resolveSkillAtLevel} from '../services/skillLevel.js';

// Narrow development-catalog migration. Character progress is never touched.
const catalog=JSON.parse(await fs.readFile('data/skills.json','utf8'));
const original=catalog.find(s=>s.nr===184);
assert.equal(original?.skillName_de,'Hinterhältiger Pfeil');
assert.equal(original.maxSkillLv,10);
const updated=structuredClone(original),effect=updated.effects.find(e=>e.type==='damageReplay');
assert(effect);
Object.assign(effect,{value:.6,valueAtMaxLevel:.75,durationSeconds:5,durationAtMaxLevelSeconds:15,hitChance:.5,hitChanceAtMaxLevel:.6,progressionStatus:'defined',
 valueScaling:{type:'linear',base:.6,perLevel:.15/9},durationScaling:{type:'linear',base:5,perLevel:10/9},hitChanceScaling:{type:'linear',base:.5,perLevel:.1/9}});
updated.dur=5;
updated.durationScaling={type:'linear',base:5,perLevel:10/9};
for(const [path,base,perLevel] of [
 [['effects','0','valueScaling'],.6,.15/9],
 [['effects','0','durationScaling'],5,10/9],
 [['effects','0','hitChanceScaling'],.5,.1/9],
 [['durationScaling'],5,10/9],
]){
 const entry={path,rule:{kind:'linear',base,perLevel},source:'Confirmed 2026-10-31: linear interpolation between exact rank-one and rank-ten endpoints'};
 const index=updated.levelProgression.rules.findIndex(r=>r.path.join('.')===path.join('.'));
 if(index<0)updated.levelProgression.rules.push(entry);else updated.levelProgression.rules[index]=entry;
}
updated.description_de='Der Pfeil verursacht bei erfolgreichem Treffer physischen Schaden. Erst danach wird einmal geprüft, ob die Schadensmarkierung ausgelöst wird: 50 Prozent Chance auf Stufe 1, gleichmäßig steigend bis 60 Prozent auf Stufe 10. Verfehlt der Pfeil oder wird er geblockt beziehungsweise ausgewichen, entsteht keine Markierung. Bei erfolgreicher Auslösung sammelt die Markierung den tatsächlichen Lebensschaden, den du selbst diesem Ziel anschließend mit Skills und Auto-Attacks zufügst. Das Sammelfenster steigt gleichmäßig von 5 Sekunden auf Stufe 1 auf 15 Sekunden auf Stufe 10. Bei Ablauf werden einmalig 60 Prozent des gesammelten Schadens auf Stufe 1 bis 75 Prozent auf Stufe 10 als Energiewelle erneut verursacht, ohne zweiten Treffer- oder Auslösewurf und ohne erneute Schadensminderung. Wiederholungsschaden wird nicht erneut gesammelt; Tod des Anwenders oder Ziels beendet die Markierung. Der anfängliche Pfeil verursacht 37 physischen Grundschaden, plus 3 je weiterer Stufe, bis zu 64 auf Stufe 10. Mana-Kosten 9 auf Stufe 1, plus 1 je weiterer Stufe, maximal 18. Castzeit 0 Sekunden. Cooldown vorerst unverändert: 120 Sekunden auf Stufe 1, minus 2 je weiterer Stufe, bis 102 Sekunden auf Stufe 10. Zwischenstufen von Auslösechance, Sammelfenster und Wiederholungsanteil werden gleichmäßig interpoliert. Beispiel: 20000 gesammelter Lebensschaden ergeben auf Stufe 10 einmalig 15000 Wiederholungsschaden.';
updated.description_eng='A successful arrow hit deals physical damage, then rolls once to apply a damage mark: 50 percent proc chance at rank 1, rising linearly to 60 percent at rank 10. A missed, dodged or blocked arrow cannot apply the mark. The mark collects subsequent actual health damage dealt by the caster to this target, including skills and basic attacks, for 5 seconds at rank 1 to 15 seconds at rank 10. On expiry, an energy wave repeats 60 percent of the collected damage at rank 1 to 75 percent at rank 10, without another hit or proc roll and without applying mitigation again. Replay damage is excluded from collection. Caster or target death cancels the mark. Initial physical base damage is 37 plus 3 per additional rank, reaching 64. Mana cost is 9 plus 1 per additional rank, reaching 18. Cast time is zero. Cooldown remains provisionally 120 seconds minus 2 per additional rank, reaching 102. Proc chance, collection duration and replay fraction interpolate linearly between exact endpoints. At rank 10, 20000 collected health damage produces 15000 replay damage.';
await new SkillDataModel(updated).validate();
for(let rank=1;rank<=10;rank++){
 const s=resolveSkillAtLevel(updated,rank),e=s.effects[0];
 assert(Math.abs(e.hitChance-(.5+(rank-1)*.1/9))<1e-10);
 assert(Math.abs(e.durationSeconds-(5+(rank-1)*10/9))<1e-10);
 assert(Math.abs(e.value-(.6+(rank-1)*.15/9))<1e-10);
}
await fs.mkdir('tmp',{recursive:true});
await fs.writeFile('tmp/sneaky-arrow-proposed.json',JSON.stringify(updated,null,2)+'\n');
if(!process.argv.includes('--apply')){console.log('Validated proposed ranks 1–10; use --apply to update the development catalog.');process.exit(0);}
try{
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const current=await SkillDataModel.collection.findOne({nr:184});
 const normalize=r=>{const copy=JSON.parse(JSON.stringify(r));delete copy.__v;return copy;};
 assert.deepEqual(normalize(current),original,'Development skill changed since export');
 const backup='data/balancing/history/before-sneaky-arrow-20261031-'+Date.now();
 await fs.mkdir(backup,{recursive:true});
 await fs.writeFile(backup+'/skill.json',JSON.stringify(normalize(current),null,2)+'\n');
 const fields=Object.fromEntries(['effects','dur','durationScaling','levelProgression','description_de','description_eng'].map(k=>[k,updated[k]]));
 const result=await SkillDataModel.collection.updateOne({_id:current._id,effects:current.effects,description_de:current.description_de},{$set:fields});
 assert.equal(result.matchedCount,1,'Concurrent update rejected');
 assert.deepEqual(normalize(await SkillDataModel.collection.findOne({_id:current._id})),updated,'Readback differs');
 console.log('Updated and verified skill 184 only; backup: '+backup);
}catch(error){console.error('Sneaky Arrow migration failed ('+error.name+'); credentials omitted.');process.exitCode=1;}
finally{await mongoose.disconnect();}
