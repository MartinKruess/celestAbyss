import { characterError } from './characterPolicy.js';

// Absolute UTC seconds allow cooldowns (including delayed starts) to elapse offline.
export function normalizeSkillCooldowns(value) {
  if (!Array.isArray(value) || value.length > 512) throw characterError('INVALID_SKILL_COOLDOWNS', 400);
  const seen = new Set();
  return value.map(c => {
    if (!c || Object.keys(c).sort().join(',') !== 'duration,number,startsAtUtc,untilUtc'
      || !Number.isSafeInteger(c.number) || c.number < 1 || c.number > 2147483647 || seen.has(c.number)
      || ![c.duration,c.startsAtUtc,c.untilUtc].every(Number.isFinite)
      || c.duration < 0 || c.duration > 86400 || c.startsAtUtc < 0 || c.untilUtc > 4102444800
      || c.untilUtc < c.startsAtUtc || Math.abs(c.untilUtc-c.startsAtUtc-c.duration) > .01)
      throw characterError('INVALID_SKILL_COOLDOWNS', 400);
    seen.add(c.number);
    return { number:c.number, duration:c.duration, startsAtUtc:c.startsAtUtc, untilUtc:c.untilUtc };
  });
}
