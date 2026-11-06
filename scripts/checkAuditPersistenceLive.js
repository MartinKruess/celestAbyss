import 'dotenv/config';
import assert from 'node:assert/strict';
import { randomBytes } from 'node:crypto';
import { readFile, writeFile, unlink } from 'node:fs/promises';
import mongoose from 'mongoose';
import { readRuntimeConfig } from '../config/runtime.js';
import { hashPassword } from '../security/passwords.js';
import { UserDataModel } from '../models/userSchema.js';
import { CharDataModel } from '../models/characterSchema.js';
import { SessionModel } from '../models/sessionSchema.js';
import { PlayTicketModel } from '../models/playTicketSchema.js';
import { PlayAdmissionModel } from '../models/playAdmissionSchema.js';
import { PlaySaveReceiptModel } from '../models/playSaveReceiptSchema.js';

const mode=process.argv[2],metaFile='tmp/audit-live-fixture.json',accountFile='tmp/audit-live-account.json',charactersFile='tmp/audit-live-characters.json';
try {
  if(process.env.MONGODB_DB_NAME!=='celestabyss_dev'||!['setup','verify','cleanup'].includes(mode))throw new Error('Invalid fixture mode/database');
  const config=readRuntimeConfig();await mongoose.connect(config.uri,{dbName:config.dbName,autoIndex:false});
  if(mode==='setup') {
    const tag=randomBytes(6).toString('hex'),username='audit'+tag,password=randomBytes(24).toString('base64url');
    const accountID=new mongoose.Types.ObjectId(),characterID=new mongoose.Types.ObjectId();
    const now=Date.now()/1000,untilUtc=now+3600;
    // Record exact owned identities before any database write so cleanup remains possible.
    await writeFile(metaFile,JSON.stringify({accountID,characterID,username,untilUtc}),{flag:'wx'});
    await UserDataModel.create({_id:accountID,username,email:username+'@example.invalid',password:await hashPassword(password),characters:[characterID]});
    await CharDataModel.create({_id:characterID,accountID:String(accountID),charName:'Audit'+tag,class:'Druide',race:'Aurora',level:100,highestLevel:100,position:'0,0,0',
      learnedSkills:[{number:6,level:1},{number:29,level:1},{number:222,level:1}],forgottenSpellTarget:29,
      activeBuffs:[{number:6,level:1,bonusLevels:1,remainingSeconds:22.5}],
      skillCooldowns:[{number:6,duration:3600,startsAtUtc:now,untilUtc}]});
    await writeFile(accountFile,JSON.stringify({username,password}),{flag:'wx'});
    await writeFile(charactersFile,JSON.stringify([{name:'Audit'+tag,classKey:'druid'}]),{flag:'wx'});
    console.log('Isolated live account and druid fixture created; credentials stored only in temporary local file.');
  } else {
    const meta=JSON.parse(await readFile(metaFile,'utf8'));
    assert.match(meta.username,/^audit[a-f0-9]{12}$/);
    const account=await UserDataModel.findOne({_id:meta.accountID,username:meta.username,email:meta.username+'@example.invalid'});
    if(!account)throw new Error('Fixture identity mismatch');
    const character=await CharDataModel.findOne({_id:meta.characterID,accountID:meta.accountID}).select('+activePlay').lean();
    if(mode==='verify') {
      assert.equal(character.activePlay?.closed,true);assert.ok(character.lastSavedAt);
      assert.equal(character.forgottenSpellTarget,29);
      const buff=character.activeBuffs.find(b=>b.number===6);assert.ok(buff);assert.equal(buff.bonusLevels,1);assert.ok(buff.remainingSeconds>0&&buff.remainingSeconds<22.5);
      const cooldown=character.skillCooldowns.find(c=>c.number===6);assert.ok(cooldown);assert.ok(Math.abs(cooldown.untilUtc-meta.untilUtc)<.1);assert.ok(cooldown.untilUtc>Date.now()/1000);
      meta.admissionHashes=[...new Set([...(meta.admissionHashes??[]),character.activePlay.admissionHash].filter(Boolean))];
      await writeFile(metaFile,JSON.stringify(meta));
      console.log('PASS: normal dedicated entry and final save retain boosted buff after target switch and preserve cooldown expiry without resetting it.');
    } else {
      if(character?.activePlay?.closed===false)throw new Error('Fixture still participating');
      await PlayAdmissionModel.deleteMany({_id:{$in:[...(meta.admissionHashes??[]),character?.activePlay?.admissionHash].filter(Boolean)}});
      await PlaySaveReceiptModel.deleteMany({characterID:meta.characterID});
      await PlayTicketModel.deleteMany({accountID:meta.accountID});await SessionModel.deleteMany({accountID:meta.accountID});
      await CharDataModel.deleteOne({_id:meta.characterID,accountID:meta.accountID});
      await UserDataModel.deleteOne({_id:meta.accountID,username:meta.username});
      for(const file of [accountFile,charactersFile,metaFile])try{await unlink(file);}catch(error){if(error.code!=='ENOENT')throw error;}
      console.log('Temporary live account, character, sessions and credential files removed.');
    }
  }
} catch(error) {console.error(`Isolated live persistence check failed (${error.name}); credentials omitted.`);process.exitCode=1;}
finally {await mongoose.disconnect();}
