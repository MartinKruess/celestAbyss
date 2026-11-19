import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {createHash} from 'node:crypto';
import {runtimeItems} from '../services/runtimeItems.js';
import {itemImageFields} from '../services/itemImages.js';
const catalog=JSON.parse(fs.readFileSync('data/item-images.json','utf8'));
const audit=JSON.parse(fs.readFileSync('ItemImages/resource-audit-20261119.json','utf8'));
test('the 17 resource originals retain their audited size, source hash and real alpha',()=>{
 assert.equal(audit.length,17);assert.equal(audit.filter(row=>!row.square).length,11);
 for(const row of audit){
  assert.equal(createHash('sha256').update(fs.readFileSync(row.source)).digest('hex'),row.sha256);
  assert.deepEqual(row.alphaRange,[0,255]);assert.ok(row.fullyTransparentPercent>0);
  assert.equal(catalog.assets.find(asset=>asset.source===row.source).sha256,row.sha256);
 }
});
test('current food and iron ore resolve to the approved resource originals',()=>{
 for(const [key,stem] of [['test-pet-meat','raw-meat'],['iron-ore','iron-ore'],['berries','berries'],['poison-mushroom','poison-mushroom']]){
  assert.equal(runtimeItems.get(key).thumbnail,'ItemImages/Originals/'+stem+'.png');
 }
 assert.equal(itemImageFields('Ghost Rose').thumbnail,'ItemImages/Originals/ghost-rose.png');
 assert.equal(itemImageFields('Dawn Petal').thumbnail,'ItemImages/Originals/dawn-petal.png');
});
test('sources with background remnants are retained without becoming assigned icons',()=>{
 const assigned=new Set(catalog.assignments.map(entry=>entry.source));
 for(const row of audit.filter(row=>row.review==='background-remnants'))assert.equal(assigned.has(row.source),false);
});
