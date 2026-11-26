import { characterError } from './characterPolicy.js';
import { runtimeItems } from './runtimeItems.js';

export const INVENTORY_CAPACITY = 64;
export const emptyInventoryState = () => ({ capacity: INVENTORY_CAPACITY, entries: [], toolbar: Array(10).fill('') });
export function normalizeInventoryState(value, { upgradeLegacy = false } = {}) {
  const capacity = upgradeLegacy && value?.capacity === 20 ? 20 : INVENTORY_CAPACITY;
  const fail = () => { throw characterError('INVALID_INVENTORY_STATE', 400); };
  if (!value || typeof value !== 'object' || Array.isArray(value)
    || Object.keys(value).filter(key => !['gold', 'storageGold', 'bronzeRemainder', 'storageSilver', 'storageEntries', 'cooldowns'].includes(key)).sort().join(',') !== 'capacity,entries,toolbar'
    || value.capacity !== capacity || !Array.isArray(value.entries) || value.entries.length > capacity
    || !Array.isArray(value.toolbar) || value.toolbar.length !== 10) fail();
  const ids = new Set();
  const normalizeEntries = (values, maxSlots) => {
    if (!Array.isArray(values) || values.length > maxSlots) return fail();
    const slots = new Set();
    return values.map(entry => {
    if (!entry || Object.keys(entry).filter(key => key !== 'amount').sort().join(',') !== 'definitionId,instanceId,slot'
      || typeof entry.instanceId !== 'string' || !/^[a-f0-9]{32}$/.test(entry.instanceId)
      || !runtimeItems.has(entry.definitionId) || !Number.isInteger(entry.slot) || entry.slot < 0 || entry.slot >= maxSlots
      || !Number.isSafeInteger(entry.amount ?? 1) || (entry.amount ?? 1) < 1 || (entry.amount ?? 1) > runtimeItems.get(entry.definitionId).stackLimit
      || ids.has(entry.instanceId) || slots.has(entry.slot)) fail();
    ids.add(entry.instanceId); slots.add(entry.slot);
    return { instanceId: entry.instanceId, definitionId: entry.definitionId, slot: entry.slot, ...('amount' in entry ? {amount: entry.amount} : {}) };
  });
  };
  const entries = normalizeEntries(value.entries, capacity);
  const bagIds = new Set(entries.map(entry => entry.instanceId));
  const storage = 'storageEntries' in value ? {storageEntries: normalizeEntries(value.storageEntries, INVENTORY_CAPACITY)} : {};
  const currency = {};
  for (const key of ['gold', 'storageGold']) if (key in value) {
    if (!Number.isSafeInteger(value[key]) || value[key] < 0) fail();
    currency[key] = value[key];
  }
  for (const [key, limit] of [['bronzeRemainder', 10000], ['storageSilver', 100]]) if (key in value) {
    if (!Number.isInteger(value[key]) || value[key] < 0 || value[key] >= limit) fail();
    currency[key] = value[key];
  }
  const cooldown = {};
  if ('cooldowns' in value) {
    if (!Array.isArray(value.cooldowns) || value.cooldowns.length > runtimeItems.size) fail();
    const seen = new Set();
    cooldown.cooldowns = value.cooldowns.map(entry => {
      if (!entry || Object.keys(entry).sort().join(',') !== 'definitionId,untilUtc' || !runtimeItems.has(entry.definitionId)
        || seen.has(entry.definitionId) || !Number.isSafeInteger(entry.untilUtc) || entry.untilUtc < 0) fail();
      seen.add(entry.definitionId); return {definitionId:entry.definitionId, untilUtc:entry.untilUtc};
    });
  }
  const bound = new Set();
  const toolbar = value.toolbar.map(instanceId => {
    if (typeof instanceId !== 'string' || (instanceId !== '' && (!bagIds.has(instanceId) || bound.has(instanceId)))) fail();
    if (instanceId) bound.add(instanceId);
    return instanceId;
  });
  return { capacity: INVENTORY_CAPACITY, entries, toolbar, ...storage, ...currency, ...cooldown };
}
