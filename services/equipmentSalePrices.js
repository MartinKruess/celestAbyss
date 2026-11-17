import fs from 'node:fs';
import assert from 'node:assert/strict';
const prices=JSON.parse(fs.readFileSync(new URL('../data/balancing/equipment-sale-prices.json',import.meta.url),'utf8'));
export function equipmentNpcSaleFields(item){
 if(!['weapon','armor'].includes(item.category))return {};
 const rank=Number(item.rang);assert.ok(Number.isInteger(rank)&&rank>=1&&rank<=6,'Undefined equipment sale rank');
 let table=prices.weaponsByRank;
 if(item.category==='armor'){
  const slot=item.equipmentSlot??item.type;
  assert.ok(['chest','pants','helmet','gloves','boots','cloak'].includes(slot),'Undefined armor slot');
  table=slot==='chest'?prices.armorChestsByRank:slot==='cloak'?prices.armorCloaksByRank:prices.armorPartsByRank;
 }
 const sell=table[rank];assert.ok(Number.isSafeInteger(sell)&&sell>0);
 return {sell,sellable:true};
}
