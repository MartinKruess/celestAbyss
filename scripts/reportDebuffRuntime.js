import fs from 'node:fs';
import catalog from '../data/skills.json' with {type:'json'};
import templates from '../data/class-templates.json' with {type:'json'};
import {buildProjectileRanks} from '../services/projectileSkills.js';
const rows=[];
for(const s of catalog){
 const enemy=(s.effects??[]).filter(e=>e.target==='enemy'||e.target==='enemiesInArea');
 if(!enemy.length&&![16,29].includes(s.nr))continue;
 let ranks=[];
 for(const t of templates){const r=buildProjectileRanks(s,t.key);if(r.some(x=>x.debuffs?.length)){ranks=r;break;}}
 const kinds=[...new Set(ranks.flatMap(r=>(r.debuffs??[]).map(e=>e.kind)))];
 const reasons=[];
 if(!kinds.length){
  if(s.type!=='skill')reasons.push('Passive or maintained buff requires its own trigger; existing poison-arrow trigger retained.');
  if(s.attackArea||enemy.some(e=>e.target==='enemiesInArea'))reasons.push('Area delivery remains a separate implementation step.');
  if((s.resourceCosts??[]).some(c=>c.resource!=='mana'))reasons.push('Special resource/health cost is not implemented.');
  if(!reasons.length)reasons.push('Special delivery or effect semantics still require review; not silently enabled.');
 }
 rows.push({number:s.nr,name:s.skillName_de,executableDebuffKinds:kinds,rankCount:ranks.length,remainingReasons:reasons});
}
const report={version:1,scope:'Server-authoritative common target effects for creatures and players; existing supported hits plus four reviewed single-target attacks. No new area delivery or PvP target selection.',rules:{differentSkills:'add fractions, clamp total reduction to 100%',sameSkill:'strongest active source per stat; same source/key refreshes duration',periodic:'one effect per skill/key/source/target; refresh preserves next tick; no critical hits or hit/block rerolls',controls:'stun/dazed/freeze/paralysis block movement and attacks; root blocks movement only; spell suppression blocks magical skills, not auto-attacks',lifecycle:'runtime only; cleared on death, creature reset and player logout; no database persistence'},openDetails:['Eternal Ice water-hit bonus has no defined amount/window and stays absent.','Light Prison light-specific vulnerability requires damage-school tagging.','Taunt, flat threat changes, pulls, damage replay and passive conditional triggers remain separate special mechanics.'],rows};
fs.mkdirSync('data/reports',{recursive:true});fs.writeFileSync('data/reports/debuff-runtime-coverage.json',JSON.stringify(report,null,2)+'\n');
console.log('Executable debuff skills:',rows.filter(r=>r.executableDebuffKinds.length).map(r=>r.number).join(', '));
