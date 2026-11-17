import {characterClassIdentity} from './classIdentity.js';
import mongoose from 'mongoose';
import { PlaySaveReceiptModel } from '../models/playSaveReceiptSchema.js';
import { dedicatedRuntime } from './dedicatedRuntime.js';
import { createHash, randomBytes } from 'node:crypto';
import { PlayTicketModel } from '../models/playTicketSchema.js';
import { PlayAdmissionModel } from '../models/playAdmissionSchema.js';
import { CharDataModel } from '../models/characterSchema.js';
import { UserDataModel } from '../models/userSchema.js';
import { sessionService } from '../security/sessions.js';
import { dedicatedConfiguration } from '../security/dedicated.js';
import { characterError } from './characterPolicy.js';
import { loadCharacterStatProfile } from './characterStats.js';
import { loadCharacterSkills, loadCharacterSkillBonusCatalog, normalizeLearnedSkills } from './characterSkills.js';
import { defaultHudProfile, normalizeHudProfile } from './hudProfile.js';
import { normalizeToolbarSkills } from './toolbarSkills.js';
import { emptyInventoryState, normalizeInventoryState } from './inventoryState.js';
import { trackService } from './pendingWork.js';
import { publicBanReason } from '../security/accountBan.js';
import { runtimeItemCatalog } from './runtimeItems.js';
import { normalizeActiveBuffs } from './buffSkills.js';
import { normalizeSkillCooldowns } from './skillCooldowns.js';
import { normalizeCompanions } from './companionState.js';

const id = value => typeof value === 'string' && /^[a-f\d]{24}$/i.test(value);
const secret = value => typeof value === 'string' && /^[A-Za-z\d_-]{43}$/.test(value);
export const digest = value => createHash('sha256').update(value).digest('hex');
// Ownership ends through final save, fenced restart, or cancellation of an unclaimed admission.
export const inactivePlay = () => ({ 'activePlay.closed': { $ne: false } });

// Scalar gameplay fields and the bounded HUD profile. Inventories/skills stay in their own systems.
export function normalizePlayState(state) {
  if (!state || typeof state !== 'object' || Array.isArray(state)
    || !['experience,level,moral,position,skillpoints', 'currentHealth,currentMana,experience,level,moral,position,skillpoints'].includes(Object.keys(state).filter(key => !['skillCooldowns', 'hudProfile', 'inventoryState', 'learnedSkills', 'toolbarSkills', 'completedSkillQuests', 'activeBuffs','isDead','highestLevel','respawnPoint','unbrokenCooldownRemaining','forgottenSpellTarget','grayWolfCompanionLevel','companions'].includes(key)).sort().join(','))) throw characterError('INVALID_SAVE_STATE', 400);
  const lifecycle = {};
  if ('grayWolfCompanionLevel' in state) {
    const level = state.grayWolfCompanionLevel;
    if (!Number.isInteger(level) || level < 1 || level > 200) throw characterError('INVALID_COMPANION_LEVEL', 400);
    lifecycle.grayWolfCompanionLevel = level;
  }
  if ('skillCooldowns' in state) lifecycle.skillCooldowns = normalizeSkillCooldowns(state.skillCooldowns);
  if('unbrokenCooldownRemaining' in state){if(!Number.isFinite(state.unbrokenCooldownRemaining)||state.unbrokenCooldownRemaining<0||state.unbrokenCooldownRemaining>86400)throw characterError('INVALID_SAVE_STATE',400);lifecycle.unbrokenCooldownRemaining=state.unbrokenCooldownRemaining;}
  if ('highestLevel' in state) {
    if (!Number.isSafeInteger(state.highestLevel) || state.highestLevel < state.level || state.highestLevel > 2147483647) throw characterError('INVALID_SAVE_STATE',400);
    lifecycle.highestLevel=state.highestLevel;
  }
  if ('isDead' in state) {
    if (typeof state.isDead !== 'boolean' || !('currentHealth' in state) || (state.isDead ? state.currentHealth!==0 || (state.activeBuffs?.length??0)>0 : state.currentHealth<=0)) throw characterError('INVALID_SAVE_STATE',400);
    lifecycle.isDead=state.isDead;
  }
  if ('respawnPoint' in state) {
    if (!Array.isArray(state.respawnPoint) || state.respawnPoint.length!==3 || state.respawnPoint.some(n=>typeof n!=='number'||!Number.isFinite(n)||Math.abs(n)>1e8)) throw characterError('INVALID_SAVE_STATE',400);
    lifecycle.respawnPoint=[...state.respawnPoint];
  }
  const hud = 'hudProfile' in state ? { hudProfile: normalizeHudProfile(state.hudProfile) } : {};
  const inventory = 'inventoryState' in state ? { inventoryState: normalizeInventoryState(state.inventoryState) } : {};
  if ('companions' in state) lifecycle.companions = normalizeCompanions(state.companions, inventory.inventoryState);
  else if (inventory.inventoryState) normalizeCompanions([], inventory.inventoryState);
  const ranks = 'learnedSkills' in state ? { learnedSkills: normalizeLearnedSkills(state.learnedSkills) } : {};
  if('forgottenSpellTarget' in state){const n=state.forgottenSpellTarget;if(!Number.isInteger(n)||n<0||n===222||n>263||(n>0&&(!ranks.learnedSkills?.some(r=>r.number===222)||!ranks.learnedSkills?.some(r=>r.number===n))))throw characterError('INVALID_FORGOTTEN_TARGET',400);lifecycle.forgottenSpellTarget=n;}
  const buffs = 'activeBuffs'  in state ? { activeBuffs: normalizeActiveBuffs(state.activeBuffs,ranks.learnedSkills) } : {};
  if(buffs.activeBuffs?.some(b=>b.number===177&&(!(state.unbrokenCooldownRemaining>0)||state.unbrokenCooldownRemaining<b.remainingSeconds)))throw characterError('INVALID_ACTIVE_BUFFS',400);
  const toolbar = 'toolbarSkills' in state ? { toolbarSkills: normalizeToolbarSkills(state.toolbarSkills, ranks.learnedSkills, inventory.inventoryState) } : {};
  const quests = {};
  if ('completedSkillQuests' in state) {
    const value = state.completedSkillQuests;
    if (!Array.isArray(value) || value.length > 2 || new Set(value).size !== value.length
      || value.some(q => !['foundation', 'specialization'].includes(q))
      || (value.includes('foundation') && (state.highestLevel??state.level) < 10)
      || (value.includes('specialization') && ((state.highestLevel??state.level) < 40 || !value.includes('foundation'))))
      throw characterError('INVALID_SKILL_QUESTS', 400);
    quests.completedSkillQuests = [...value].sort();
  }
  const vitals = {};
  if ('currentHealth' in state) {
    for (const key of ['currentHealth', 'currentMana']) {
      if (typeof state[key] !== 'number' || !Number.isFinite(state[key]) || state[key] < 0 || state[key] > 1e12) throw characterError('INVALID_SAVE_STATE', 400);
      vitals[key] = state[key];
    }
  }
  const fields = ['level', 'experience', 'skillpoints', 'moral'];
  if (fields.some(key => !Number.isSafeInteger(state[key])) || state.level < 1 || state.level > 2147483647
    || state.experience < 0 || state.skillpoints < 0 || state.skillpoints > 2147483647
    || state.moral < -2147483648 || state.moral > 2147483647) throw characterError('INVALID_SAVE_STATE', 400);
  if (!Array.isArray(state.position) || state.position.length !== 3
    || state.position.some(n => typeof n !== 'number' || !Number.isFinite(n) || Math.abs(n) > 1e8)) throw characterError('INVALID_SAVE_STATE', 400);
  return { level: state.level, experience: state.experience, skillpoints: state.skillpoints,
    moral: state.moral, position: state.position.join(','), ...vitals, ...hud, ...inventory, ...ranks, ...toolbar, ...quests, ...buffs, ...lifecycle };
}

export function createPlayService({ tickets = PlayTicketModel, characters = CharDataModel, users = UserDataModel,
  receipts = PlaySaveReceiptModel, admissions = PlayAdmissionModel, runtime = dedicatedRuntime,
  transaction = work => mongoose.connection.transaction(work, { readConcern: { level: 'snapshot' }, writeConcern: { w: 'majority', j: true, wtimeout: 5000 } }),
  sessions = sessionService, configuration = () => dedicatedConfiguration(), now = () => new Date(),
  newSecret = () => randomBytes(32).toString('base64url'), loadStats = loadCharacterStatProfile, loadSkills = loadCharacterSkills } = {}) {
  return trackService({
    issue: async ({ accountID, sessionID, characterID }) => {
      const config = configuration();
      if (!config) throw characterError('DEDICATED_NOT_CONFIGURED', 503);
      if (!id(characterID)) throw characterError('INVALID_CHARACTER_ID', 400);
      if (!await characters.exists({ _id: characterID, accountID })) throw characterError('CHARACTER_NOT_FOUND', 404);
      const ticket = newSecret(), expiresAt = new Date(now().getTime() + 60000);
      await tickets.findOneAndUpdate({ _id: `${accountID}:${characterID}` }, { $set: {
        ticketHash: digest(ticket), accountID, sessionID, characterID, serverID: config.serverID, expiresAt,
      } }, { upsert: true });
      return { ticket, expiresAt: expiresAt.toISOString(), serverAddress: config.address, characterID };
    },
    admit: async ({ serverID, instanceID, ticket }) => {
      if (!secret(ticket)) throw characterError('INVALID_PLAY_TICKET', 401);
      return transaction(async session => {
        const admissionHash = digest(ticket);
        const admission = await admissions.findOneAndUpdate({ _id: admissionHash, serverID, instanceID },
          { $setOnInsert: { aborted: false, expiresAt: new Date(now().getTime() + 86400000) } },
          { upsert: true, new: true, session });
        if (admission.aborted) throw characterError('ADMISSION_CANCELLED', 409);
        const consumed = await tickets.findOneAndDelete({ ticketHash: admissionHash, serverID, expiresAt: { $gt: now() } }, { session });
        if (!consumed) throw characterError('INVALID_PLAY_TICKET', 401);
        const { accountID, sessionID, characterID } = consumed;
        const account = await users.findById(accountID).select('_id isBanned banReason');
        if (account?.isBanned) throw Object.assign(characterError('ACCOUNT_BANNED', 403), { reason: publicBanReason(account) });
        if (!account || !await sessions.active(sessionID, accountID)) throw characterError('INVALID_SESSION', 401);
        await runtime.admit({ serverID, instanceID, session });
        const playSessionId = newSecret(), expiresAt = new Date(now().getTime() + 120000);
        const character = await characters.findOneAndUpdate({ _id: characterID, accountID, ...inactivePlay() }, { $set: {
          activePlay: { leaseHash: digest(playSessionId), admissionHash, serverID, instanceID, sessionID, expiresAt, sequence: 0, closed: false },
        } }, { new: true, session }).select('+activePlay').populate('skills').populate('inventory');
        if (!character) throw characterError('CHARACTER_IN_USE_OR_UNAVAILABLE', 409);
        const document = character.toObject ? character.toObject() : { ...character };
        // Skills, points, vitals and inventory now come from the same locked snapshot.
        const [statProfile, skillCatalog] = await Promise.all([loadStats(document), loadSkills(document,{includeFuture:true})]);
        delete document.activePlay;
        document.classProgression=characterClassIdentity(document);
        document.hudProfile = document.hudProfile ? normalizeHudProfile(document.hudProfile) : defaultHudProfile();
        document.inventoryState = document.inventoryState ? normalizeInventoryState(document.inventoryState, { upgradeLegacy: true }) : emptyInventoryState();
        const legacyWolf = document.grayWolfCompanionLevel > 0 ? [{
          id: digest('legacy-gray-wolf:' + characterID).slice(0,32), variant: 'world-gray-wolf',
          level: 1, experience: 0, skillpoints: 0, formationSlot: 0,
        }] : [];
        document.companions = normalizeCompanions(document.companions ?? legacyWolf, document.inventoryState);
        document.toolbarSkills = normalizeToolbarSkills(document.toolbarSkills ?? [], document.learnedSkills ?? [], document.inventoryState);
        return { playSessionId, sequence: 0, leaseExpiresAt: expiresAt.toISOString(), character: document, statProfile, skillCatalog, skillBonusCatalog:await loadCharacterSkillBonusCatalog(document), itemCatalog: runtimeItemCatalog };
      });
    },
    abortAdmission: async ({ serverID, instanceID, ticket }) => {
      if (!secret(ticket)) throw characterError('INVALID_PLAY_TICKET', 401);
      return transaction(async session => {
        const admissionHash = digest(ticket);
        // The same document is written by admit. A racing transaction retries
        // and observes cancellation, even when abort arrived before admission.
        await admissions.findOneAndUpdate({ _id: admissionHash, serverID, instanceID },
          { $set: { aborted: true }, $setOnInsert: { expiresAt: new Date(now().getTime() + 86400000) } },
          { upsert: true, new: true, session });
        await characters.updateOne({ 'activePlay.admissionHash': admissionHash,
          'activePlay.serverID': serverID, 'activePlay.instanceID': instanceID,
          'activePlay.sequence': 0, 'activePlay.closed': false },
          { $set: { 'activePlay.closed': true } }, { session });
        return { cancelled: true };
      });
    },
    save: async ({ serverID, characterID, body }) => {
      if (!id(characterID) || !body || !secret(body.playSessionId) || typeof body.saveId !== 'string'
        || !/^[A-Za-z\d-]{16,64}$/.test(body.saveId) || !Number.isSafeInteger(body.sequence) || body.sequence < 1 || body.sequence > 2147483647
        || typeof body.release !== 'boolean' || Object.keys(body).sort().join(',') !== 'playSessionId,release,saveId,sequence,state') throw characterError('INVALID_SAVE_REQUEST', 400);
      const state = normalizePlayState(body.state);
      const hash = digest(JSON.stringify({ sequence: body.sequence, saveId: body.saveId, release: body.release, state }));
      const lease = { _id: characterID, 'activePlay.serverID': serverID, 'activePlay.leaseHash': digest(body.playSessionId) };
      // Same id + same content is safe to retry, including an acknowledgement lost during final release.
      const run = body.release ? transaction : work => work(null);
      return run(async session => {
        const receipt = { _id: digest(body.playSessionId), serverID, characterID, saveId: body.saveId, hash, sequence: body.sequence };
        if (body.release && await receipts.exists(receipt, { session }))
          return { saved: true, sequence: body.sequence, released: true };
        const repeated = await characters.exists({ ...lease, 'activePlay.lastSaveId': body.saveId, 'activePlay.lastSaveHash': hash, 'activePlay.sequence': body.sequence }, { session });
        if (repeated) return { saved: true, sequence: body.sequence, released: body.release };
        const time = now();
        const updated = await characters.findOneAndUpdate({ ...lease, 'activePlay.closed': false,
          'activePlay.sequence': body.sequence - 1 }, { $set: {
          ...state, lastSavedAt: time, 'activePlay.sequence': body.sequence,
          'activePlay.lastSaveId': body.saveId, 'activePlay.lastSaveHash': hash, 'activePlay.closed': body.release,
          'activePlay.expiresAt': new Date(time.getTime() + (body.release ? 0 : 120000)),
        } }, { new: true, session, ...(!session ? { writeConcern: { w: 'majority', j: true, wtimeout: 5000 } } : {}) });
        if (updated) {
          if (body.release) await receipts.updateOne({ _id: receipt._id }, { $set: { ...receipt, expiresAt: new Date(time.getTime() + 86400000) } }, { upsert: true, session });
          return { saved: true, sequence: body.sequence, released: body.release };
        }
        // Concurrent identical retries may both miss the first read before one commits.
        if (await characters.exists({ ...lease, 'activePlay.lastSaveId': body.saveId, 'activePlay.lastSaveHash': hash, 'activePlay.sequence': body.sequence }, { session })) return { saved: true, sequence: body.sequence, released: body.release };
        throw characterError('PLAY_SESSION_CONFLICT_OR_EXPIRED', 409);
      });
    },
  });
}
export const playService = createPlayService();
