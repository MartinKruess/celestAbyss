import { createHash } from 'node:crypto';
import { getWorldClock, TIME_ZONE } from './worldClock.js';

export const MINUTE_MS = 60_000;
const DAY_MS = 24 * 60 * MINUTE_MS;
const WINDOW = 30;
const BLEND = 5;
const SNOW_THRESHOLD = 2;
const dateFormat = new Intl.DateTimeFormat('en-GB', {
  timeZone: TIME_ZONE, calendar: 'gregory', numberingSystem: 'latn', year: 'numeric', month: '2-digit', day: '2-digit',
});
const skyNames = ['clear', 'partly_cloudy', 'overcast'];

export function weatherCalendar(timestamp) {
  const { year, month, day } = Object.fromEntries(dateFormat.formatToParts(timestamp)
    .filter(part => part.type !== 'literal').map(part => [part.type, Number(part.value)]));
  const civilDate = Date.UTC(year, month - 1, day);
  const seasonYear = month < 3 ? year - 1 : year;
  const starts = [Date.UTC(seasonYear, 2, 1), Date.UTC(seasonYear, 3, 15), Date.UTC(seasonYear, 9, 15),
    Date.UTC(seasonYear, 11, 1), Date.UTC(seasonYear + 1, 2, 1)];
  const index = starts.findIndex((start, i) => civilDate >= start && civilDate < starts[i + 1]);
  const dayIndex = (civilDate - starts[index]) / DAY_MS;
  const daysInSeason = (starts[index + 1] - starts[index]) / DAY_MS;
  const season = ['spring', 'summer', 'autumn', 'winter'][index];
  const progress = dayIndex / (daysInSeason - 1);
  const offset = [19 * (2 * progress - 1), 19, 19 * (1 - 2 * progress), -19][index];
  return { date: new Date(civilDate).toISOString().slice(0, 10), season, dayIndex, daysInSeason, offset };
}

function plan(region, start, profile) {
  const calendar = weatherCalendar(start * MINUTE_MS);
  const draws = createHash('sha256').update(`celest-weather-v1:${region}:${start}`).digest();
  const roll = index => draws.readUInt16BE(index * 2) / 65536;
  const clear = { spring: 0.4, summer: 0.4, autumn: 0.3, winter: 0.35 }[calendar.season];
  const cloud = roll(0) < clear ? 0 : roll(0) < clear + 0.35 ? 0.5 : 1;
  const chance = cloud === 0 ? 0 : Math.min(100, profile.precipitationChance +
    (cloud === 0.5 ? (profile.dry ? 2 : 5) : (profile.dry ? 8 : 20)));
  const fogChance = cloud === 1 && calendar.season === 'winter' ? Math.min(100 - chance, profile.winterFogChance) : 0;
  let event;
  if (roll(1) * 100 < chance) {
    const [min, max] = cloud === 0.5 ? [4, 12] : [10, 30];
    const duration = min + Math.floor(roll(2) * (max - min + 1));
    const begins = start + Math.floor(roll(3) * WINDOW);
    event = { type: 'shower', begins, ends: begins + duration };
  } else if (roll(1) * 100 < chance + fogChance) {
    const begins = start + Math.floor(roll(3) * WINDOW);
    event = { type: 'fog', begins, ends: begins + 20 + Math.floor(roll(2) * 26) };
  }
  return { calendar, cloud, event };
}

export function createWeatherSampler(region, profile) {
  const windows = new Map();
  const at = start => {
    if (!windows.has(start)) windows.set(start, plan(region, start, profile));
    return windows.get(start);
  };
  const showerAt = start => {
    const event = at(start).event;
    if (event?.type !== 'shower') return null;
    const prior = at(start - WINDOW).event;
    return prior?.type === 'shower' && prior.ends > event.begins ? null : event;
  };
  return minute => {
    const start = Math.floor(minute / WINDOW) * WINDOW;
    const elapsed = minute - start;
    const current = at(start);
    const previous = at(start - WINDOW);
    const next = at(start + WINDOW);
    const before = (previous.cloud + current.cloud) / 2;
    const after = (current.cloud + next.cloud) / 2;
    const forecastCover = elapsed < BLEND ? before + (current.cloud - before) * elapsed / BLEND
      : elapsed > WINDOW - BLEND ? current.cloud + (after - current.cloud) * (elapsed - WINDOW + BLEND) / BLEND
        : current.cloud;
    const active = event => event && minute >= event.begins && minute < event.ends;
    const strength = event => Math.min(1, (minute - event.begins) / BLEND, (event.ends - minute) / BLEND);
    const shower = [showerAt(start - WINDOW), showerAt(start)].find(active);
    const rainStrength = shower ? strength(shower) : 0;
    const cloudCover = Math.max(forecastCover, rainStrength * 0.5);
    const skyIndex = Math.max(shower ? 1 : 0, Math.round(cloudCover * 2));
    // Events can outlast the forecast window. A shower takes precedence over fog.
    const fog = shower ? 0 : Math.max(0, ...[at(start - 2 * WINDOW).event, previous.event, current.event]
      .filter(event => active(event) && event.type === 'fog').map(strength));
    return { calendar: current.calendar, sky: skyNames[skyIndex], cloudCover, skyTemperature: skyIndex - 1,
      shower, precipitationStrength: rainStrength * Math.max(cloudCover, 0.35), fogDensity: fog };
  };
}

export function localConditions(frame, biome, precipitationBiome = biome) {
  const temperature = profile => Math.max(profile.minimumAirTemperature ?? -Infinity,
    profile.baseTemperature + frame.calendar.offset + frame.skyTemperature);
  const airTemperature = temperature(biome);
  const surfaceTemperature = Math.max(airTemperature, biome.minimumSurfaceTemperature ?? -Infinity);
  const precipitationTemperature = precipitationBiome === biome ? airTemperature : temperature(precipitationBiome);
  const precipitation = !frame.shower ? 'none' : precipitationTemperature < SNOW_THRESHOLD ? 'snow' : 'rain';
  return { airTemperature, surfaceTemperature, precipitation };
}

export function advanceSnow(state, conditions, frame, minute, getClock = getWorldClock) {
  let { layers, thawing, lastMeltCycle, lastSnowShower } = state;
  if (conditions.precipitation === 'snow' && conditions.surfaceTemperature < SNOW_THRESHOLD
      && frame.shower.begins !== lastSnowShower) {
    layers = Math.min(2, layers + 1);
    thawing = false;
    lastSnowShower = frame.shower.begins;
  } else if (layers > 0 && conditions.surfaceTemperature >= SNOW_THRESHOLD) {
    const cycle = getClock(minute * MINUTE_MS).cycleStartedAtUnixMs;
    if (cycle !== lastMeltCycle) {
      layers -= 1;
      thawing = layers > 0;
      lastMeltCycle = cycle;
    }
  }
  return { layers, thawing, lastMeltCycle, lastSnowShower, minute };
}
