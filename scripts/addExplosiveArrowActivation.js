import 'dotenv/config';
import fs from 'node:fs/promises';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';
try {
 if(process.env.MONGODB_DB_NAME!=='celestabyss_dev')throw Error('Unexpected database');
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false,serverSelectionTimeoutMS:10000});
 const before=await SkillDataModel.collection.findOne({nr:47});if(!before)throw Error('Missing skill');
 const values=[251,282,314,345,377,408,440,471,503,534];
 const progression=structuredClone(before.levelProgression);
 for(const entry of progression.rules)if(entry.path.join('.')==='resourceCosts.0.scaling'){
  entry.rule={kind:'legacyTable',values,beyond:'requiresDefinition'};entry.source='preservedCostsAfterActivationArrowFix';
 }
 const set={attackExecution:{...before.attackExecution,hitCount:1,preserveExistingManaCosts:true},levelProgression:progression,
 description_de:'Schießt zunächst einen Pfeil auf das Ziel, der einmalig physischen Skill-Grundschaden verursacht: 334 auf Stufe 1, +42 je weiterer Stufe, bis 712 auf Stufe 10, zuzüglich aktuellem P-Angriff. Danach verursachen die nächsten drei normalen Pfeilangriffe jeweils 2 Sekunden nach einem erfolgreichen Treffer zusätzlichen physischen Explosionsschaden mit demselben Skill-Grundschaden und P-Angriff. Der erste Skill-Pfeil verbraucht keine dieser drei Ladungen und löst selbst keine zusätzliche verzögerte Explosion aus. Kein Flächenradius definiert: Der Zusatzschaden trifft das getroffene Ziel. Cooldown sinkt gleichmäßig von 36 auf 30 Sekunden. Zusätzliche Castzeit 0 Sekunden. Vorläufige Ausführungs-/Fluganimation 1,5 Sekunden. Mana-Kosten bleiben bei 251/282/314/345/377/408/440/471/503/534; die Ergänzung des ersten Schadenspfeils erhöht die bisherigen Kosten nicht.',
 description_eng:'Fires one initial arrow dealing physical skill base damage of 334 at level 1, +42 per additional level, reaching 712 at level 10, plus current physical attack. The next three basic arrows each deal additional physical explosion damage two seconds after a successful impact, using the same skill base damage and physical attack. The initial arrow consumes none of these three charges and causes no extra delayed explosion itself. No area radius is defined; explosion damage affects the struck target. Cooldown decreases evenly from 36 to 30 seconds. Additional cast time is zero. Provisional execution/travel animation is 1.5 seconds. Existing Mana costs remain 251/282/314/345/377/408/440/471/503/534; adding the initial arrow does not increase costs.'};
 await new SkillDataModel({...before,...set}).validate();
 if(!process.argv.includes('--apply')){console.log('Validated Explosive Arrow activation-hit correction; existing Mana retained. Use --apply to persist.');}
 else{
  const backup='data/balancing/explosive-arrow-before-activation-fix.json';await fs.writeFile(backup,JSON.stringify(before,null,2)+'\n',{flag:'wx'}).catch(e=>{if(e.code!=='EEXIST')throw e;});
  await SkillDataModel.collection.updateOne({nr:47,_id:before._id},{$set:set});
  const after=await SkillDataModel.collection.findOne({nr:47});for(const [k,v]of Object.entries(set))if(JSON.stringify(after[k])!==JSON.stringify(v))throw Error('Read-back mismatch');
  console.log('Explosive Arrow initial damage projectile saved and verified; three follow-up explosions and Mana preserved.');
 }
}catch(e){console.error('Explosive Arrow correction failed ('+e.name+'); credentials omitted.');process.exitCode=1;}finally{await mongoose.disconnect();}
