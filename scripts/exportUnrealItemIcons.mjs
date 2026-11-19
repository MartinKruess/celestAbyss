import fs from 'node:fs/promises';
import {createHash} from 'node:crypto';
const catalog=JSON.parse(await fs.readFile('data/item-images.json','utf8'));
const sources=[...new Set(catalog.assignments.map(x=>x.source))];
const icons=[];
for(const [i,source] of sources.entries()){
 const assetName='T_ItemApproved_'+String(i+1).padStart(2,'0');
 const sha256=createHash('sha256').update(await fs.readFile(source)).digest('hex');
 if(catalog.assets.find(a=>a.source===source)?.sha256!==sha256)throw Error('Original changed');
 icons.push({source,sha256,assetName,assetPath:'/Game/UI/Icons/Items/Assigned/'+assetName+'.'+assetName});
}
await fs.mkdir('unreal/UI/Icons/Items',{recursive:true});
await fs.writeFile('unreal/UI/Icons/Items/assigned-icons.json',JSON.stringify({icons},null,2)+'\n');
await fs.writeFile('unreal/Plugins/CelestFrontendApi/Source/CelestFrontendApi/Private/CelestAssignedItemIcons.inl',icons.map(i=>'    if(Source==TEXT('+JSON.stringify(i.source)+')) Path=TEXT('+JSON.stringify(i.assetPath)+');').join('\n')+'\n');
await fs.writeFile('unreal/Plugins/CelestFrontendApi/Source/CelestFrontendApi/Private/CelestAssignedItemIconSources.inl',icons.map(i=>'    TEXT('+JSON.stringify(i.source)+'),').join('\n')+'\n');
console.log('Exported '+icons.length+' approved item textures.');
