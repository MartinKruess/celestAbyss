import assert from 'node:assert/strict';
import { once } from 'node:events';
import test from 'node:test';
import express from 'express';
import { createPlayRouters } from '../routes/playRoutes.js';
import { getWorldClock } from '../services/worldClock.js';

const clock = timestamp => getWorldClock(Date.parse(timestamp));

test('Berlin midnight, 08:00 and 16:00 start the three game days', () => {
  const day = '2026-12-06T';
  for (const [hour, expectedCycle] of [['00', 1], ['08', 2], ['16', 3]]) {
    const start = Date.parse(`${day}${hour}:00:00+01:00`);
    const previous = getWorldClock(start - 1);
    const next = getWorldClock(start);
    assert.equal(next.cycle, expectedCycle);
    assert.equal(next.cycleStartedAtUnixMs, start);
    assert.equal(next.gameTimeSeconds, 0);
    assert.equal(previous.cycleEndsAtUnixMs, start);
    assert.equal(previous.gameTimeSeconds, 86399);
  }
});

test('on a regular day the daylight interval lasts six real hours', () => {
  const cases = [
    ['00:59:59', false], ['01:00:00', true], ['04:00:00', true], ['06:59:59', true], ['07:00:00', false],
    ['09:00:00', true], ['15:00:00', false], ['17:00:00', true], ['23:00:00', false],
  ];
  for (const [time, daylight] of cases) assert.equal(clock(`2026-12-06T${time}+01:00`).isDaylight, daylight, time);
  assert.equal(clock('2026-12-06T04:00:00+01:00').gameTimeSeconds, 12 * 60 * 60);
});

test('summer-time changes keep Berlin midnight and 08:00 as continuous anchors', () => {
  for (const [date, before, after, duration, offset] of [
    ['2027-03-28', '01:59:59+01:00', '03:00:00+02:00', 7, '+02:00'],
    ['2027-10-31', '02:59:59+02:00', '02:00:00+01:00', 9, '+01:00'],
  ]) {
    const previous = clock(`${date}T${before}`);
    const current = clock(`${date}T${after}`);
    assert.equal(current.cycleEndsAtUnixMs - current.cycleStartedAtUnixMs, duration * 3600000);
    assert.equal(current.cycleEndsAtUnixMs, Date.parse(`${date}T08:00:00${offset}`));
    assert.ok(current.gameTimeSeconds - previous.gameTimeSeconds <= 4);
    assert.ok(current.gameTimeSeconds > previous.gameTimeSeconds);
    assert.equal(clock(`${date}T08:00:00${offset}`).gameTimeSeconds, 0);
  }
});

test('the dedicated endpoint returns a fresh server clock', async t => {
  const app = express();
  const { dedicated } = createPlayRouters({
    serverAuth(req, res, next) {
      if (req.get('authorization') !== 'dedicated-test') return res.sendStatus(401);
      req.dedicated = { serverID: 'test-world' };
      next();
    },
    runtime: { assertCurrent: async () => {} },
  });
  app.use('/dedicated', dedicated);
  const listener = app.listen(0, '127.0.0.1');
  t.after(() => listener.close());
  await once(listener, 'listening');
  const url = `http://127.0.0.1:${listener.address().port}/dedicated/world/clock`;
  assert.equal((await fetch(url)).status, 401);
  const start = Date.now();
  const response = await fetch(url, { headers: { authorization: 'dedicated-test' } });
  assert.equal(response.status, 200);
  assert.equal(response.headers.get('cache-control'), 'no-store');
  const state = await response.json();
  assert.ok(state.serverTimeUnixMs >= start && state.serverTimeUnixMs <= Date.now());
  assert.deepEqual(state, getWorldClock(state.serverTimeUnixMs));
});
