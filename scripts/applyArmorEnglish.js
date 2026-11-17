// Translation-only update. No defaults, prices, statistics, names in German,
// trade permissions, provisional statuses or unrelated items may change.
import 'dotenv/config';
import fs from 'node:fs/promises';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import mongoose from 'mongoose';
import {armorEnglishFields} from '../services/armorLocalization.js';
const read=async p=>JSON.parse(await fs.readFile(p,'utf8'));
const save=async(p,v)=>fs.writeFile(p,JSON.stringify(v,null,2)+'\n');
const hash=v=>createHash('sha256').update(JSON.stringify(v)).digest('hex');
const paths=['data/balancing/armor-parts.json','data/balancing/armor-database-manifest.json'];
try {
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');
 const armor=await read(paths[0]),manifest=await read(paths[1]);
 const parts=[...armor.parts,...armor.cloaks];assert.equal(parts.length,442);
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:'celestabyss_dev',autoIndex:false,autoCreate:false,serverSelectionTimeoutMS:10000});
 const collection=mongoose.connection.db.collection('items');
 const before=await collection.find({}).toArray();
 const relevant=before.filter(x=>x.category==='armor');assert.equal(relevant.length,442);
 const planned=parts.map(part=>{
  const item=relevant.find(x=>x.armorDefinitionId===part.id);assert.ok(item,part.id);
  assert.equal(item.name_de,part.name,part.id);
  assert.equal(item.description_de,part.description_de??`Rüstungsteil für ${part.className}, Rang ${part.rank}.`,part.id);
  const english=armorEnglishFields(part),set={};
  for(const [key,value]of Object.entries(english)){
   assert.ok(value.trim().length>0);
   assert.ok(!item[key]||item[key]===value,`Existing English text differs: ${part.id} ${key}`);
   if(item[key]!==value)set[key]=value;
  }
  return {part,item,english,set};
 });
 const changes=planned.filter(x=>Object.keys(x.set).length);
 if(!process.argv.includes('--apply')){
  console.log(JSON.stringify({mode:'dryRun',armorItems:planned.length,itemsToUpdate:changes.length,fieldsToAdd:changes.reduce((n,x)=>n+Object.keys(x.set).length,0),noGameplayChanges:true}));
 }else{
  if(changes.length){
   // Keep one recovery snapshot outside data; never generate timestamped history copies.
   const backup='tmp/armor-english-recovery.json';
   const files=Object.fromEntries(await Promise.all(paths.map(async p=>[p,await fs.readFile(p,'utf8')])));
   await fs.writeFile(backup,JSON.stringify({databaseItems:before,files},null,2)+'\n',{flag:'wx'});
   const session=await mongoose.startSession();
   try{await session.withTransaction(async()=>{
    for(const row of changes){
     assert.deepEqual(await collection.findOne({_id:row.item._id},{session}),row.item,'Concurrent item edit');
     const result=await collection.updateOne({_id:row.item._id},{$set:row.set},{session});assert.equal(result.matchedCount,1);
    }
   });}finally{await session.endSession();}
  }
  const after=await collection.find({}).toArray();assert.equal(after.length,before.length);
  for(const item of before){
   const plannedItem=planned.find(x=>String(x.item._id)===String(item._id));
   assert.deepEqual(after.find(x=>String(x._id)===String(item._id)),plannedItem?{...item,...plannedItem.english}:item,'Translation update changed unrelated fields');
  }
  // Generated source gains only the same two fields; numeric/status blocks stay intact.
  for(const row of planned)Object.assign(row.part,row.english);
  await save(paths[0],armor);
  manifest.definitionHash=hash({parts:armor.parts,cloaks:armor.cloaks,sets:armor.armorSets});
  await save(paths[1],manifest);
  await save('data/localization/armor-english-application.json',{
   status:'appliedAndReadBackVerified',appliedAtUtc:new Date().toISOString(),database:'celestabyss_dev',items:442,
   fields:['name_eng','description_eng'],dictionary:'data/localization/armor-english.json',
   definitionHash:manifest.definitionHash,recovery:'tmp/armor-english-recovery.json',
   pricesAndTradeFlagsUnchanged:true,statisticsAndDraftStatusesUnchanged:true,
   unrelatedItemsVerifiedUnchanged:before.length-relevant.length,
   historicalLocalizationFixture:'data/localization/items.json remains the original 208-item localization fixture; current complete review reads Mongo directly.'});
  console.log(JSON.stringify({status:'appliedAndReadBackVerified',items:442,fieldsAdded:changes.reduce((n,x)=>n+Object.keys(x.set).length,0),allOtherFieldsUnchanged:true,unrelatedItemsUnchanged:before.length-relevant.length}));
 }
}catch(e){console.error('Armor English update failed ('+e.name+'); '+(e.code==='EEXIST'?'Recovery snapshot already exists; inspect before retrying.':'Inspect the guarded plan; credentials omitted.'));process.exitCode=1;}
finally{await mongoose.disconnect();}
