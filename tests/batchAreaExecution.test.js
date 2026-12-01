import test from 'node:test';import assert from 'node:assert/strict';
import catalog from '../data/skills.json' with {type:'json'};
import {resolveSkillAtLevel} from '../services/skillLevel.js';
import {areaExecution,batchAreaNumbers} from '../services/areaExecution.js';
import {buildCharacterSkills,namesByClass} from '../services/characterSkills.js';
import {buildSkillTooltip} from '../services/skillTooltip.js';
const plan=(n,l)=>areaExecution(resolveSkillAtLevel(catalog.find(s=>s.nr===n),l??catalog.find(s=>s.nr===n).maxSkillLv));
test('Every implemented area plan has ordered finite bounded phases at every learned rank',()=>{for(const n of batchAreaNumbers)for(let l=1;l<=catalog.find(s=>s.nr===n).maxSkillLv;l++){const p=plan(n,l);assert.ok(p.phases.length);let last=-1;for(const v of p.phases){assert.ok(v.at>=last&&v.at<=120);last=v.at;for(const k of ['at','base','multiplier'])assert.ok(Number.isFinite(v[k])&&v[k]>=0);}assert.equal(p.number,n);}});
test('Charged Mist splits one attack into delayed pulses within each rank duration',()=>{
 const amounts=[1,1,2,2,2,2,3,3,3,3,4,4,4,4,5];
 const definition=catalog.find(skill=>skill.nr===56);
 const tooltip=buildSkillTooltip(definition,'herbalist');
 for(const [index,count] of amounts.entries()){
  const mist=plan(56,index+1);
  assert.equal(mist.duration,4+index);
  assert.deepEqual(mist.phases.map(p=>p.at),Array.from({length:count},(_,i)=>1.5+4*i));
  assert.ok(mist.phases.every(p=>p.at<mist.duration&&p.base===177+63*index&&p.mode==='area'&&p.multiplier===1/count));
  assert.deepEqual(mist.effects.map(e=>[e.kind,e.seconds,e.aura]),[
   ['flatStat',mist.duration,true],['electricVulnerability',mist.duration,true],
  ]);
 }
 assert.deepEqual(tooltip.tooltipRows.find(row=>row.key==='hits').values,amounts.map(String));
});
test('Field milestones and repeated random selection are preserved',()=>{assert.equal(plan(48,1).radius,150);assert.equal(plan(48,5).radius,350);assert.equal(plan(48,5).maxTargets,6);assert.equal(plan(48,5).phases.length,7);assert.equal(plan(48,5).phases[1].multiplier,.3);assert.ok(plan(239).random);assert.equal(plan(239).maxTargets,3);assert.deepEqual(plan(239).phases.map(p=>p.at),[1.5,3,4.5,6,7.5]);});
test('Ether healing uses actual total tick damage and full value per recipient',()=>{assert.equal(plan(9).healFraction,.15);assert.deepEqual(plan(9).phases.map(p=>p.at),[2,4,6,8]);assert.equal(1700*plan(9).healFraction,255);assert.ok(plan(9).groupTargets);});
test('Rectangle, cone and splitter dimensions use the final decisions',()=>{assert.equal(plan(8).length,500);assert.equal(plan(8).width,300);assert.equal(plan(227).angle,60);assert.equal(plan(227).radius,350);assert.equal(plan(256).phases.length,5);assert.equal(plan(256).splinters.depth,250);assert.equal(plan(256).splinters.near,200);assert.equal(plan(256).splinters.far,300);});
test('Special resource skills cannot be cast for free before resource runtime exists',()=>{for(const n of [109,127,180])assert.ok(plan(n).resourceGate);});
test('Aurora starts after its prelude and divides one attack across three waves',()=>{
 const aurora=plan(211);
 assert.deepEqual([aurora.length,aurora.width,aurora.duration],[600,400,3]);
 assert.deepEqual(aurora.phases.map(p=>p.at),[1.5,2.25,3]);
 assert.equal(aurora.phases.reduce((sum,p)=>sum+p.multiplier,0),1);
 assert.ok(aurora.random);
});
test('Cyclone has one center hit then live area ticks; meteor has six split waves',()=>{assert.equal(plan(62).phases[0].mode,'primary');assert.equal(plan(62).followSpeed,.9);assert.equal(plan(62).radius,250);assert.equal(plan(235).phases.length,6);assert.equal(plan(235).phases.reduce((s,p)=>s+p.multiplier,0),3);assert.ok(plan(235).attackUsesMagic);});
test('Light Sword hits the selected enemy once and only then opens the intelligence field',()=>{
 for(const [level,damage,intelligence,duration] of [[1,273,13,10],[10,1029,17.5,30]]){
  const sword=plan(101,level);
  assert.deepEqual(sword.phases,[{at:.38,base:damage,physical:false,multiplier:1,mode:'primary',attack:true}]);
  assert.equal(sword.radius,750);
  assert.equal(sword.fieldStartSeconds,.52);
  assert.equal(sword.fieldIntelligence,intelligence);
  assert.equal(sword.duration,duration+sword.fieldStartSeconds);
 }
});
test('Skybreaker retains both channels and the dated two-hit sequence',()=>{
 const sky=plan(212,1);
 assert.equal(sky.magicalBaseDamage,592);
 assert.deepEqual(sky.phases,[
  {at:0,base:344,physical:true,multiplier:1,mode:'primary',attack:true},
  {at:2.5,base:344,physical:true,multiplier:.8,mode:'primary',attack:true},
 ]);
});
test('Luminet learns Skybreaker instead of Ether Rain and Energy Strike ends at rank five',()=>{
 const skills=key=>buildCharacterSkills(catalog.filter(row=>row.charClass.some(name=>namesByClass[key].includes(name))),key);
 const luminet=skills('luminet');
 assert.equal(luminet.some(skill=>skill.number===9),false);
 const sky=luminet.find(skill=>skill.number===212);
 assert.equal(sky.minimumCharacterLevel,60);
 assert.equal(sky.projectileRanks.length,20);
 assert.equal(sky.projectileRanks[0].areaExecution.phases.length,2);
 assert.deepEqual(sky.requirements.map(item=>item.number),[60]);
 const energy=luminet.find(skill=>skill.number===36);
 assert.equal(energy.maximumLevel,5);
 assert.equal(energy.projectileRanks.length,5);
 assert.equal(energy.projectileRanks.at(-1).baseDamage,159);
 assert.equal(skills('druid').find(skill=>skill.number===9).projectileRanks.length,10);
});
test('Mana Explosion is one caster-centered pulse with a fixed base',()=>{
 const burst=plan(219,1);
 assert.equal(burst.center,'caster');
 assert.equal(burst.radius,235);
 assert.deepEqual(burst.phases,[{at:0,base:383,physical:false,multiplier:1,mode:'area',attack:false}]);
});
