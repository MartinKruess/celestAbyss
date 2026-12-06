import mongoose, { Schema } from 'mongoose';

export const weatherKey = /^[a-z][a-z0-9_]{0,63}$/;
const key = { type: String, required: true, match: weatherKey };

// Regions carry weather system IDs. Their coverage and boundaries live in Unreal.
export const WeatherRegionModel = mongoose.model('weatherRegion', new Schema({
  _id: key,
  weatherBiomeKey: key,
}, { versionKey: false }));

export const WeatherSnowModel = mongoose.model('weatherSnow', new Schema({
  _id: { type: String, required: true },
  minute: { type: Number, required: true },
  layers: { type: Number, min: 0, max: 2, required: true },
  thawing: { type: Boolean, required: true },
  lastMeltCycle: Number,
  lastSnowShower: Number,
}, { versionKey: false }));
