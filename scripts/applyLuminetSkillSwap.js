import 'dotenv/config';
import { readFile } from 'node:fs/promises';
import mongoose from 'mongoose';
import { readRuntimeConfig } from '../config/runtime.js';
import { CharDataModel } from '../models/characterSchema.js';
import { SkillDataModel } from '../models/skillSchema.js';
import { classDefinitionNames } from '../services/classIdentity.js';
import { skillPointCostRanks } from '../services/skillPointCosts.js';
import { migrationHash, runDataMigration } from './lib/dataMigration.js';

const apply = process.argv[2] === '--apply';
const names = ['luminet-retire-ether-rain', 'luminet-learn-skybreaker', 'luminet-cap-energy-strike-five'];

try {
  if (process.argv.length !== 3 || !['--check', '--apply'].includes(process.argv[2])) throw new Error('USAGE_CHECK_OR_APPLY');
  if (process.env.MONGODB_DB_NAME !== 'celestabyss_dev') throw new Error('DEVELOPMENT_DATABASE_REQUIRED');
  const config = readRuntimeConfig();
  await mongoose.connect(config.uri, {dbName: config.dbName, autoIndex: false});
  const active = {'activePlay.closed': false, 'activePlay.expiresAt': {$gt: new Date()}};
  if (apply && await CharDataModel.exists(active)) throw new Error('ACTIVE_DEVELOPMENT_PLAY_SESSIONS');

  const shared = {connection: mongoose.connection, backupRoot: 'data/migration-backups'};
  const changes = await Promise.all(names.map(async id => ({...shared, model: SkillDataModel,
    ...JSON.parse(await readFile(new URL(`../data/migrations/${id}.json`, import.meta.url), 'utf8'))})));
  const oldRain = await SkillDataModel.findOne({nr: 9}).lean();
  const energy = await SkillDataModel.findOne({nr: 36}).lean();
  const rainCosts = skillPointCostRanks(oldRain, 'luminet');
  const energyCosts = skillPointCostRanks(energy, 'luminet');
  const legacy = await CharDataModel.collection.find({class: {$in: classDefinitionNames.luminet}, $or: [
    {'learnedSkills.number': 9}, {learnedSkills: {$elemMatch: {number: 36, level: {$gt: 5}}}},
  ]}).toArray();

  const ranksPaid = (costs, first, last) => {
    if (last > costs.length) throw new Error('UNKNOWN_LUMINET_RANK_COST');
    return costs.slice(first, last).reduce((sum, cost) => sum + cost, 0);
  };
  const refunds = legacy.map(character => {
    const rainRank = character.learnedSkills.find(row => row.number === 9)?.level ?? 0;
    const energyRank = character.learnedSkills.find(row => row.number === 36)?.level ?? 0;
    const refund = ranksPaid(rainCosts, 0, rainRank) + ranksPaid(energyCosts, 5, energyRank);
    const set = {
      learnedSkills: character.learnedSkills.filter(row => row.number !== 9).map(row =>
        row.number === 36 && row.level > 5 ? {...row, level: 5} : row),
      toolbarSkills: (character.toolbarSkills ?? []).filter(row => row.number !== 9),
      skillCooldowns: (character.skillCooldowns ?? []).filter(row => row.number !== 9),
      skillpoints: character.skillpoints + refund,
    };
    return {refund, migration: {...shared, model: CharDataModel, id: `luminet-skill-swap-${character._id}`,
      filter: {_id: character._id, ...(apply ? {$nor: [active]} : {})}, expectedHash: migrationHash(character), set}};
  });

  const jobs = [...refunds.map(row => row.migration), ...changes];
  for (const job of jobs) await runDataMigration(job);
  if (apply) {
    for (const job of jobs) await runDataMigration({...job, apply: true});
  }
  console.log(JSON.stringify({status: apply ? 'applied' : 'checked', characters: refunds.length,
    refundedSkillPoints: refunds.reduce((sum, row) => sum + row.refund, 0), skillDefinitions: changes.length}));
} catch (error) {
  const expected = /^(MIGRATION_|INVALID_MIGRATION|ACTIVE_DEVELOPMENT_|DEVELOPMENT_|UNKNOWN_LUMINET_|USAGE_)/.test(error.message);
  console.error(expected ? error.message : 'Luminet migration failed; connection details omitted.');
  process.exitCode = 1;
} finally {
  await mongoose.disconnect();
}
