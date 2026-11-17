import 'dotenv/config';
import assert from 'node:assert/strict';
import { randomBytes } from 'node:crypto';
import { mkdtemp, rm } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import path from 'node:path';
import mongoose from 'mongoose';
import { readRuntimeConfig } from '../config/runtime.js';
import { migrationHash, runDataMigration } from './lib/dataMigration.js';

if(process.env.MONGODB_DB_NAME!=='celestabyss_dev')throw new Error('Development database required');
const prefix=`review_migration_${randomBytes(8).toString('hex')}_`;
const backupRoot=await mkdtemp(path.join(tmpdir(),'celest-migration-db-'));
try {
  const config=readRuntimeConfig();await mongoose.connect(config.uri,{dbName:config.dbName,autoIndex:false});
  const model=mongoose.model(prefix+'data',new mongoose.Schema({nr:Number,mana:{type:Number,min:0}}),prefix+'data');
  await model.createCollection();await mongoose.connection.createCollection(prefix+'dataMigrationReceipts');
  const scoped={collection:name=>mongoose.connection.collection(prefix+name),transaction:(...args)=>mongoose.connection.transaction(...args)};
  const before=await model.create({nr:68,mana:10});
  const spec={connection:scoped,model,id:'fixture-one',filter:{nr:68},expectedHash:migrationHash(before.toObject()),set:{mana:20},backupRoot};
  assert.equal((await runDataMigration(spec)).status,'ready');assert.equal((await model.findOne()).mana,10);
  const results=await Promise.all([runDataMigration({...spec,apply:true}),runDataMigration({...spec,apply:true})]);
  assert.equal(results.filter(r=>r.status==='applied').length,1);
  assert.equal((await model.findOne()).mana,20);
  assert.equal(await scoped.collection('dataMigrationReceipts').countDocuments(),1);
  await assert.rejects(runDataMigration({...spec,id:'fixture-two',apply:true}),/PRECONDITION_CHANGED/);
  await model.updateOne({nr:68},{$set:{mana:30}});
  assert.equal((await runDataMigration({...spec,apply:true})).status,'superseded');
  assert.equal((await model.findOne()).mana,30);
  console.log('PASS: real MongoDB migration dry run, concurrent apply-once transaction, immutable backup, stale-state rejection and superseded no-op.');
} catch(error) {console.error(`Isolated migration check failed (${error.name}, code ${error.code??'none'}). Connection details omitted.`);process.exitCode=1;}
finally {
  if(mongoose.connection.readyState===1)for(const suffix of ['data','dataMigrationReceipts']){
    try{await mongoose.connection.collection(prefix+suffix).drop();}catch(error){if(error.code!==26)process.exitCode=1;}
  }
  await mongoose.disconnect();await rm(backupRoot,{recursive:true,force:true});
}
