import test from 'node:test';
import assert from 'node:assert/strict';
import { mkdtemp, rm, readdir } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import path from 'node:path';
import { runDataMigration, migrationHash } from '../scripts/lib/dataMigration.js';

test('migration check is read-only; apply is guarded, backed up and repeatable without replay',async()=>{
  const backupRoot=await mkdtemp(path.join(tmpdir(),'celest-migration-'));
  let document={_id:'fixture',nr:68,mana:10},receipt;
  class Model { constructor(value){this.value=value;} async validate(){assert.ok(this.value.mana>=0);} }
  Model.collection={collectionName:'fixture',find:()=>({limit:()=>({toArray:async()=>[structuredClone(document)]})}),
    findOne:async()=>structuredClone(document),updateOne:async(filter,update)=>{Object.assign(document,update.$set);return {matchedCount:1};}};
  const connection={collection:()=>({findOne:async()=>receipt,insertOne:async value=>{receipt=value;}}),
    transaction:async work=>{const before=structuredClone(document),previous=receipt;try{return await work({});}catch(error){document=before;receipt=previous;throw error;}}};
  const args={connection,model:Model,id:'fixture-mana',filter:{nr:68},set:{mana:20},backupRoot};
  try {
    const check=await runDataMigration(args);assert.equal(check.status,'needs-reviewed-hash');assert.equal(document.mana,10);
    await assert.rejects(runDataMigration({...args,apply:true}),/EXPECTED_HASH_REQUIRED/);
    const reviewed={...args,expectedHash:check.currentHash};
    assert.equal((await runDataMigration(reviewed)).status,'ready');assert.deepEqual(await readdir(backupRoot),[]);
    await assert.rejects(runDataMigration({...reviewed,expectedHash:'wrong',apply:true}),/PRECONDITION_CHANGED/);
    assert.equal((await runDataMigration({...reviewed,apply:true})).status,'applied');assert.equal(document.mana,20);
    assert.equal((await runDataMigration({...reviewed,apply:true})).status,'already-applied');assert.equal((await readdir(backupRoot)).length,1);
    await assert.rejects(runDataMigration({...reviewed,set:{mana:30},apply:true}),/ID_REUSED/);
    document.mana=40;
    assert.equal((await runDataMigration({...reviewed,apply:true})).status,'superseded');assert.equal(document.mana,40);
    assert.equal(migrationHash({a:1,b:2}),migrationHash({b:2,a:1}));
  } finally {await rm(backupRoot,{recursive:true,force:true});}
});
