import 'dotenv/config';
import { readFile } from 'node:fs/promises';
import mongoose from 'mongoose';
import { readRuntimeConfig } from '../config/runtime.js';
import { SkillDataModel } from '../models/skillSchema.js';
import { runDataMigration } from './lib/dataMigration.js';

try {
  if(process.env.MONGODB_DB_NAME!=='celestabyss_dev')throw new Error('DEVELOPMENT_DATABASE_REQUIRED');
  const args=process.argv.slice(2), file=args.find(a=>!a.startsWith('--'));
  if(!file||args.some(a=>a.startsWith('--')&&!['--check','--apply'].includes(a))||args.includes('--check')&&args.includes('--apply'))throw new Error('USAGE_SPEC_JSON_CHECK_OR_APPLY');
  const spec=JSON.parse(await readFile(file,'utf8'));
  if(spec.collection!=='skills')throw new Error('UNSUPPORTED_MIGRATION_COLLECTION');
  const config=readRuntimeConfig();await mongoose.connect(config.uri,{dbName:config.dbName,autoIndex:false});
  console.log(JSON.stringify(await runDataMigration({...spec,connection:mongoose.connection,model:SkillDataModel,
    backupRoot:'data/migration-backups',apply:args.includes('--apply')})));
} catch(error) {
  const known=/^(MIGRATION_|INVALID_MIGRATION|DEVELOPMENT_|UNSUPPORTED_|USAGE_)/.test(error.message);
  console.error(known?error.message:'Migration failed; connection details omitted.');process.exitCode=1;
} finally {await mongoose.disconnect();}
