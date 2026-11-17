import test from 'node:test';
import assert from 'node:assert/strict';
import {once} from 'node:events';
import {createApp} from '../app.js';
import {normalizePlayState} from '../services/play.js';
import {runtimeItemCatalog} from '../services/runtimeItems.js';

test('a captured test wolf survives save normalization and is optional for older characters', () => {
 const state={level:1,experience:0,skillpoints:0,moral:0,position:[0,0,0]};
 assert.equal('grayWolfCompanionLevel' in normalizePlayState(state),false);
 assert.equal(normalizePlayState({...state,grayWolfCompanionLevel:50}).grayWolfCompanionLevel,50);
 for(const level of [0,-1,1.5,201,'50']) {
  assert.throws(()=>normalizePlayState({...state,grayWolfCompanionLevel:level}),{message:'INVALID_COMPANION_LEVEL'});
 }
});

test('actual app accepts full formatted saves only after Dedicated authentication and retains bounded public requests',async()=>{
 const entries=offset=>Array.from({length:64},(_,slot)=>({instanceId:(offset+slot+1).toString(16).padStart(32,'0'),definitionId:'test-small-heal-potion',slot,amount:1}));
 const state={level:1,experience:0,skillpoints:0,moral:0,position:[0,0,0],inventoryState:{capacity:64,entries:entries(0),storageEntries:entries(64),toolbar:Array(10).fill(''),cooldowns:runtimeItemCatalog.map(d=>({definitionId:d.key,untilUtc:9007199254740991}))}};
 normalizePlayState(state);
 const body=JSON.stringify({state},null,'\t');assert(Buffer.byteLength(body)>16384);
 let saves=0;
 const server=createApp({isReady:()=>true,playOptions:{serverAuth:(req,res,next)=>req.get('authorization')==='fixture'?(req.dedicated={serverID:'fixture'},next()):res.status(401).end(),runtime:{assertCurrent:async()=>{}},service:{save:async({body})=>{normalizePlayState(body.state);saves++;return {saved:true};}}}}).listen(0,'127.0.0.1');
 await once(server,'listening');const url=`http://127.0.0.1:${server.address().port}`;
 const send=(path,text,auth)=>fetch(url+path,{method:'PATCH',headers:{'content-type':'application/json',...(auth?{authorization:'fixture'}:{})},body:text});
 try{
  assert.equal((await send('/dedicated/characters/id/state',body,false)).status,401);
  assert.equal((await send('/dedicated/characters/id/state',body,true)).status,200);
  assert.equal(saves,1);
  assert.equal((await send('/dedicated/characters/id/state',JSON.stringify({padding:'x'.repeat(1024*1024)}),true)).status,413);
  assert.equal((await send('/characters',body,false)).status,413);
  assert.equal(saves,1);
 }finally{server.closeAllConnections();await new Promise(resolve=>server.close(resolve));}
});
