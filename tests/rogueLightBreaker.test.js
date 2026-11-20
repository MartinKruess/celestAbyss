import test from 'node:test';
import assert from 'node:assert/strict';
import catalog from '../data/skills.json' with { type: 'json' };
import { buildProjectileRanks } from '../services/projectileSkills.js';

test('Brecher des Lichts exposes the existing per-hit curves to the Dedicated', () => {
  const skill = catalog.find(value => value.nr === 20);
  const ranks = buildProjectileRanks(skill, 'villian');
  assert.equal(ranks.length, 10);
  assert.equal(skill.attackExecution.hitCount, 2);
  assert.equal(skill.attackExecution.damageValueScope, 'perHit');
  for (let index = 0; index < ranks.length; index++) {
    assert.equal(ranks[index].baseDamage, 234 + 37 * index);
    assert.equal(ranks[index].mana, 164 + 26 * index);
    assert.equal(ranks[index].cooldownSeconds, 52 - index);
    assert.equal(ranks[index].castSeconds, 0);
    assert.equal(ranks[index].delivery, 'direct');
    assert.equal(ranks[index].damageType, 'physical');
    assert.equal(ranks[index].rangeCentimeters, 200);
  }
  assert.equal(skill.effects.find(value => value.key === 'breaker-light-second-crit').criticalCondition,
    'previousHitNotCritical');
});
