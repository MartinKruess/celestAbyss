import test from 'node:test';
import assert from 'node:assert/strict';
import {gzipSync} from 'node:zlib';
import {once} from 'node:events';
import {createApp} from '../app.js';

test('malformed compressed public JSON request does not terminate backend', async () => {
  const server=createApp({isReady:()=>true}).listen(0,'127.0.0.1');
  await once(server,'listening');
  const base=`http://127.0.0.1:${server.address().port}`;
  try {
    // No account, external endpoint or database is involved.
    await fetch(base+'/nonexistent-audit-route',{method:'POST',headers:{'content-type':'application/json','content-encoding':'gzip'},
      body:Buffer.concat([gzipSync('{}'),Buffer.from('invalid-trailing-frame')])});
    await new Promise(resolve=>setTimeout(resolve,50));
    assert.equal((await fetch(base+'/health/live')).status,200);
  } finally {await new Promise(resolve=>{server.close(resolve);server.closeAllConnections();});}
});
