import 'dotenv/config';
import assert from 'node:assert/strict';
import { randomBytes } from 'node:crypto';
import mongoose from 'mongoose';
import { readRuntimeConfig } from '../config/runtime.js';
import { CharDataModel } from '../models/characterSchema.js';
import { PlayTicketModel } from '../models/playTicketSchema.js';
import { PlayAdmissionModel } from '../models/playAdmissionSchema.js';
import { createPlayService } from '../services/play.js';
import '../models/inventorySchema.js'; // Register populate target; fixture reference arrays stay empty.

// Real transactions, exclusively in newly created development fixture collections.
if (process.env.MONGODB_DB_NAME !== 'celestabyss_dev') throw new Error('Development database required');
const prefix = `review_admission_${randomBytes(8).toString('hex')}_`, fixtures = [];
let stage = 'connect';
function fixture(source, suffix) {
  const name = prefix + suffix, model = mongoose.model(name, source.schema.clone(), name);
  fixtures.push(model); return model;
}
try {
  const config = readRuntimeConfig();
  await mongoose.connect(config.uri, { dbName: config.dbName, autoIndex: false, serverSelectionTimeoutMS: 10000 });
  const characters = fixture(CharDataModel, 'characters'), tickets = fixture(PlayTicketModel, 'tickets');
  const admissions = fixture(PlayAdmissionModel, 'admissions');
  await Promise.all(fixtures.map(model => model.createIndexes()));
  const accountID = String(new mongoose.Types.ObjectId()), sessionID = 'fixture-session';
  const identity = { serverID: 'fixture', instanceID: 'fixture-instance' };
  let rejectCatalog = false;
  const service = createPlayService({ characters, tickets, admissions,
    configuration: () => ({ serverID: identity.serverID, address: '127.0.0.1:7777' }),
    users: { findById: () => ({ select: async () => ({ _id: accountID }) }) },
    sessions: { active: async () => true }, runtime: { admit: async () => {} },
    loadStats: async () => { if (rejectCatalog) throw new Error('fixture catalog failure'); return {}; },
    loadSkills: async () => [],
  });
  const fresh = async () => {
    const characterID = String(new mongoose.Types.ObjectId());
    await characters.collection.insertOne({ _id: new mongoose.Types.ObjectId(characterID), accountID,
      charName: characterID, class: 'Hunter', race: 'Human', level: 1, position: '0,0,0', skills: [], inventory: [] });
    return { characterID, ticket: (await service.issue({ accountID, sessionID, characterID })).ticket };
  };
  const current = characterID => characters.findById(characterID).select('+activePlay').lean();
  stage = 'transaction rollback retains ticket';
  const rollback = await fresh(); rejectCatalog = true;
  await assert.rejects(service.admit({ ...identity, ticket: rollback.ticket }), error => {
    if (error.message !== 'fixture catalog failure') console.error(`Unexpected fixture error: ${error.name}, code ${error.code ?? 'none'}, at ${error.stack?.split('\n')[1]}`);
    return error.message === 'fixture catalog failure';
  });
  assert.equal((await current(rollback.characterID)).activePlay, undefined);
  rejectCatalog = false;
  await service.admit({ ...identity, ticket: rollback.ticket });
  await service.abortAdmission({ ...identity, ticket: rollback.ticket });
  stage = 'concurrent admission and cancellation';
  for (let i = 0; i < 20; ++i) {
    const { characterID, ticket } = await fresh();
    const operations = [() => service.admit({ ...identity, ticket }), () => service.abortAdmission({ ...identity, ticket })];
    if (i % 2) operations.reverse();
    const results = await Promise.allSettled(operations.map(run => run()));
    // Cancellation must be retryable even if MongoDB reports a simultaneous upsert collision.
    await service.abortAdmission({ ...identity, ticket });
    assert.notEqual((await current(characterID)).activePlay?.closed, false);
    for (const result of results) if (result.status === 'rejected') {
      assert.ok(result.reason.message === 'ADMISSION_CANCELLED' || result.reason.code === 11000);
    }
    const replacement = await service.issue({ accountID, sessionID, characterID });
    await service.admit({ ...identity, ticket: replacement.ticket });
    await service.abortAdmission({ ...identity, ticket });
    assert.equal((await current(characterID)).activePlay.closed, false);
    await characters.updateOne({ _id: characterID }, { $set: { 'activePlay.sequence': 1 } });
    await service.abortAdmission({ ...identity, ticket: replacement.ticket });
    assert.equal((await current(characterID)).activePlay.closed, false);
  }
  console.log('PASS: real MongoDB rollback retains admission ticket; 20 concurrent admission/cancellation races recover; old cancellations preserve replacement and progressed leases.');
} catch (error) {
  console.error(`Admission database check failed at ${stage} (${error.name}, code ${error.code ?? 'none'}). Credentials and contents omitted.`);
  process.exitCode = 1;
} finally {
  for (const model of fixtures) {
    if (!model.collection.collectionName.startsWith(prefix)) throw new Error('Fixture cleanup target mismatch');
    try { await model.collection.drop(); } catch (error) { if (error.code !== 26) { process.exitCode = 1; console.error('Fixture cleanup failed.'); } }
  }
  await mongoose.disconnect();
}
