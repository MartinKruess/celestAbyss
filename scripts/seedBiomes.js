import 'dotenv/config';
import { readFile } from 'node:fs/promises';
import mongoose from 'mongoose';
import { BiomeModel } from '../models/biomeSchema.js';
import { listBiomes, validateBiomeCatalog } from '../services/biomeCatalog.js';

try {
  const mode = process.argv[2];
  if (!['--check', '--apply'].includes(mode)) throw new Error('Invalid mode');
  const records = JSON.parse(await readFile(new URL('../data/biomes.json', import.meta.url), 'utf8'));
  const defaults = validateBiomeCatalog(records);
  console.log(`Validated ${defaults.length} biome definitions.`);
  if (mode === '--apply') {
    const dbName = process.env.MONGODB_DB_NAME;
    if (dbName !== 'celestabyss_dev') throw new Error('Requires development DB');
    await mongoose.connect(process.env.DB_MONGO_URL || process.env.MONGODB_URI, { dbName, serverSelectionTimeoutMS: 10000 });
    const result = await BiomeModel.bulkWrite(defaults.map(biome => ({ updateOne: {
      filter: { _id: biome.id }, update: { $setOnInsert: biome.toObject() }, upsert: true,
    } })), { ordered: true });
    const { biomes } = await listBiomes();
    const keys = new Set(biomes.map(biome => biome.key));
    if (defaults.some(biome => !keys.has(biome.id))) throw new Error('Biome verification failed');
    console.log(`Inserted ${result.upsertedCount}. Verified ${biomes.length} biome definitions in ${dbName}.`);
  }
} catch (error) {
  console.error(`Biome import failed (${error.name}); no credentials printed.`);
  process.exitCode = 1;
} finally {
  await mongoose.disconnect();
}
