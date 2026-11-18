import {characterError} from './characterPolicy.js';
import {runtimeItems} from './runtimeItems.js';

export function normalizeCompanions(value, inventory) {
  const fail = () => { throw characterError('INVALID_COMPANION_STATE', 400); };
  if (!Array.isArray(value) || value.length > 131 || !inventory) return fail();
  const entries = [...inventory.entries, ...(inventory.storageEntries ?? [])];
  const cards = new Map(entries.filter(item => item.definitionId.startsWith('pet-card-')).map(item => [item.instanceId, item]));
  const entryIds = new Set(entries.map(item => item.instanceId));
  const ids = new Set(), formation = new Set(), bound = new Set(inventory.toolbar);
  let summoned = 0;
  const result = value.map(pet => {
    if (!pet || Object.keys(pet).filter(key => !['summoned','trust','name','care'].includes(key)).sort().join(',') !== 'experience,formationSlot,id,level,skillpoints,variant'
      || (Object.hasOwn(pet, 'name') && (typeof pet.name !== 'string' || pet.name.length>20 || !/^[\p{L}\p{N}_-]{3,20}$/u.test(pet.name)))
      || (Object.hasOwn(pet, 'trust') && (!Number.isInteger(pet.trust) || pet.trust < 0 || pet.trust > 100))
      || (Object.hasOwn(pet, 'summoned') && typeof pet.summoned !== 'boolean')
      || typeof pet.id !== 'string' || !/^[a-f0-9]{32}$/.test(pet.id) || ids.has(pet.id)
      || typeof pet.variant !== 'string' || !runtimeItems.has('pet-card-' + pet.variant)
      || !Number.isInteger(pet.level) || pet.level < 1 || pet.level > 200
      || !Number.isFinite(pet.experience) || pet.experience < 0 || pet.experience > 90071992547409
      || Math.round(100 * pet.experience) / 100 !== pet.experience
      || !Number.isInteger(pet.skillpoints) || pet.skillpoints < 0 || pet.skillpoints >= pet.level
      || !Number.isInteger(pet.formationSlot) || pet.formationSlot < -1 || pet.formationSlot > 2
      || bound.has(pet.id)) return fail();
    if (Object.hasOwn(pet,'care')) {
      const care=pet.care;
      if (!care || Object.keys(care).sort().join(',')!=='berries,diet,evolution,feedings,hungerMilliseconds,iron,kills,legacyTrust,poison,version'
        || care.version!==1 || !Number.isInteger(care.kills) || care.kills<0 || care.kills>200
        || !Number.isInteger(care.feedings) || care.feedings<0 || care.feedings>25
        || !Number.isInteger(care.hungerMilliseconds) || care.hungerMilliseconds<0 || care.hungerMilliseconds>3600000
        || !Number.isInteger(care.legacyTrust) || care.legacyTrust<0 || care.legacyTrust>100
        || ['diet','evolution'].some(key=>!Number.isInteger(care[key])||care[key]<0||care[key]>3)
        || ['berries','iron','poison'].some(key=>!Number.isInteger(care[key])||care[key]<0||care[key]>4)
        || (pet.trust??0)!==Math.max(care.legacyTrust,Math.floor(care.kills/4)+care.feedings*2)) return fail();
      if (pet.variant!=='world-blue-slime') {
        if (care.diet||care.evolution||care.berries||care.iron||care.poison) return fail();
      } else if (care.diet===0 ? care.feedings!==0||care.evolution!==0 :
        care.feedings<5||care.berries||care.iron||care.poison||care.evolution!==(care.feedings===25?care.diet:0)) return fail();
    }
    if (pet.summoned && (pet.formationSlot < 0 || ++summoned > 2)) return fail();
    ids.add(pet.id);
    if (pet.formationSlot < 0) {
      const card = cards.get(pet.id);
      if (card?.definitionId !== 'pet-card-' + pet.variant) return fail();
      cards.delete(pet.id);
    } else {
      if (entryIds.has(pet.id) || formation.has(pet.formationSlot)) return fail();
      formation.add(pet.formationSlot);
    }
    return {...pet};
  });
  if (cards.size) return fail();
  return result;
}
