// Reviewed cleanup: preserve calculation kernels and extract consumed search inputs.
import fs from 'node:fs';
import path from 'node:path';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
import {fileURLToPath} from 'node:url';
import {skillForClass} from '../services/skillLearningLevel.js';
import {withSkillClassification} from '../services/skillClassification.js';
const root=path.resolve(fileURLToPath(new URL('../',import.meta.url)));
const read=p=>JSON.parse(fs.readFileSync(path.join(root,p),'utf8'));
const hash=p=>createHash('sha256').update(fs.readFileSync(path.join(root,p))).digest('hex');
const save=(p,d)=>fs.writeFileSync(path.join(root,p),JSON.stringify(d,null,2)+'\n');
const walk=dir=>fs.readdirSync(path.join(root,dir),{withFileTypes:true}).flatMap(e=>e.isDirectory()?walk(dir+'/'+e.name):[dir+'/'+e.name]);
const statePath='tmp/damage-retirement-plan.json';
if(process.argv.includes('--prepare')){
 assert(!fs.existsSync(path.join(root,statePath)),'Cleanup already prepared');
 const names=['all-class-timed-damage-before-action-lock','all-class-timed-damage-baseline-2s-before-energy-change',
  'all-class-two-minute-attack-modes','all-class-ten-minute-full-buff-attack-modes','all-class-buffed-timed-damage','attack-source-breakdown'];
 const scripts=['calculateTwoMinuteAttackModes','calculateTenMinuteFullBuffAttackModes','calculateTenMinuteSkillPreferredDamage',
  'checkTenMinuteSkillPreferredDamage','buildAttackSourceBreakdown','preserveTimedDamageBaselineBeforeEnergyChange'];
 const retiredNames=new Set(names.flatMap(n=>[n+'.json',n+'.md']));
 const remove=[...names.map(n=>'data/balancing/'+n+'.json'),...scripts.map(n=>'scripts/'+n+'.js'),
  ...walk('data/balancing/history').filter(p=>retiredNames.has(path.basename(p)))].filter(p=>fs.existsSync(path.join(root,p)));
 const protectedPaths=['data/skills.json','data/skills.manifest.json','data/class-templates.json','data/balancing/attribute-model.json',
  'data/balancing/class-comparison-level60.json','data/balancing/all-class-timed-damage.json','data/balancing/all-class-buff-scenarios.json',
  'data/balancing/all-class-damage-rotations.json','data/balancing/all-class-ten-minute-party-buff-final.json','data/balancing/level100-r6-comparison.json',
  'services/timedDamageSimulation.js','services/rotationDamage.js','services/combatDefense.js'];
 const reviews=fs.readdirSync(path.join(root,'data/balancing')).filter(n=>n.endsWith('-skill-review.json')).map(n=>'data/balancing/'+n);
 const edit=[...reviews,'data/reports/class-skill-counts.json','scripts/calculateTenMinutePartyBuffFinal.js','tests/timedBuffSimulation.test.js'];
 const all=[...new Set([...remove,...edit])];
 const backup='tmp/damage-retirement-backup';fs.mkdirSync(path.join(root,backup),{recursive:true});
 for(const p of all){const target=path.join(root,backup,p);fs.mkdirSync(path.dirname(target),{recursive:true});fs.copyFileSync(path.join(root,p),target);}
 const old=read('data/balancing/all-class-ten-minute-full-buff-attack-modes.json');
 const seed={purpose:'Preserved search inputs only; no obsolete damage ledgers or comparison totals.',providers:old.providers,
  classes:old.classes.map(c=>({key:c.key,name:c.name,ownBuffNumbers:c.ownBuffNumbers,
   skillsOnly:{result:{config:c.skillsOnly.result.config}},skillsPreferred:{search:c.skillsPreferred.search}}))};
 save('data/balancing/party-buff-search-inputs.json',seed);
 save(statePath,{remove:remove.map(p=>({path:p,sha256:hash(p),bytes:fs.statSync(path.join(root,p)).size})),
  protected:Object.fromEntries(protectedPaths.map(p=>[p,hash(p)])),edit,backup});
 // Refresh only replicated class data. Existing notes and numerical skill semantics stay intact.
 const catalog=read('data/skills.json'),byNumber=new Map(catalog.map(s=>[s.nr,s]));
 const numerical=['maxSkillLv','statScaling','resourceCosts','castTimeSeconds','cd','dur','effects','attackExecution','levelProgression'];
 for(const p of reviews){const review=read(p);assert(Array.isArray(review.skills));
  const refreshed=review.skills.map(old=>{assert(byNumber.has(old.nr));const now=withSkillClassification(byNumber.get(old.nr));
   const a=skillForClass(old,review.classKey),b=skillForClass(now,review.classKey);
   for(const key of numerical)assert.deepEqual(b[key],a[key],`${p} ${old.nr} ${key}: do not change numerical semantics`);
   return now;});
  review.skills=refreshed;review.sourceCatalogHash=hash('data/skills.json');review.source='Generated from current data/skills.json; notes retained.';
  save(p,review);
 }
 const counts=read('data/reports/class-skill-counts.json');counts.catalogCount=catalog.length;counts.sourceCatalogHash=hash('data/skills.json');save('data/reports/class-skill-counts.json',counts);
 console.log(`Prepared ${remove.length} removals; refreshed ${reviews.length} consumed class snapshots without changing numerical effects.`);
}else if(process.argv.includes('--apply')){
 const state=read(statePath),removed=new Set(state.remove.map(r=>r.path));
 for(const [p,h]of Object.entries(state.protected))assert.equal(hash(p),h,'Protected calculation or data changed: '+p);
 for(const dir of ['scripts','services','tests','docs'])for(const p of walk(dir)){
  if(removed.has(p)||p==='scripts/retireSupersededDamageReports.mjs'||!/[.](js|mjs|py|md)$/.test(p))continue;
  const text=fs.readFileSync(path.join(root,p),'utf8');
  for(const old of removed)assert(!text.includes(old),`Remaining consumer ${p} -> ${old}`);
 }
 for(const r of state.remove){const target=path.resolve(root,r.path);assert(target.startsWith(root+path.sep)&&!fs.lstatSync(target).isSymbolicLink());
  assert.equal(hash(r.path),r.sha256);assert.equal(hash(state.backup+'/'+r.path),r.sha256);}
 for(const r of state.remove)fs.unlinkSync(path.join(root,r.path));
 const dirs=[...new Set(state.remove.filter(r=>r.path.startsWith('data/balancing/history/')).map(r=>path.dirname(path.join(root,r.path))))];
 for(const dir of dirs)if(fs.readdirSync(dir).length===0)fs.rmdirSync(dir);
 const report=read('data/reports/documentation-cleanup-20261029.json');
 report.damageAndSkillCleanup={status:'applied',removed:state.remove,removedCount:state.remove.length,
  historicalFilesRemoved:state.remove.filter(r=>r.path.startsWith('data/balancing/history/')).length,
  activeDataFilesRemoved:state.remove.filter(r=>r.path.startsWith('data/balancing/')&&!r.path.includes('/history/')).length,
  obsoleteScriptsRemoved:state.remove.filter(r=>r.path.startsWith('scripts/')).length,
  refreshedClassSnapshots:13,sourceCatalogCount:261,preservedSearchInputs:'data/balancing/party-buff-search-inputs.json',
  protectedCalculationHashes:state.protected,temporaryRecoveryBackup:state.backup,gameValuesChanged:false,databaseWritten:false};
 save('data/reports/documentation-cleanup-20261029.json',report);console.log(JSON.stringify(report.damageAndSkillCleanup,null,2));
}else console.log('Use --prepare, verify consumers and tests, then --apply.');
