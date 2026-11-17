import {withSkillClassification} from './skillClassification.js';
// Select a stored class specialization before resolving levels or formulas.
export function skillClassVariant(skill,key){
 const override=key&&skill.classCombatOverrides?.[key];
 let selected=override?{...skill,...structuredClone(override),classCombatOverrides:skill.classCombatOverrides}:skill;
 if(key==='butcher'&&selected.nr===227){
  selected={...selected,castTimeSeconds:1.5,
   description_de:selected.description_de?.replace('Castzeit 0,2 Sekunden.','Castzeit 1,5 Sekunden.')};
 }
 if(key==='butcher'&&[38,96].includes(selected.nr)){
  selected={...selected,castTimeSeconds:49/60,
   description_de:selected.description_de?.replace(/(?:Die )?Cast(?: ?[Tt]ime|zeit)(?: beträgt)? 0,[12] Sekunden\./,'Castzeit 0,82 Sekunden.')};
 }
 const levels=selected.learningRequirements?.classOverrides;
 const unlock=levels instanceof Map?levels.get(key):levels?.[key];
 return withSkillClassification(unlock===undefined?selected:{...selected,learningRequirements:{...selected.learningRequirements,minimumCharacterLevel:unlock}});
}
