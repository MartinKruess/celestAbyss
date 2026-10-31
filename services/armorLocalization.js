import fs from 'node:fs';
import assert from 'node:assert/strict';
const translations=JSON.parse(fs.readFileSync(new URL('../data/localization/armor-english.json',import.meta.url),'utf8'));
const required=(map,key)=>{assert.ok(Object.hasOwn(map,key),`Missing armor English translation: ${key}`);return map[key];};
export function armorEnglishName(name){
 if(Object.hasOwn(translations.names,name))return translations.names[name];
 const placeholder=/^(.+) – (Brust|Hose|Helm|Handschuhe|Schuhe) R(\d+)$/.exec(name);
 if(placeholder)return `${required(translations.rank5Themes,placeholder[1])} – ${required(translations.slots,placeholder[2])} R${placeholder[3]}`;
 const cloak=/^Umhang – (.+) R(\d+)$/.exec(name);
 if(cloak)return `Cloak – ${required(translations.classes,cloak[1])} R${cloak[2]}`;
 throw Error(`Missing armor English name: ${name}`);
}
export function armorEnglishDescription(description){
 if(Object.hasOwn(translations.descriptions,description))return translations.descriptions[description];
 const generic=/^Rüstungsteil für (.+), Rang (\d+)\.$/.exec(description);
 if(generic)return `Armor piece for ${generic[1].split(' / ').map(name=>required(translations.classes,name)).join(' / ')}, rank ${generic[2]}.`;
 throw Error(`Missing armor English description: ${description}`);
}
export function armorEnglishFields(part){
 return {name_eng:armorEnglishName(part.name),description_eng:armorEnglishDescription(part.description_de??`Rüstungsteil für ${part.className}, Rang ${part.rank}.`)};
}
