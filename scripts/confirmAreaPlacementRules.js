import 'dotenv/config';
import fs from 'node:fs/promises';
import assert from 'node:assert/strict';
import mongoose from 'mongoose';
import {SkillDataModel} from '../models/skillSchema.js';
const ids=[9,31,48,56,62,99,110,112];
try {
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:process.env.MONGODB_DB_NAME,autoIndex:false});
 const rows=await SkillDataModel.collection.find({nr:{$in:ids}}).toArray();assert.equal(rows.length,ids.length);
 const backup='data/balancing/history/before-area-placement-confirmations-'+Date.now();await fs.mkdir(backup,{recursive:true});await fs.writeFile(backup+'/skills.json',JSON.stringify(rows,null,2)+'\n');
 const decisions=[];
 for(const row of rows){
  let fields={}; const area={...row.attackArea};
  if([9,31,48,56,110,112].includes(row.nr))Object.assign(area,{center:'selectedTarget',centerTracking:'selectedTargetStartPosition'});
  if(row.nr===9){Object.assign(area,{shape:'circle',radiusMeters:3,geometryStatus:'defined'});fields.description_de=row.description_de.replace('Startdurchmesser, Auswahl des ersten Ziels und genaue Schadensbasis werden noch geklärt.','Das stationäre Feld entsteht um das anvisierte Zielmonster und hat 6 Meter Durchmesser (3 Meter Radius). Die vorhandene gruppenabhängige Zielzahl und Heilformel bleiben bestehen; Auswahl des ersten Heilungs-Bezugsziels und genaue Schadensbasis bleiben gesondert zu klären.');}
  if(row.nr===31)fields.description_de=row.description_de+' Das Feld entsteht um die Position des anvisierten Gegners und bleibt dort stehen.';
  if(row.nr===48)fields.description_de=row.description_de.replace('Zielauswahl bei mehr Gegnern sowie Mitbewegung des Felds bleiben offen.','Das Feld bleibt am Entstehungsort stehen. Die Auswahl bei mehr Gegnern als dem Ziellimit bleibt offen.');
  if(row.nr===56)fields.description_de=row.description_de.replace('Die genaue Platzierung ist noch offen.','Der Nebel entsteht um die Position des anvisierten Gegners.');
  if(row.nr===62){Object.assign(area,{center:'selectedTarget',centerTracking:'selectedTargetCurrentPosition',trackingSpeedFractionOfStandardMovement:0.9,geometryStatus:'pending'});fields.description_de=row.description_de.replace('Trefferbereich und Verhalten bei Bewegung des Ziels bleiben offen.','Der Zyklon folgt dem anvisierten Ziel mit 90 Prozent der normalen Laufgeschwindigkeit. Größe und Form des Trefferbereichs werden anhand der ursprünglichen Unterlagen geprüft.');}
  if(row.nr===99){fields.attackExecution={...row.attackExecution,blocksVoluntaryMovementDuringEnergyBuild:true,addsCasterMagicalAttack:true};fields.description_de=row.description_de.replace('Freiwillige Bewegung während des Sammelns und Charakter-M-Angriffsbeitrag sind noch offen.','Während des Energieaufbaus ist freiwillige Bewegung gesperrt. Zum Explosionsschaden wird der aktuelle Charakter-M-Angriff addiert.');}
  if(row.nr===110)fields.description_de=row.description_de.replace('Mitbewegung des Feldes und exakter Animations-Trefferzeitpunkt bleiben offen.','Die Fläche bleibt stationär an der ursprünglichen Zielposition. Der exakte Animations-Trefferzeitpunkt wird später abgestimmt.');
  if(row.nr===112)fields.description_de=row.description_de.replace('Platzierung und genaue Proc-Prüfung periodischer Blitzwellen bleiben zu klären.','Die Wolke entsteht über dem anvisierten Gegner und deckt dort das festgelegte Areal ab. Passive Effekte verwenden ihre bestehenden Proc-Regeln.');
  fields.attackArea=area;
  await new SkillDataModel({...row,...fields}).validate();
  const update=await SkillDataModel.collection.updateOne({_id:row._id,description_de:row.description_de},{$set:fields});assert.equal(update.matchedCount,1);
  decisions.push({number:row.nr,fields});
 }
 await fs.writeFile('data/balancing/area-placement-confirmations.json',JSON.stringify({date:'2026-11-01',backup,source:'Explicit user decisions in current chat; preserve existing sizes and target/healing formulas. Initial-target position is the field placement; following is enabled only where explicitly stated.',implementationStatus:'databaseDefinedUnrealPendingBatch',decisions},null,2)+'\n');
 console.log('Saved '+rows.length+' skill definitions; backup '+backup);
}catch(e){console.error(e.name+': '+e.message);process.exitCode=1;}finally{await mongoose.disconnect();}
