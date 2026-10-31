import test from 'node:test';
import assert from 'node:assert/strict';
import catalog from '../data/skills.json' with {type:'json'};
import {resolveSkillAtLevel} from '../services/skillLevel.js';
import {buildSkillTooltip} from '../services/skillTooltip.js';
import {SkillDataModel} from '../models/skillSchema.js';
test('Paralysis resolves and displays one percent per rank after persistence',async()=>{
 const definition=catalog.find(s=>s.nr===84),model=new SkillDataModel(definition);await model.validate();
 const stored=JSON.parse(JSON.stringify(model)),tooltip=buildSkillTooltip(stored);
 for(let rank=1;rank<=10;rank++){
  const s=resolveSkillAtLevel(stored,rank);
  assert(Math.abs(s.triggerCondition.chancePerCheck-rank*.01)<1e-12);
  assert.equal(s.cd,30);assert.equal(s.effects[0].durationSeconds,3);
  assert.equal(s.triggerCondition.excludeCompanionAttacks,true);
 }
 assert.deepEqual(tooltip.tooltipRows.find(r=>r.key==='trigger.chance').values,Array.from({length:10},(_,i)=>(i+1)+' %'));
});
