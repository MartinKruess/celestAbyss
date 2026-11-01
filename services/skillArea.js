// Presentation classification only; does not assert that a skill is executable.
// Some reviewed older definitions describe a field without attackArea metadata.
const describedDamageAreas=new Set([8,40,62,227]);
const supportFields=new Set([78,101,108,204,205,207,228]);
export function skillAreaKind(skill){
  if(skill.nr===242)return undefined; // Assimilation is a self buff; legacy empty area arrays are not a field.
  if(supportFields.has(skill.nr))return 'support';
  if(describedDamageAreas.has(skill.nr))return 'damage';
  const area=skill.attackArea;
  if(area?.shape||area?.target==='enemiesInArea'||skill.attackExecution?.secondarySplinters)return 'damage';
  return undefined;
}
export function skillAreaLabel(skill){
  const kind=skillAreaKind(skill);
  return kind==='damage'?'Flächenangriff (AOE)':kind==='support'?'Flächenwirkung (AOE)':'';
}
