import assert from 'node:assert/strict';
import { once } from 'node:events';
import { readFileSync } from 'node:fs';
import test from 'node:test';
import express from 'express';
import { createPlayRouters } from '../routes/playRoutes.js';
import { validateBiomeCatalog } from '../services/biomeCatalog.js';
import { createWorldWeather } from '../services/worldWeather.js';
import { advanceSnow, createWeatherSampler, localConditions, MINUTE_MS, weatherCalendar } from '../services/worldWeatherRules.js';

const biomes = validateBiomeCatalog(JSON.parse(readFileSync(new URL('../data/biomes.json', import.meta.url))))
  .map(model => {
    const { _id: key, ...definition } = model.toObject();
    return { key, ...definition };
  });
const biome = key => biomes.find(record => record.key === key);
const winter = Date.parse('2026-12-01T00:00:00+01:00');

test('calendar uses Berlin dates and completes the spring temperature ramp on April 14', () => {
  assert.equal(weatherCalendar(winter - 1).season, 'autumn');
  assert.equal(weatherCalendar(winter).season, 'winter');
  assert.equal(weatherCalendar(Date.parse('2028-02-29T12:00:00+01:00')).daysInSeason, 91);
  assert.equal(weatherCalendar(Date.parse('2028-03-01T12:00:00+01:00')).offset, -19);
  assert.equal(weatherCalendar(Date.parse('2028-04-14T12:00:00+02:00')).offset, 19);
  assert.equal(weatherCalendar(Date.parse('2028-04-15T12:00:00+02:00')).season, 'summer');
});

test('showers can continue across a weather window while cloud coverage stays continuous', () => {
  const sampler = createWeatherSampler('test_front', { precipitationChance: 100, winterFogChance: 0 });
  let carriesOver = false;
  for (let offset = 30; offset < 24 * 60; offset += 30) {
    const boundary = winter / MINUTE_MS + offset;
    const before = sampler(boundary - 0.0001);
    const after = sampler(boundary + 0.0001);
    assert.ok(Math.abs(before.cloudCover - after.cloudCover) < 0.001);
    if (before.shower && after.shower?.begins === before.shower.begins) carriesOver = true;
  }
  assert.ok(carriesOver);
});

test('at +2 °C precipitation is rain and the volcanic crater can show snow without accumulation', () => {
  const frame = { calendar: weatherCalendar(winter), skyTemperature: 1, shower: { begins: 1 } };
  assert.deepEqual(localConditions(frame, biome('desert')), {
    airTemperature: 2, surfaceTemperature: 2, precipitation: 'rain',
  });
  const crater = localConditions({ ...frame, skyTemperature: 0 }, biome('volcanic_crater'), biome('volcanic_foothill'));
  assert.equal(crater.precipitation, 'snow');
  assert.equal(advanceSnow({ layers: 0, thawing: false }, crater, frame, 1).layers, 0);
});

test('snow accumulates once per shower and only melts one layer per game day', () => {
  const snow = { precipitation: 'snow', surfaceTemperature: 0 };
  const thaw = { precipitation: 'rain', surfaceTemperature: 2 };
  const advance = (state, conditions, begins, minute) => advanceSnow(state, conditions,
    { shower: { begins } }, minute, () => ({ cycleStartedAtUnixMs: minute < 480 ? 0 : 480 * MINUTE_MS }));
  let state = advance({ layers: 0, thawing: false }, snow, 10, 10);
  for (const [conditions, begins, minute, layers, thawing] of [
    [snow, 10, 11, 1, false],
    [snow, 20, 20, 2, false],
    [thaw, 20, 30, 1, true],
    [snow, 40, 40, 2, false],
    [thaw, 40, 50, 2, false],
    [thaw, 40, 480, 1, true],
  ]) {
    state = advance(state, conditions, begins, minute);
    assert.deepEqual([state.layers, state.thawing], [layers, thawing]);
  }
});

test('a shared weather region serves different biome temperatures and keeps local snow state', async () => {
  const records = new Map();
  const read = (map, id) => ({ lean: async () => map.get(id) });
  const dependencies = {
    catalog: async () => ({ biomes }),
    regions: { findById: id => read(new Map([['test_front', { weatherBiomeKey: 'forest' }]]), id) },
    snow: {
      findById: id => read(records, id),
      updateOne: async (target, write) => {
        records.set(target._id, write.$set ?? write.$setOnInsert);
        return { matchedCount: 1, upsertedCount: 1 };
      },
    },
    clock: () => winter,
  };
  const getWeather = createWorldWeather(dependencies);
  const options = { regionKey: 'test_front', biomeKey: 'forest' };
  const forest = await getWeather(options);
  const desert = await getWeather({ ...options, biomeKey: 'desert' });
  assert.equal(forest.weather.cloudCover, desert.weather.cloudCover);
  assert.equal(desert.weather.airTemperature - forest.weather.airTemperature, 10);
  assert.equal(records.size, 2);
  assert.deepEqual(await createWorldWeather(dependencies)(options), forest);
});

test('only the current Dedicated instance can fetch fresh weather', async t => {
  const app = express();
  const { dedicated } = createPlayRouters({
    serverAuth(req, res, next) {
      if (req.get('authorization') !== 'dedicated-test') return res.sendStatus(401);
      req.dedicated = { serverID: 'test-world' };
      next();
    },
    runtime: { assertCurrent: async ({ instanceID }) => {
      if (instanceID !== 'current') throw Object.assign(new Error('SERVER_NOT_READY'), { status: 503 });
    } },
    worldWeather: async params => params,
  });
  app.use('/dedicated', dedicated);
  const listener = app.listen(0, '127.0.0.1');
  t.after(() => listener.close());
  await once(listener, 'listening');
  const url = `http://127.0.0.1:${listener.address().port}/dedicated/world/weather?biome=desert&region=forest`;
  assert.equal((await fetch(url)).status, 401);
  const headers = { authorization: 'dedicated-test' };
  assert.equal((await fetch(url, { headers })).status, 503);
  const response = await fetch(url, { headers: { ...headers, 'x-celest-instance': 'current' } });
  assert.equal(response.status, 200);
  assert.equal(response.headers.get('cache-control'), 'no-store');
  assert.deepEqual(await response.json(), { biomeKey: 'desert', regionKey: 'forest' });
});
