import lineages from '../data/class-lineages.json' with {type:'json'};

export const classLineages = Object.freeze(lineages.map(lineage=>Object.freeze(lineage)));
const byName = new Map();
for(const lineage of classLineages) for(const name of [lineage.key,...lineage.baseAliases,...lineage.advancedAliases]) {
  const key=name.toLowerCase(), existing=byName.get(key);
  if(existing&&existing!==lineage)throw new Error('Ambiguous class identity');
  byName.set(key,lineage);
}
export const classLineage = name => byName.get(String(name).toLowerCase());
export const canonicalClassKey = name => classLineage(name)?.key ?? String(name).toLowerCase();
// Names select shared definitions for the lineage, never grant an advancement.
export const classDefinitionNames = Object.freeze(Object.fromEntries(classLineages.map(c=>[c.key,[...new Set([...c.baseAliases,...c.advancedAliases])]])));
// Completed quests also preserve the historical floor for older save records.
export const highestCharacterLevel = character => Math.max(character.level??1,character.highestLevel??1,
  character.completedSkillQuests?.includes('specialization')?40:character.completedSkillQuests?.includes('foundation')?10:1);
export function hasClassAdvancement(character) {
  return highestCharacterLevel(character)>=40 && ['foundation','specialization'].every(q=>character.completedSkillQuests?.includes(q));
}
export function characterClassIdentity(character) {
  const lineage=classLineage(character.class);
  if(!lineage)return null;
  const advanced=hasClassAdvancement(character),stage=advanced?'advanced':'base';
  return {lineageId:lineage.key,classId:`${lineage.key}.${stage}`,stage,displayName:advanced?lineage.advancedName:lineage.baseName};
}
export function withClassIdentity(character) {
  const plain=character.toObject?character.toObject():{...character};
  return {...plain,classProgression:characterClassIdentity(plain)};
}
