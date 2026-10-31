import test from 'node:test';
import assert from 'node:assert/strict';
import catalog from '../data/skills.json' with {type:'json'};
import {SkillDataModel} from '../models/skillSchema.js';
import {resolveSkillAtLevel} from '../services/skillLevel.js';
import {buildSkillTooltip} from '../services/skillTooltip.js';
test('Recharge preserves exact 5/8/12 permanent all-skill reductions through persistence and display',async()=>{
 const model=new SkillDataModel(catalog.find(s=>s.nr===123));await model.validate();const s=JSON.parse(JSON.stringify(model));
 assert.equal(s.type,'passive');assert.equal(s.maxSkillLv,3);
 assert.deepEqual([1,2,3].map(rank=>resolveSkillAtLevel(s,rank).effects[0].value),[5,8,12]);
 assert.equal(s.effects[0].appliesTo,'allSkills');assert.equal(s.effects[0].durationSeconds,0);
 const row=buildSkillTooltip(s).tooltipRows.find(r=>r.key==='effect.0');
 assert(row.values[0].startsWith('5'));assert(row.values[1].startsWith('8'));assert(row.values[2].startsWith('12'));
});
