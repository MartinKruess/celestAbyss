// Isolated HTTP contract fixture: no MongoDB, real credentials, game or external services.
import http from 'node:http';
import assert from 'node:assert/strict';
import { writeFileSync, readFileSync } from 'node:fs';
import { buildCharacterStatProfile } from '../services/characterStats.js';
const templates = JSON.parse(readFileSync(new URL('../data/class-templates.json', import.meta.url), 'utf8'));
const statProfile = buildCharacterStatProfile(templates.find(t => t.key === 'hunter'), 1);

const character = { _id: '0123456789abcdef01234567', charName: 'FixtureHero', class: 'Hunter', race: 'Elf', server: 'Asgard', level: 1 };
let roster = [], loginCount = 0, calls = 0, failures = [];
let token = 'fixture-access', refreshToken = 'fixture-refresh';
const playTicket = 't'.repeat(43), playLease = 'l'.repeat(43);
let playing = false, released = false, saveSequence = 0, lastSave, lostAcknowledgement = false;
let checks=0,leaveAttempts=0,finalAttempts=0,revoked=false,admissions=0,abortAttempts=0;
const session = () => ({ token, tokenType: 'Bearer', expiresIn: 900, refreshToken,
  refreshExpiresAt: '2035-01-01T00:00:00Z' });
const server = http.createServer(async (req, res) => {
  if (req.url === '/fixture-report') {
    res.setHeader('Content-Type', 'application/json');
    return res.end(JSON.stringify({ calls, failures, rosterCount: roster.length, released, saveSequence }));
  }
  calls++;
  const reply = (status, body) => { res.writeHead(status, { 'Content-Type': 'application/json' }); res.end(body === undefined ? undefined : JSON.stringify(body)); };
  try {
    const chunks = [];
    for await (const chunk of req) chunks.push(chunk);
    const text = Buffer.concat(chunks).toString();
    const body = text ? JSON.parse(text) : {};
    if (req.url.startsWith('/dedicated/')) {
      assert.equal(req.headers.authorization, 'Bearer fixture-dedicated-service-key-123456789');
      assert.equal(req.headers['x-celest-instance'],'00000000-0000-4000-8000-000000000001');
      if (req.url === '/dedicated/admit/abort') {
        assert.equal(req.method,'POST');assert.deepEqual(body,{ticket:playTicket});
        if(++abortAttempts===1)return reply(503,{error:'SERVICE_UNAVAILABLE'});
        return reply(200,{cancelled:true});
      }
      if (req.url === '/dedicated/admit') {
        admissions++;
        assert.equal(req.method, 'POST'); assert.deepEqual(body, { ticket: playTicket });
        if(admissions===3){res.destroy();return;}
        if(admissions===4)return reply(200,{malformed:true});
        return reply(200, { playSessionId: playLease, sequence: 0, statProfile, skillCatalog: [{ number: 1, name: 'Fixture Skill', type: 'skill', description: 'Read only', maximumLevel: 3, minimumCharacterLevel: 1, firstPointCost: 10, learnedLevel: 0, learnedLevelKnown: false }], leaseExpiresAt: '2035-01-01T00:00:00Z',
          character: { ...character, experience: 25, skillpoints: 3, moral: -2, position: '12,34,56' } });
      }
      if (req.url === '/dedicated/sessions/check') {
        assert.equal(req.method,'POST');assert.deepEqual(body,{leases:[{characterID:character._id,playSessionId:playLease}]});
        const banned=++checks>1;
        return reply(200,{sessions:[{characterID:character._id,allowed:!banned,code:banned?'ACCOUNT_BANNED':'',reason:banned?'Fixture ban reason':''}]});
      }
      if (req.url === `/dedicated/characters/${character._id}/leave`) {
        assert.equal(req.method,'POST');assert.deepEqual(body,{playSessionId:playLease,logout:true});
        if (++leaveAttempts===1) return reply(503,{error:'SERVICE_UNAVAILABLE'});
        revoked=true;roster=[];return reply(200,{ended:true,loggedOut:true});
      }
      assert.equal(req.url, `/dedicated/characters/${character._id}/state`); assert.equal(req.method, 'PATCH');
      if(admissions===2) return reply(413,{error:'PAYLOAD_TOO_LARGE'});
      assert.equal(body.playSessionId, playLease);
      assert.deepEqual(Object.keys(body).sort(), ['playSessionId', 'release', 'saveId', 'sequence', 'state']);
      assert.deepEqual(body.state, { position: [100, 200, 300], level: 1, experience: body.sequence===1?25:88, skillpoints: 3, moral: -2, currentHealth: 18.5, currentMana: 3.25,
        hudProfile: { fastSettings: { toolbar: { mode: 0, isLocked: false } }, settings: {} },
        inventoryState: { capacity: 64, entries: [], storageEntries: [], gold: 0, storageGold: 0, cooldowns: [], toolbar: Array(10).fill('') }, learnedSkills: [], toolbarSkills: [],
        activeBuffs: [], skillCooldowns: [], completedSkillQuests: [], highestLevel: 1, isDead: false, forgottenSpellTarget: 0, unbrokenCooldownRemaining: 0 });
      if (body.sequence === saveSequence) assert.deepEqual(body, lastSave, 'Recovery must resend exactly the unacknowledged save');
      else { assert.equal(body.sequence, saveSequence + 1); saveSequence++; lastSave = body; }
      released = body.release;
      if (body.release) {
        assert.equal(revoked,true,'Server revokes login before releasing character ownership');
        if (++finalAttempts===1) return reply(503,{error:'SERVICE_UNAVAILABLE'});
      }
      if (!lostAcknowledgement) { lostAcknowledgement = true; res.destroy(); return; }
      return reply(200, { saved: true, sequence: saveSequence, released });
    }
    if (req.url === '/user/login') {
      assert.equal(req.method, 'POST');
      assert.ok(['fixture-user', 'play-fixture-user'].includes(body.username));
      assert.deepEqual(Object.keys(body).sort(), ['password', 'username']);
      if (body.password !== 'fixture-password') return reply(401, { error: 'INVALID_CREDENTIALS' });
      if (body.username === 'play-fixture-user') { playing = true; roster = [character]; token = 'play-fixture-access'; }
      else if (loginCount++) return reply(200, { token: 'malformed-fixture' });
      return reply(200, { ...session(), userData: { _id: 'fixture-account', username: body.username, language: 'de', maxChars: 6 } });
    }
    if (req.url === '/user/refresh') {
      assert.equal(req.method, 'POST');
      assert.deepEqual(body, { refreshToken });
      token = 'fixture-access-rotated'; refreshToken = 'fixture-refresh-rotated';
      return reply(200, session());
    }
    assert.equal(req.headers.authorization, `Bearer ${token}`);
    if (req.url === '/user/logout') { assert.equal(req.method, 'POST'); assert.equal(text, ''); if (playing) { assert.equal(released, true, 'Logout must follow the final server save'); roster = []; } return reply(204); }
    if (req.url === '/characters' && req.method === 'GET') { assert.equal(text, ''); return reply(200, { characters: roster, classes: ['Hunter'] }); }
    if (req.url === `/characters/${character._id}/play`) {
      assert.equal(req.method, 'POST'); assert.equal(text, '');
      return reply(200, { ticket: playTicket, expiresAt: '2035-01-01T00:00:00Z', serverAddress: '127.0.0.1:7777', characterID: character._id });
    }
    if (req.url === '/characters' && req.method === 'POST') {
      assert.deepEqual(body, { charName: 'FixtureHero', class: 'Hunter' });
      roster = [character]; return reply(201, { characterID: character._id, userData: { characters: roster } });
    }
    assert.equal(req.url, `/characters/${character._id}`);
    assert.equal(text, '');
    if (req.method === 'GET') return reply(200, { ...character, inventory: [], skills: [], experience: 0, position: '0,0,0' });
    assert.equal(req.method, 'DELETE'); roster = [];
    return reply(200, { userData: { characters: [] } });
  } catch (error) {
    failures.push(error.message);
    reply(500, { error: 'FIXTURE_CONTRACT_FAILURE' });
  }
});
server.listen(0, '127.0.0.1', () => {
  const port = server.address().port;
  writeFileSync(process.argv[2], String(port));
  console.log(`Synthetic fixture ready on 127.0.0.1:${port}`);
});
