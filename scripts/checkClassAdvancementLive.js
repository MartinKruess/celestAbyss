import 'dotenv/config';
import assert from 'node:assert/strict';
import {randomBytes} from 'node:crypto';
import {readFile,writeFile,unlink} from 'node:fs/promises';
import mongoose from 'mongoose';
import {readRuntimeConfig} from '../config/runtime.js';
import {hashPassword} from '../security/passwords.js';
import {UserDataModel} from '../models/userSchema.js';
import {CharDataModel} from '../models/characterSchema.js';
import {SessionModel} from '../models/sessionSchema.js';
import {PlayTicketModel} from '../models/playTicketSchema.js';
import {PlayAdmissionModel} from '../models/playAdmissionSchema.js';
import {PlaySaveReceiptModel} from '../models/playSaveReceiptSchema.js';
import {loadCharacterSkills} from '../services/characterSkills.js';
import {characterClassIdentity} from '../services/classIdentity.js';
const mode=process.argv[2],prefix='tmp/class-live-',metaFile=prefix+'fixture.json';
try {
  if(process.env.MONGODB_DB_NAME!=='celestabyss_dev'||!['setup','verify','cleanup'].includes(mode))throw new Error('Invalid fixture mode/database');
  const config=readRuntimeConfig();await mongoose.connect(config.uri,{dbName:config.dbName,autoIndex:false});
  if(mode==='setup'){
    const tag=randomBytes(6).toString('hex'),username='classaudit'+tag,password=randomBytes(24).toString('base64url');
    const accountID=new mongoose.Types.ObjectId();
    const cases=[{level:40,highestLevel:40,advanced:false},{level:40,highestLevel:40,advanced:true},{level:59,highestLevel:59,advanced:true},{level:60,highestLevel:60,advanced:true},{level:39,highestLevel:60,advanced:true}];
    const ids=cases.map(()=>new mongoose.Types.ObjectId());
    await writeFile(metaFile,JSON.stringify({accountID,username,ids}),{flag:'wx'});
    await UserDataModel.create({_id:accountID,username,email:username+'@example.invalid',password:await hashPassword(password),characters:ids});
    const entries=[];
    for(const [index,c] of cases.entries()){
      const character=await CharDataModel.create({_id:ids[index],accountID:String(accountID),charName:'Class'+index+tag,class:'Healer',race:'Aurora',level:c.level,highestLevel:c.highestLevel,position:'0,0,0',completedSkillQuests:c.advanced?['foundation','specialization']:['foundation']});
      const skills=await loadCharacterSkills(character,{includeUndiscovered:true});
      const late=skills.filter(s=>s.minimumCharacterLevel>=40);
      assert.ok(late.some(s=>s.minimumCharacterLevel===60));
      entries.push({name:character.charName,classKey:'healer',expectedAdvanced:c.advanced,
        visibleSkillNumbers:late.filter(s=>c.advanced&&s.minimumCharacterLevel<=c.highestLevel).map(s=>s.number),
        hiddenSkillNumbers:late.filter(s=>!c.advanced||s.minimumCharacterLevel>c.highestLevel).map(s=>s.number)});
    }
    await writeFile(prefix+'account.json',JSON.stringify({username,password}),{flag:'wx'});
    await writeFile(prefix+'characters.json',JSON.stringify(entries),{flag:'wx'});
    console.log('Five isolated class advancement fixtures created; credentials kept in temporary file.');
  }else{
    const meta=JSON.parse(await readFile(metaFile,'utf8'));assert.match(meta.username,/^classaudit[a-f0-9]{12}$/);
    assert.ok(await UserDataModel.exists({_id:meta.accountID,username:meta.username,email:meta.username+'@example.invalid'}));
    const characters=await CharDataModel.find({_id:{$in:meta.ids},accountID:meta.accountID}).select('+activePlay').lean();
    assert.ok(characters.every(c=>c.activePlay?.closed!==false),'Fixture still participating');
    if(mode==='verify'){
      assert.equal(characters.length,5);
      for(const c of characters){assert.ok(c.lastSavedAt);assert.equal(c.activePlay?.closed,true);assert.equal(characterClassIdentity(c).stage,c.charName.startsWith('Class0')?'base':'advanced');}
      console.log('PASS: five normal entries saved, advancement retained independently of current level.');
    }else{
      await PlayAdmissionModel.deleteMany({_id:{$in:characters.map(c=>c.activePlay?.admissionHash).filter(Boolean)}});
      await PlaySaveReceiptModel.deleteMany({characterID:{$in:meta.ids}});
      await PlayTicketModel.deleteMany({accountID:meta.accountID});await SessionModel.deleteMany({accountID:meta.accountID});
      await CharDataModel.deleteMany({_id:{$in:meta.ids},accountID:meta.accountID});
      await UserDataModel.deleteOne({_id:meta.accountID,username:meta.username});
      for(const path of [metaFile,prefix+'account.json',prefix+'characters.json'])try{await unlink(path);}catch(e){if(e.code!=='ENOENT')throw e;}
      console.log('Isolated class fixtures and credentials removed.');
    }
  }
}catch(error){console.error(`Class live check failed (${error.name}); credentials omitted.`);process.exitCode=1;}
finally{await mongoose.disconnect();}
