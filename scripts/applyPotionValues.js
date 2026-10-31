// Applies only three explicitly approved healing or Mana potion values and matching
// descriptions. Never seeds, imports, deletes, or changes any other item field.
import 'dotenv/config';
import fs from 'node:fs/promises';
import mongoose from 'mongoose';
import assert from 'node:assert/strict';
const family=process.argv.includes('--mana')?'mana':'healing';
const stat=family==='mana'?'mana':'health';
const label=family==='mana'?'Mana':'Health',labelDe=family==='mana'?'Mana':'Leben';
const approved=family==='mana'?[
 {name:'Small Mana Potion',mana:20,level:1},
 {name:'Medium Mana Potion',mana:50,level:20},
 {name:'Big Mana Potion',mana:100,level:40},
]:[
 {name:'Small Heal Potion',health:25,level:1},
 {name:'Medium Heal Potion',health:75,level:20},
 {name:'Big Heal Potion',health:250,level:40},
];
try{
 assert.equal(process.env.MONGODB_DB_NAME,'celestabyss_dev');
 await mongoose.connect(process.env.DB_MONGO_URL||process.env.MONGODB_URI,{dbName:'celestabyss_dev',autoIndex:false,autoCreate:false,serverSelectionTimeoutMS:10000});
 const collection=mongoose.connection.db.collection('items');
 const before=await collection.find({}).toArray();
 const changes=approved.map(value=>{
  const matches=before.filter(x=>x.name===value.name);assert.equal(matches.length,1,value.name);
  const item=matches[0];assert.equal(item.category,'consumable');assert.equal(item.type,'Potion');
  assert.equal(item.stacksize,500);assert.equal(item.cd,60);assert.equal(item.sellable,true);assert.equal(item.tradable,true);
  const expected={...item,attributes:{...item.attributes,[stat]:value[stat],level:value.level},
   description:`Restores ${value[stat]} ${label}.`,description_de:`Stellt ${value[stat]} ${labelDe} wieder her.`,description_eng:`Restores ${value[stat]} ${label}.`};
  return {value,item,expected,set:{['attributes.'+stat]:value[stat],'attributes.level':value.level,
   description:expected.description,description_de:expected.description_de,description_eng:expected.description_eng}};
 });
 if(!process.argv.includes('--apply'))console.log(JSON.stringify({mode:'dryRun',family,approved,items:changes.length,onlyFields:['attributes.'+stat,'attributes.level','description','description_de','description_eng']}));
 else{
  await fs.writeFile(`tmp/${family}-potion-database-recovery.json`,JSON.stringify(before,null,2)+'\n',{flag:'wx'});
  const session=await mongoose.startSession();
  try{await session.withTransaction(async()=>{
   for(const row of changes){
    assert.deepEqual(await collection.findOne({_id:row.item._id},{session}),row.item,'Concurrent item edit');
    const result=await collection.updateOne({_id:row.item._id},{$set:row.set},{session});assert.equal(result.matchedCount,1);
   }
  });}finally{await session.endSession();}
  const after=await collection.find({}).toArray();assert.equal(after.length,before.length);
  for(const item of before){const row=changes.find(c=>String(c.item._id)===String(item._id));
   assert.deepEqual(after.find(x=>String(x._id)===String(item._id)),row?row.expected:item,'Unexpected item field changed');}
  await fs.writeFile(`tmp/${family}-potion-applied.json`,JSON.stringify({status:'appliedAndVerified',family,atUtc:new Date().toISOString(),approved,
   otherItemFieldsUnchanged:true,unrelatedItemsUnchanged:before.length-3,mediumAndLargeRuntimeConnection:'not yet implemented',runningSessionsNotRestarted:true},null,2)+'\n');
  console.log(JSON.stringify({status:'appliedAndVerified',approved,unrelatedItemsUnchanged:before.length-3,otherItemFieldsUnchanged:true}));
 }
}catch(e){console.error('Potion update failed ('+e.name+'); credentials omitted.');process.exitCode=1;}
finally{await mongoose.disconnect();}
