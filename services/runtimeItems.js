import fs from 'node:fs';

// Versioned runtime definitions exported from the existing item templates. Instances only carry a key and amount.
// Keep normal item restrictions intact; development variants must use their own keys.
export const runtimeItemCatalog = JSON.parse(fs.readFileSync(new URL('../data/runtime-item-definitions.json', import.meta.url), 'utf8')).items;
export const runtimeItems = new Map(runtimeItemCatalog.map(item => [item.key, Object.freeze(item)]));
if (runtimeItems.size !== runtimeItemCatalog.length || runtimeItemCatalog.some(item =>
  !/^[a-z0-9-]{1,64}$/.test(item.key) || !Number.isInteger(item.stackLimit) || item.stackLimit < 1 || item.stackLimit > 1000000
  || !Number.isInteger(item.minimumLevel) || item.minimumLevel < 1 || item.minimumLevel > 200
  || ['health', 'mana', 'cooldownSeconds'].some(key => !Number.isFinite(item[key]) || item[key] < 0)
  || typeof item.sellable!=='boolean'||typeof item.questItem!=='boolean'||!Number.isSafeInteger(item.sellPrice)||item.sellPrice<0
  || (item.sellable&&(item.questItem||item.sellPrice<=0)))) throw new Error('INVALID_RUNTIME_ITEM_CATALOG');
