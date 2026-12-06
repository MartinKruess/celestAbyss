import { BiomeModel } from '../models/biomeSchema.js';

export function validateBiomeCatalog(records) {
  const biomes = new Map();
  for (const record of records) {
    const biome = new BiomeModel(record);
    const error = biome.validateSync();
    if (error) throw error;
    if (biomes.has(biome.id)) throw new Error(`Duplicate biome: ${biome.id}`);
    biomes.set(biome.id, biome);
  }
  for (const biome of biomes.values()) {
    if (biome.weatherRegion && (biome.weather != null || !biomes.get(biome.weatherRegion)?.weather
      || biomes.get(biome.weatherRegion).weatherRegion)) {
      throw new Error(`Invalid weather region for biome: ${biome.id}`);
    }
  }
  return [...biomes.values()];
}

export async function listBiomes(model = BiomeModel) {
  const records = await model.find().sort({ _id: 1 }).lean();
  if (!records.length) throw Object.assign(new Error('BIOME_CATALOG_UNAVAILABLE'), { status: 503 });
  const biomes = validateBiomeCatalog(records).map(biome => {
    const { _id: key, ...definition } = biome.toObject();
    return { key, ...definition };
  });
  return { biomes };
}
