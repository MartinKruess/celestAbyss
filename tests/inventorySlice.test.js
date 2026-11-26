import test from 'node:test';
import assert from 'node:assert/strict';
import {normalizeInventoryState, emptyInventoryState} from '../services/inventoryState.js';
import {normalizePlayState} from '../services/play.js';
import {runtimeItems} from '../services/runtimeItems.js';
import fs from 'node:fs';
import {ItemModel} from '../models/itemSchema.js';

const item=(slot, amount=1, instanceId='a'.repeat(32))=>({instanceId, definitionId:'small-heal-potion',slot,amount});

test('all tamed pet representations have the approved merchant value',()=>{
  const pets=[...runtimeItems.values()].filter(item=>item.key.startsWith('pet-card-'));
  assert.ok(pets.length>=2);
  for(const pet of pets){assert.equal(pet.sellPrice,2000);assert.equal(pet.sellable,true);assert.equal(pet.stackLimit,1);assert.equal(pet.questItem,false);}
});

test('neutral and evolved slime names and descriptions are stored in German and English',()=>{
  const forms=JSON.parse(fs.readFileSync(new URL('../data/creatures/slime-forms.json',import.meta.url),'utf8')).forms;
  assert.deepEqual(forms.map(form=>form.name_de),['Slime','Blauer Schleim','Eisen-Slime','Gift-Slime']);
  assert.deepEqual(forms.map(form=>form.name_en),['Slime','Blue Slime','Iron Slime','Poison Slime']);
  forms.forEach((form,index)=>{assert.equal(form.evolution,index);assert.ok(form.description_de);assert.ok(form.description_en);});
});

test('a sold pet persists only when its record and inventory representation are both removed',()=>{
  const id='c'.repeat(32),variant='world-blue-slime';
  const inventory={...emptyInventoryState(),entries:[{instanceId:id,definitionId:'pet-card-'+variant,slot:0,amount:1}]};
  const pet={id,variant,level:1,experience:0,skillpoints:0,formationSlot:-1};
  const state={position:[0,0,0],level:1,experience:0,skillpoints:0,moral:0,inventoryState:inventory,companions:[pet]};
  assert.equal(normalizePlayState(state).companions.length,1);
  const sold={...state,inventoryState:{...inventory,entries:[],gold:2000},companions:[]};
  const saved=normalizePlayState(sold);
  assert.equal(saved.inventoryState.gold,2000);assert.deepEqual(saved.companions,[]);
  assert.throws(()=>normalizePlayState({...sold,companions:[pet]}),/INVALID_COMPANION_STATE/);
  assert.throws(()=>normalizePlayState({...sold,inventoryState:inventory}),/INVALID_COMPANION_STATE/);
});

test('items without purchase offers never gain free offers from defaults or legacy zero strings',()=>{
  for(const raw of [{},{price:''},{price:0},{price:'0'}]){
    const item=new ItemModel({name:'non-purchasable-probe',sell:12,sellable:true,tradable:true,...raw});
    const stored=item.toObject();
    assert.equal(Object.hasOwn(stored,'price'),false);
    const loaded=new ItemModel(stored);
    assert.equal(loaded.price,undefined);assert.equal(loaded.sell,12);
    assert.equal(loaded.sellable,true);assert.equal(loaded.tradable,true);
  }
  assert.equal(new ItemModel({name:'purchase-offer-probe',price:'34'}).price,34);
});
test('regular potion definitions preserve verified source restrictions',()=>{
  const heal=runtimeItems.get('small-heal-potion'), mana=runtimeItems.get('small-mana-potion');
  assert.equal(heal.stackLimit,500); assert.equal(heal.health,25); assert.equal(heal.minimumLevel,1); assert.equal(heal.cooldownSeconds,60);
  assert.equal(mana.stackLimit,500); assert.equal(mana.mana,20); assert.equal(mana.minimumLevel,1); assert.equal(mana.cooldownSeconds,60);
});
test('test variants preserve real potion effects and stacking without raising level requirements',()=>{
  for (const name of ['small-heal-potion','small-mana-potion']) {
    const normal=runtimeItems.get(name), dev=runtimeItems.get(`test-${name}`);
    for (const field of ['sourceItemId','health','mana','cooldownSeconds','stackLimit']) assert.equal(dev[field],normal[field]);
    assert.equal(dev.minimumLevel,1);assert.ok(dev.minimumLevel<=normal.minimumLevel);
    assert.equal(normal.minimumLevel,1);
  }
});
test('confirmed level SP table totals exactly 2000 and includes the level-40 reward',()=>{
  const awards=JSON.parse(fs.readFileSync(new URL('../data/balancing/skill-point-level-awards.json',import.meta.url),'utf8')).awardsByLevel;
  assert.equal(awards.length,40);assert.equal(awards.reduce((sum,n)=>sum+n,0),2000);assert.equal(awards[0],0);assert.equal(awards[39],300);
  assert.equal(awards.slice(1,3).reduce((a,b)=>a+b,0),8);
});
test('character storage, stack quantities and gold survive play-state normalization together',()=>{
  const bag={...emptyInventoryState(),entries:[item(0,3)],storageEntries:[item(63,2,'b'.repeat(32))],gold:250,storageGold:50};
  bag.toolbar[0]=bag.entries[0].instanceId;
  const state={position:[0,0,0],level:1,experience:0,skillpoints:0,moral:0,inventoryState:bag};
  assert.deepEqual(normalizePlayState(state).inventoryState,bag);
  const partialCoins={...bag,bronzeRemainder:9947,storageSilver:1};
  assert.deepEqual(normalizePlayState({...state,inventoryState:partialCoins}).inventoryState,partialCoins);
});
test('a single instance cannot appear in inventory and personal storage or be bound from storage',()=>{
  const bag={...emptyInventoryState(),entries:[item(0)],storageEntries:[item(1)]};
  assert.throws(()=>normalizeInventoryState(bag),/INVALID_INVENTORY_STATE/);
  bag.entries=[];bag.toolbar[0]=bag.storageEntries[0].instanceId;
  assert.throws(()=>normalizeInventoryState(bag),/INVALID_INVENTORY_STATE/);
});
test('negative/fractional money, unknown items and excessive stacks fail before a save',()=>{
  for (const amount of [0,-1,1.5,501,Number.NaN]) assert.throws(()=>normalizeInventoryState({...emptyInventoryState(),entries:[item(0,amount)]}),/INVALID_INVENTORY_STATE/);
  for (const gold of [-1,.5,Number.MAX_SAFE_INTEGER+1]) assert.throws(()=>normalizeInventoryState({...emptyInventoryState(),gold}),/INVALID_INVENTORY_STATE/);
  for (const [key,value] of [['bronzeRemainder',10000],['bronzeRemainder',0.5],['storageSilver',100],['storageBronzeRemainder',1]]) {
    assert.throws(()=>normalizeInventoryState({...emptyInventoryState(),[key]:value}),/INVALID_INVENTORY_STATE/);
  }
  assert.throws(()=>normalizeInventoryState({...emptyInventoryState(),storageEntries:[{...item(0),definitionId:'client-invented-potion'}]}),/INVALID_INVENTORY_STATE/);
});
