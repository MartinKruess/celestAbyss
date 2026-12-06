import { WeatherRegionModel, WeatherSnowModel, weatherKey } from '../models/worldWeatherSchema.js';
import { listBiomes } from './biomeCatalog.js';
import { getWorldClock } from './worldClock.js';
import { advanceSnow, createWeatherSampler, localConditions, MINUTE_MS } from './worldWeatherRules.js';

const REPLAY_MINUTES = 7 * 24 * 60;
const unavailable = () => Object.assign(new Error('WEATHER_STATE_UNAVAILABLE'), { status: 503 });

function requireKey(value) {
  if (typeof value !== 'string' || !weatherKey.test(value)) {
    throw Object.assign(new Error('INVALID_WEATHER_KEY'), { status: 400 });
  }
}

export function createWorldWeather({
  catalog = listBiomes,
  regions = WeatherRegionModel,
  snow = WeatherSnowModel,
  clock = Date.now,
} = {}) {
  async function snowCover(key, biome, precipitationBiome, minute, sample) {
    if (biome.permanentSnow) return { layers: 2, thawing: false };
    for (let attempt = 0; attempt < 5; attempt++) {
      const current = await snow.findById(key).lean();
      if (current?.minute >= minute) return current;
      let updated = current ?? { minute: minute - REPLAY_MINUTES, layers: 0, thawing: false };
      for (let time = Math.max(updated.minute + 1, minute - REPLAY_MINUTES + 1); time <= minute; time++) {
        const frame = sample(time + 0.5);
        updated = advanceSnow(updated, localConditions(frame, biome, precipitationBiome), frame, time);
      }
      if (current) {
        const result = await snow.updateOne({ _id: key, minute: current.minute }, { $set: updated });
        if (result.matchedCount) return updated;
      } else {
        try {
          const result = await snow.updateOne({ _id: key }, { $setOnInsert: updated }, { upsert: true });
          if (result.upsertedCount) return updated;
        } catch (error) {
          if (error.code !== 11000) throw error;
        }
      }
    }
    throw unavailable();
  }

  return async ({ biomeKey, regionKey = biomeKey }) => {
    requireKey(biomeKey);
    requireKey(regionKey);
    const [{ biomes }, region] = await Promise.all([catalog(), regions.findById(regionKey).lean()]);
    const byKey = new Map(biomes.map(biome => [biome.key, biome]));
    const biome = byKey.get(biomeKey);
    const assignment = byKey.get(region?.weatherBiomeKey ?? regionKey);
    const weatherBiome = assignment?.weatherRegion ? byKey.get(assignment.weatherRegion) : assignment;
    if (!biome || !weatherBiome) throw Object.assign(new Error('WEATHER_REGION_OR_BIOME_UNKNOWN'), { status: 404 });
    const precipitationBiome = byKey.get(biome.weatherRegion) ?? biome;
    const now = clock();
    const minute = now / MINUTE_MS;
    const sample = createWeatherSampler(assignment.weatherRegion && !region ? assignment.weatherRegion : regionKey, weatherBiome.weather);
    const frame = sample(minute);
    const cover = await snowCover(`${regionKey}:${biomeKey}`, biome, precipitationBiome, Math.floor(minute), sample);
    return {
      biomeKey, regionKey, biomeName: biome.name, clock: getWorldClock(now), calendar: frame.calendar,
      weather: {
        ...localConditions(frame, biome, precipitationBiome), sky: frame.sky, cloudCover: frame.cloudCover,
        precipitationStrength: frame.precipitationStrength, fogDensity: frame.fogDensity,
        ambientFlurries: biome.weather?.ambientSnow ?? false,
        snowLayers: cover.layers, thawing: cover.thawing,
      },
    };
  };
}

export const getWorldWeather = createWorldWeather();
