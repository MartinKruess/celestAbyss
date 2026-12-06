export const TIME_ZONE = 'Europe/Berlin';
const CYCLES_PER_DATE = 3;
const HOURS_PER_CYCLE = 24 / CYCLES_PER_DATE;
const SECONDS_PER_GAME_DAY = 24 * 60 * 60;
const DAYLIGHT_START_SECONDS = 3 * 60 * 60;
const DAYLIGHT_END_SECONDS = 21 * 60 * 60;
const localClock = new Intl.DateTimeFormat('en-GB', {
  timeZone: TIME_ZONE, calendar: 'gregory', numberingSystem: 'latn', hourCycle: 'h23',
  year: 'numeric', month: '2-digit', day: '2-digit',
  hour: '2-digit', minute: '2-digit', second: '2-digit',
});

function localParts(timestamp) {
  return Object.fromEntries(localClock.formatToParts(timestamp)
    .filter(part => part.type !== 'literal').map(part => [part.type, Number(part.value)]));
}

function offsetAt(timestamp) {
  const { year, month, day, hour, minute, second } = localParts(timestamp);
  return Date.UTC(year, month - 1, day, hour, minute, second) - timestamp;
}

function localAnchor({ year, month, day }, hour) {
  const nominal = Date.UTC(year, month - 1, day, hour);
  const candidate = nominal - offsetAt(nominal);
  // The anchors 00:00, 08:00 and 16:00 are unambiguous in Europe/Berlin.
  return nominal - offsetAt(candidate);
}

export function getWorldClock(serverTimeUnixMs = Date.now()) {
  const date = localParts(serverTimeUnixMs);
  const cycleIndex = Math.floor(date.hour / HOURS_PER_CYCLE);
  const cycleStartedAtUnixMs = localAnchor(date, cycleIndex * HOURS_PER_CYCLE);
  const cycleEndsAtUnixMs = localAnchor(date, (cycleIndex + 1) * HOURS_PER_CYCLE);
  // The transition weekend still has three full cycles on each calendar date.
  const elapsed = (serverTimeUnixMs - cycleStartedAtUnixMs) / (cycleEndsAtUnixMs - cycleStartedAtUnixMs);
  const gameTimeSeconds = Math.floor(elapsed * SECONDS_PER_GAME_DAY);
  return {
    timeZone: TIME_ZONE,
    serverTimeUnixMs,
    cycle: cycleIndex + 1,
    cycleStartedAtUnixMs,
    cycleEndsAtUnixMs,
    gameTimeSeconds,
    daylightStartSeconds: DAYLIGHT_START_SECONDS,
    daylightEndSeconds: DAYLIGHT_END_SECONDS,
    isDaylight: gameTimeSeconds >= DAYLIGHT_START_SECONDS && gameTimeSeconds < DAYLIGHT_END_SECONDS,
  };
}
