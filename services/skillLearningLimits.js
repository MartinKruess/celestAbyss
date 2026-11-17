import {classDefinitionNames as aliases} from './classIdentity.js';
export function learnableSkillLevel(skill,key){
 const limits=skill.learningLimits;
 const overrides=(aliases[key]??[]).map(a=>limits?.classOverrides?.[a]).filter(v=>v!==undefined);
 return overrides.length?Math.max(...overrides):limits?.defaultMaxLevel??skill.maxSkillLv;
}
