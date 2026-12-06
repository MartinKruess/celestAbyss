import mongoose, { Schema } from 'mongoose';

const biomeID = /^[a-z][a-z0-9_]{0,63}$/;
const temperature = { type: Number, validate: Number.isFinite };
const chance = { type: Number, min: 0, max: 100, validate: Number.isInteger };
const weatherSchema = new Schema({
  precipitationChance: { ...chance, required: true },
  winterFogChance: { ...chance, required: true, default: 0 },
  dry: { type: Boolean, required: true, default: false },
  ambientSnow: { type: Boolean, required: true, default: false },
}, { _id: false, strict: 'throw' });

export const BiomeModel = mongoose.model('biome', new Schema({
  _id: { type: String, required: true, match: biomeID },
  name: { type: String, required: true, trim: true, maxlength: 100 },
  baseTemperature: { ...temperature, required: true },
  minimumAirTemperature: temperature,
  minimumSurfaceTemperature: temperature,
  permanentSnow: { type: Boolean, required: true, default: false },
  weatherRegion: { type: String, match: biomeID },
  weather: {
    type: weatherSchema,
    required() { return this.weatherRegion == null; },
  },
}, { versionKey: false, strict: 'throw' }));
