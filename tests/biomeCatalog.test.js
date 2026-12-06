import assert from 'node:assert/strict';
import { once } from 'node:events';
import { readFile } from 'node:fs/promises';
import test from 'node:test';
import express from 'express';
import { createPlayRouters } from '../routes/playRoutes.js';
import { listBiomes, validateBiomeCatalog } from '../services/biomeCatalog.js';

const defaults = JSON.parse(await readFile(new URL('../data/biomes.json', import.meta.url), 'utf8'));

test('biome catalogue validates all preview biomes and their weather sources', () => {
  const biomes = validateBiomeCatalog(defaults);
  assert.equal(biomes.length, 17);
  assert.equal(biomes.find(biome => biome.id === 'deep_desert').minimumAirTemperature, 2);
  assert.equal(biomes.find(biome => biome.id === 'volcanic_crater').weatherRegion, 'volcanic_foothill');
  assert.throws(() => validateBiomeCatalog([defaults[0], defaults[0]]), /Duplicate biome/);
  assert.throws(() => validateBiomeCatalog([{ ...defaults[0], weather: { precipitationChance: 101 } }]));
  assert.throws(() => validateBiomeCatalog(defaults.filter(biome => biome._id !== 'volcanic_foothill')), /Invalid weather region/);
});

test('reads edited and newly created biomes from the database query', async () => {
  const records = [
    { ...defaults[0], baseTemperature: 11 },
    { ...defaults[0], _id: 'wet_meadow', name: 'Feuchtwiese' },
  ];
  const model = { find: () => ({ sort: () => ({ lean: async () => records }) }) };
  const { biomes } = await listBiomes(model);
  assert.equal(biomes[0].baseTemperature, 11);
  assert.equal(biomes[1].key, 'wet_meadow');
  assert.ok(!('_id' in biomes[1]));
  records.length = 0;
  await assert.rejects(listBiomes(model), { status: 503 });
});

test('only an authenticated current dedicated instance can read the catalogue', async t => {
  const app = express();
  const { dedicated } = createPlayRouters({
    serverAuth(req, res, next) {
      if (req.get('authorization') !== 'test-dedicated') return res.sendStatus(401);
      req.dedicated = { serverID: 'test-world' };
      next();
    },
    runtime: { async assertCurrent({ instanceID }) {
      if (instanceID !== 'current') throw Object.assign(new Error('STALE_INSTANCE'), { status: 409 });
    } },
    biomeCatalog: async () => ({ biomes: [{ key: 'forest' }] }),
  });
  app.use('/dedicated', dedicated);
  const server = app.listen(0, '127.0.0.1');
  t.after(() => server.close());
  await once(server, 'listening');
  const url = `http://127.0.0.1:${server.address().port}/dedicated/world/biomes`;
  assert.equal((await fetch(url)).status, 401);
  const headers = { authorization: 'test-dedicated', 'x-celest-instance': 'stale' };
  assert.equal((await fetch(url, { headers })).status, 409);
  headers['x-celest-instance'] = 'current';
  const response = await fetch(url, { headers });
  assert.equal(response.status, 200);
  assert.deepEqual(await response.json(), { biomes: [{ key: 'forest' }] });
});
