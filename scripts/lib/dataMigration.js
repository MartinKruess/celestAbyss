import { createHash } from 'node:crypto';
import { mkdir, writeFile, readFile } from 'node:fs/promises';
import path from 'node:path';
import mongoose from 'mongoose';
const { EJSON } = mongoose.mongo.BSON;

function ordered(value) {
  if (Array.isArray(value)) return value.map(ordered);
  if (value && typeof value === 'object') return Object.fromEntries(Object.keys(value).sort().map(k => [k, ordered(value[k])]));
  return value;
}
export const migrationHash = value => createHash('sha256').update(JSON.stringify(ordered(EJSON.serialize(value)))).digest('hex');

// One reviewed document change per migration; MongoDB commits data and receipt together.
export async function runDataMigration({ connection, model, id, filter, expectedHash, set, backupRoot, apply=false }) {
  if (!/^[a-z0-9][a-z0-9-]{2,95}$/.test(id) || !filter || !set || !Object.keys(set).length
    || Object.keys(set).some(k => k.startsWith('$') || k === '_id' || k.includes('.')))
    throw new Error('INVALID_MIGRATION');
  const collection = model.collection;
  const specHash = migrationHash({ collection:collection.collectionName, id, filter, expectedHash, set });
  const ledger = connection.collection('dataMigrationReceipts');
  const inspect = async session => {
    const matches = await collection.find(filter,{session}).limit(2).toArray();
    if (matches.length !== 1) throw new Error('MIGRATION_REQUIRES_ONE_DOCUMENT');
    const before = matches[0], currentHash = migrationHash(before), receipt = await ledger.findOne({_id:id},{session});
    if (receipt) {
      if (receipt.specHash !== specHash) throw new Error('MIGRATION_ID_REUSED');
      return {status:currentHash===receipt.afterHash?'already-applied':'superseded',currentHash};
    }
    if (!expectedHash) return {status:'needs-reviewed-hash',currentHash};
    if (expectedHash !== currentHash) throw new Error('MIGRATION_PRECONDITION_CHANGED');
    const after = {...before,...set};
    await new model(after).validate();
    return {status:'ready',currentHash,before,after};
  };
  const checked = await inspect();
  if (!apply || checked.status !== 'ready') {
    if (apply && checked.status === 'needs-reviewed-hash') throw new Error('MIGRATION_EXPECTED_HASH_REQUIRED');
    return {status:checked.status,currentHash:checked.currentHash};
  }
  await mkdir(backupRoot,{recursive:true});
  const backup = path.resolve(backupRoot,`${id}-${checked.currentHash}.json`);
  // Never replace the first backup, even after a failed transaction and retry.
  try { await writeFile(backup,EJSON.stringify(checked.before,null,2)+'\n',{flag:'wx'}); }
  catch(error) {
    if(error.code!=='EEXIST')throw error;
    if(migrationHash(EJSON.parse(await readFile(backup,'utf8')))!==checked.currentHash)throw new Error('MIGRATION_BACKUP_MISMATCH');
  }
  return connection.transaction(async session => {
    const current = await inspect(session);
    if (current.status !== 'ready') return {status:current.status,currentHash:current.currentHash};
    const result = await collection.updateOne({_id:current.before._id},{$set:set},{session});
    if (result.matchedCount !== 1) throw new Error('MIGRATION_WRITE_MISSING');
    const readback = await collection.findOne({_id:current.before._id},{session});
    if (migrationHash(readback) !== migrationHash(current.after)) throw new Error('MIGRATION_READBACK_MISMATCH');
    await ledger.insertOne({_id:id,specHash,beforeHash:current.currentHash,afterHash:migrationHash(readback),appliedAt:new Date(),backup},{session});
    return {status:'applied',currentHash:migrationHash(readback),backup};
  },{readConcern:{level:'snapshot'},writeConcern:{w:'majority',j:true}});
}
