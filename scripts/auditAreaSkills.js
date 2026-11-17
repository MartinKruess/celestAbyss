import fs from 'node:fs';
import catalog from '../data/skills.json' with {type:'json'};
import templates from '../data/class-templates.json' with {type:'json'};
import {buildCharacterSkills,namesByClass} from '../services/characterSkills.js';
import {skillAreaKind} from '../services/skillArea.js';
import {buildSkillTooltip} from '../services/skillTooltip.js';
import definitionReview from '../data/balancing/area-definition-review.json' with {type:'json'};
const completed=new Set([3,15,35,38,39,65,87,88,96,98,113,126,230,255]);
const installed=fs.existsSync('data/balancing/batch-area-runtime-status.json')?JSON.parse(fs.readFileSync('data/balancing/batch-area-runtime-status.json','utf8')):null;
if(installed?.status==='installed')for(const n of installed.playableNumbers)completed.add(n);
function measurement(s){
 if(s.nr===48)return 'Stufe 1–2: Ø 3 m; Stufe 3–4: Ø 5 m; Stufe 5: Ø 7 m';
 if(s.nr===118)return 'Ansaugen R 4 m (Ø 8 m), Zonen 30/40/30 %; Explosion R 5 m (Ø 10 m)';
 if(s.nr===256)return 'Zwei Splitterfelder, je vorne 2 m / hinten 3 m breit, 2,5 m tief';
 if(s.nr===258)return 'Plattform Ø 2 m; Trefferring R 1–2 m (äußerer Ø 4 m)';
 if(s.nr===230)return 'Erstziel bis 2 m; 2 m Vorwärtsbewegung; danach vorderer Halbkreis R 2 m';
 const a=s.attackArea??s.areaSettings;
 if(a?.shape==='cone')return `Frontkegel ${a.rangeMeters} m, ±${a.halfAngleDegrees}°`;
 if(Number.isFinite(a?.lengthMeters)&&Number.isFinite(a?.widthMeters))return `${a.lengthMeters} m lang × ${a.widthMeters} m breit`;
 if(Number.isFinite(a?.radiusMeters))return `Ø ${2*a.radiusMeters} m · R ${a.radiusMeters} m`;
 return 'Kein eindeutiges Flächenmaß gespeichert';
}
const runtime=new Map();
for(const t of templates){const names=new Set([t.displayName,t.advancementName,...(namesByClass[t.key]??[])].filter(Boolean));for(const s of buildCharacterSkills(catalog.filter(s=>s.charClass?.some(n=>names.has(n))),t.key)){const paths=[];if(s.projectileRanks.length)paths.push('attack');if(s.movementBuffRanks.length)paths.push('selfBuff');if(s.healingRanks.length)paths.push('selfHealing');if(!runtime.has(s.number))runtime.set(s.number,[]);runtime.get(s.number).push({class:t.key,paths});}}
const areas=catalog.filter(s=>skillAreaKind(s)).map(s=>{const kind=skillAreaKind(s),review=definitionReview.rows.find(r=>r.number===s.nr);let note=review?.missingRules?.join(' ')||'Regeln gespeichert; gemeinsame Ausführung wird gebaut und geprüft.';if(completed.has(s.nr))note='Installierter Ausführungspfad; finale Animationen und individuelle Sichttests gegebenenfalls noch ausstehend.';else if([109,127,180].includes(s.nr))note='Schadensplan vorhanden; bis zum vereinbarten Wut-/Seelenanschluss gesperrt. Keine neue Regelklärung.';else if(s.nr===211)note='Drei Wellen entschieden; Platzierung und zeitliche Abstimmung ausdrücklich für Sichtprüfung im Spiel vertagt.';if(s.nr===9)note+=' Gruppenempfänger bleiben beim späteren Gruppensystem; derzeit Anwender im Feld.';if(s.nr===40)note+=' Gruppenbonus derzeit für Anwender im Feld; weitere Gruppenempfänger später.';return{number:s.nr,name:s.skillName_de,kind,status:kind==='support'?'support':completed.has(s.nr)?'connected':'notConnected',classes:s.charClass,measurement:measurement(s),description:s.description_de,tooltip:buildSkillTooltip(s).description,runtime:runtime.get(s.nr)??[],definitionReadiness:review?.definitionStatus,remainingRuleGaps:review?.missingRules??[],note};});
const uncertain=catalog.filter(s=>[47,215,219,221,232].includes(s.nr)).map(s=>({number:s.nr,name:s.skillName_de}));
const pending=areas.filter(s=>s.status==='notConnected');
fs.writeFileSync('data/reports/area-skill-audit.json',JSON.stringify({date:'2026-11-01',areas,uncertain},null,2)+'\n');
const lines=['# Flächenangriffe: Regeln und Laufzeitstand','', 'Stand: 1. November 2026. Flächenmaße sind aus dem aktuellen Katalog und den bestätigten Skizzen übernommen. Ein gespeicherter Ausführungsplan ist noch kein installierter oder persönlich getesteter Skill.','',`## Noch nicht vollständig spielbereit (${pending.length})`,'','| Skill | Flächenmaß | Rest beziehungsweise Status |','| --- | --- | --- |',...pending.map(s=>`| ${s.name} (${s.number}) | ${s.measurement} | ${s.note} |`),'','## Installierter Angriffspfad','',areas.filter(s=>s.status==='connected').map(s=>`${s.name} (${s.number})`).join(', ')+'.','','Gruppen, Begleiter und Sonderressourcen bleiben in ihren vereinbarten späteren Arbeitsschritten. Eine Ressourcenabhängigkeit ist keine Aufforderung, bereits beschlossene Schadensregeln neu zu diskutieren.','','## Unterstützungsfelder – separater Gruppendurchgang','',areas.filter(s=>s.kind==='support').map(s=>`${s.name} (${s.number})`).join(', ')+'.','','## Weitere Kandidaten ohne bestätigte zusätzliche Schadensfläche','',uncertain.map(s=>`${s.name} (${s.number})`).join(', ')+'.','','AOE-Kennzeichnung und Skillbeschreibung allein belegen keinen Ausführungsanschluss. Für den neuen Batch siehe batch-area-runtime.md und den Installationsnachweis.',''];
fs.writeFileSync('docs/open-area-skills.md',lines.join('\n'));
console.log(JSON.stringify({damageAreas:areas.filter(s=>s.kind==='damage').length,open:pending.length,connected:areas.filter(s=>s.status==='connected').length,support:areas.filter(s=>s.kind==='support').length,uncertain:uncertain.length}));
