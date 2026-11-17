import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import {resolveCreatureTemplate} from '../services/creatureTemplate.js';
import {runtimeItems} from '../services/runtimeItems.js';
const read=p=>JSON.parse(fs.readFileSync(new URL(p,import.meta.url),'utf8'));
const layout=read('../data/dev-map-layout.json');
test('development stations stay in town and all three level-50 monsters spawn outside it',()=>{
 assert.equal(layout.monsterLevel,50);assert.equal(layout.monsterPositions.length,3);assert.equal(layout.aggressiveIndex,0);
 for(const p of layout.monsterPositions){assert.ok(p[0]>layout.cityBoundaryX);assert.ok(p[0]>=layout.spawnMin[0]&&p[0]<=layout.spawnMax[0]);assert.ok(p[1]>=layout.spawnMin[1]&&p[1]<=layout.spawnMax[1]);}
 for(const p of [layout.storagePosition,layout.skillNpcPosition,layout.merchantPosition,layout.dpsPosition,...layout.areaPositions])assert.ok(p[0]<layout.cityBoundaryX);
 assert.equal(layout.leashRadiusCentimeters,3000);assert.equal(layout.returnHealFractionPerSecond,.2);
});
test('development wolves use existing world gray-wolf level growth rather than 80 HP fixtures',()=>{
 const base=read('../data/creatures/base-creature.json'),reference=read('../data/creatures/world-reference-level1.json'),templates=read('../data/creatures/world-variant-templates.json').templates;
 const variant=templates.find(v=>v.key===layout.monsterTemplate);
 const wolf=resolveCreatureTemplate(base,[reference,templates.find(t=>t.key==='world-growth-draft'),templates.find(t=>t.key===variant.parentKey),variant],50);
 assert.equal(wolf.stats.maxHealth,2778);assert.ok(wolf.stats.physicalAttack>180&&wolf.stats.physicalAttack<181);
 assert.ok(wolf.stats.physicalDefense>60&&wolf.stats.magicalDefense>42);
});
test('merchant runtime prices are explicit, normal potions remain sellable and quest drops cannot be sold',()=>{
 assert.equal(runtimeItems.get('test-small-heal-potion').sellPrice,12);assert.equal(runtimeItems.get('test-small-mana-potion').sellPrice,14);
 assert.equal(runtimeItems.get('test-small-mana-potion').sellable,true);
 assert.equal(runtimeItems.get('test-wolf-tail').questItem,true);assert.equal(runtimeItems.get('test-wolf-tail').sellable,false);
 assert.equal(runtimeItems.get('item-x').sellable,false);
 for(const item of runtimeItems.values())if(item.sellable){assert.equal(item.questItem,false);assert.ok(Number.isSafeInteger(item.sellPrice)&&item.sellPrice>0);}
});
