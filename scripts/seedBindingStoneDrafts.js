// Insert only the four named drafts. Native collection writes intentionally avoid
// inventing economic/stack/rarity values from general Mongoose defaults.
import 'dotenv/config';import fs from 'node:fs/promises';import mongoose from 'mongoose';import assert from 'node:assert/strict';
const forbidden=['price','sell','sellable','tradable','stacksize','rare','rang','weight'];
try{
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');
 const definition=JSON.parse(await fs.readFile('data/binding-stones.json','utf8'));const drafts=definition.items;
 assert.equal(drafts.length,4);assert.equal(new Set(drafts.map(x=>x.bindingStone.key)).size,4);
 for(const draft of drafts){assert.equal(draft.contentStatus,'deferred');assert.equal(draft.type,'BindingStone');for(const field of forbidden)assert.equal(Object.hasOwn(draft,field),false);}
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:'celestabyss_dev',autoIndex:false,autoCreate:false,serverSelectionTimeoutMS:10000});
 const col=mongoose.connection.db.collection('items'),before=await col.find({}).toArray();
 const keys=drafts.map(x=>x.bindingStone.key),names=drafts.map(x=>x.name);
 const existing=before.filter(x=>names.includes(x.name)||keys.includes(x.bindingStone?.key));
 for(const item of existing){const copy={...item};delete copy._id;assert.deepEqual(copy,drafts.find(x=>x.name===item.name),'Existing draft differs');}
 const missing=drafts.filter(x=>!existing.some(y=>y.name===x.name));
 if(!process.argv.includes('--apply'))console.log(JSON.stringify({mode:'dryRun',drafts:4,toInsert:missing.length}));
 else{
  if(missing.length){
   await fs.writeFile('tmp/binding-stone-drafts-recovery.json',JSON.stringify(before,null,2)+'\n',{flag:'wx'});
   const session=await mongoose.startSession();try{await session.withTransaction(async()=>{
    assert.equal(await col.countDocuments({$or:[{name:{$in:missing.map(x=>x.name)}},{'bindingStone.key':{$in:missing.map(x=>x.bindingStone.key)}}]},{session}),0,'Concurrent draft insert');
    const result=await col.insertMany(missing.map(x=>structuredClone(x)),{session,ordered:true});assert.equal(result.insertedCount,missing.length);
   });}finally{await session.endSession();}
  }
  const after=await col.find({}).toArray();assert.equal(after.length,before.length+missing.length);
  for(const item of before)assert.deepEqual(after.find(x=>String(x._id)===String(item._id)),item,'Existing item changed');
  for(const draft of drafts){const item=after.find(x=>x.name===draft.name);assert.ok(item);const copy={...item};delete copy._id;assert.deepEqual(copy,draft);for(const field of forbidden)assert.equal(Object.hasOwn(item,field),false);}
  console.log(JSON.stringify({status:'draftsInsertedAndVerified',newItems:missing.length,drafts:4,totalItems:after.length,economicAndMechanicValuesNotInvented:true,existingItemsUnchanged:true}));
 }
}catch(e){console.error('Binding stone draft seed failed ('+e.name+'); credentials omitted.');process.exitCode=1;}finally{await mongoose.disconnect();}
