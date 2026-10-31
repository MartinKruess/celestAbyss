import 'dotenv/config';
import fs from 'node:fs/promises';
import assert from 'node:assert/strict';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';
const catalog=JSON.parse(await fs.readFile('data/skills.json','utf8'));
const original=catalog.find(s=>s.nr===175);
assert.equal(original?.skillName_de,'Bis in den Tot');
const updated=structuredClone(original);
Object.assign(updated.attributeExchangeSettings,{currentHealthAdjustmentStatus:'defined',currentHealthPolicy:'preserveAbsoluteClampToMaximum'});
const de='Vita-Abzug senkt entsprechend Max-Leben, P-Abwehr und HP-Regeneration. Aktuelle HP bleiben als absoluter Wert erhalten und werden nur dann auf das neue Max-Leben begrenzt, wenn sie darüber liegen. Beim Buffende steigt das Max-Leben wieder; aktuelle HP werden nicht aufgefüllt. Beispiel: 1000/1000 HP werden bei einem neuen Maximum von 900 zu 900/900 und nach Buffende zu 900/1000. Aus 300/1000 werden dagegen 300/900 und anschließend 300/1000. Der Vita-Anteil ist auf dem lernbaren Maximalrang auf 10 Prozent begrenzt; der tatsächliche Max-HP-Unterschied hängt von der Statberechnung ab.';
const en='Reduced vitality lowers maximum HP, physical defense and HP regeneration. Preserve absolute current HP, clamping only when they exceed the new maximum. Expiry restores maximum HP without healing. For example, 1000/1000 HP becomes 900/900 if the new maximum is 900, then 900/1000 after expiry. By contrast, 300/1000 becomes 300/900 and then 300/1000. The exchanged vitality fraction reaches 10 percent at the learnable maximum; the actual maximum-HP change follows the stat calculation.';
assert(updated.description_de.includes('Vita-Abzug senkt entsprechend Max-Leben, P-Abwehr und HP-Regeneration; Umgang mit aktuellen HP beim Wechsel des Max-Lebens bleibt offen.'));
updated.description_de=updated.description_de.replace('Vita-Abzug senkt entsprechend Max-Leben, P-Abwehr und HP-Regeneration; Umgang mit aktuellen HP beim Wechsel des Max-Lebens bleibt offen.',de);
updated.description_eng=updated.description_eng.replace('Reduced vitality lowers maximum HP, physical defense and HP regeneration; current-HP adjustment when maximum HP changes remains pending.',en);
assert(!updated.description_eng.includes('remains pending'));
await new SkillDataModel(updated).validate();
await fs.mkdir('tmp',{recursive:true});
await fs.writeFile('tmp/until-death-proposed.json',JSON.stringify(updated,null,2)+'\n');
if(!process.argv.includes('--apply')){console.log('Validated absolute-HP clamp policy; no database writes.');process.exit(0);}
try{
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const normalize=r=>{const copy=JSON.parse(JSON.stringify(r));delete copy.__v;return copy;};
 const current=await SkillDataModel.collection.findOne({nr:175});
 assert.deepEqual(normalize(current),original,'Development skill changed since export');
 const backup='data/balancing/history/before-until-death-health-20261031-'+Date.now();
 await fs.mkdir(backup,{recursive:true});
 await fs.writeFile(backup+'/skill.json',JSON.stringify(normalize(current),null,2)+'\n');
 const fields={attributeExchangeSettings:updated.attributeExchangeSettings,description_de:updated.description_de,description_eng:updated.description_eng};
 const result=await SkillDataModel.collection.updateOne({_id:current._id,attributeExchangeSettings:current.attributeExchangeSettings,description_de:current.description_de},{$set:fields});
 assert.equal(result.matchedCount,1,'Concurrent update rejected');
 assert.deepEqual(normalize(await SkillDataModel.collection.findOne({_id:current._id})),updated,'Readback differs');
 console.log('Updated and verified skill 175 only; backup: '+backup);
}catch(error){console.error('Until Death migration failed ('+error.name+'); credentials omitted.');process.exitCode=1;}
finally{await mongoose.disconnect();}
