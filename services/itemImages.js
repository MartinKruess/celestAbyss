import {readFileSync} from 'node:fs';

const {assignments}=JSON.parse(readFileSync(new URL('../data/item-images.json',import.meta.url),'utf8'));
const byName=new Map(assignments.map(entry=>[entry.itemName,entry]));

export function itemImageFields(name){
  const entry=byName.get(name);
  if(!entry)return {};
  return {thumbnail:entry.source,...(entry.region?{thumbnailRegion:{...entry.region}}:{})};
}
