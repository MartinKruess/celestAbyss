// Apply only approved image references, preserving all other raw catalog fields.
import 'dotenv/config';
import fs from 'node:fs/promises';
import {createHash} from 'node:crypto';
import assert from 'node:assert/strict';
import mongoose from 'mongoose';
import {itemImageFields} from '../services/itemImages.js';

try{
  assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');
  const manifest=JSON.parse(await fs.readFile('data/item-images.json','utf8'));
  const assignments=manifest.assignments.filter(entry=>!entry.runtimeKey);
  assert.ok(assignments.length>=13);
  assert.equal(new Set(manifest.assignments.map(x=>x.itemName)).size,manifest.assignments.length);
  for(const asset of manifest.assets){
    assert.equal(createHash('sha256').update(await fs.readFile(asset.source)).digest('hex'),asset.sha256);
  }
  for(const entry of manifest.assignments){
    const asset=manifest.assets.find(a=>a.source===entry.source);assert.ok(asset);
    if(entry.region){const r=entry.region;assert.ok(r.x>=0&&r.y>=0&&r.width>0&&r.height>0&&r.x+r.width<=asset.width&&r.y+r.height<=asset.height);}
  }
  await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:'celestabyss_dev',autoIndex:false,autoCreate:false,serverSelectionTimeoutMS:10000});
  const col=mongoose.connection.db.collection('items'),before=await col.find({}).toArray();
  for(const entry of assignments)assert.equal(before.filter(i=>i.name===entry.itemName).length,1,'Missing or duplicate approved item: '+entry.itemName);
  if(process.argv.includes('--apply')){
    await fs.mkdir('tmp',{recursive:true});
    await fs.writeFile('tmp/item-images-before-'+Date.now()+'.json',JSON.stringify(before,null,2)+'\n',{flag:'wx'});
    const session=await mongoose.startSession();
    try{await session.withTransaction(async()=>{
      for(const entry of assignments){
        const previous=before.find(i=>i.name===entry.itemName);
        assert.deepEqual(await col.findOne({_id:previous._id},{session}),previous,'Concurrent item edit');
        assert.equal((await col.updateOne({_id:previous._id},{$set:itemImageFields(entry.itemName)},{session})).matchedCount,1);
      }
    });}finally{await session.endSession();}
    const after=await col.find({}).toArray();assert.equal(after.length,before.length);
    for(const previous of before){
      const expected={...previous,...itemImageFields(previous.name)};
      assert.deepEqual(after.find(i=>String(i._id)===String(previous._id)),expected,'Unexpected catalog change');
    }
    console.log(JSON.stringify({status:'appliedAndVerified',assigned:assignments.length,originals:manifest.assets.length,items:after.length,otherFieldsUnchanged:true}));
  }else console.log(JSON.stringify({status:'validated',assigned:assignments.length,originals:manifest.assets.length}));
}catch(e){console.error('Item image assignment failed ('+e.name+'); credentials omitted.');process.exitCode=1;}
finally{await mongoose.disconnect();}
