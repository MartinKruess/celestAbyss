import 'dotenv/config';
import fs from 'node:fs/promises';
import mongoose from 'mongoose';
import assert from 'node:assert/strict';
import { ClassTemplateModel } from '../models/classTemplateSchema.js';
import { buildCharacterStatProfile } from '../services/characterStats.js';

try {
  assert.equal(process.env.MONGODB_DB_NAME, 'celestabyss_dev');
  await mongoose.connect(process.env.DB_MONGO_URL || process.env.MONGODB_URI, { dbName: process.env.MONGODB_DB_NAME, autoIndex: false, serverSelectionTimeoutMS: 10000 });
  const before = await ClassTemplateModel.find({}).lean();
  assert.equal(before.length, 13);
  const model = JSON.parse(await fs.readFile('data/balancing/attribute-model.json', 'utf8'));
  const backup = `tmp/vitality-regeneration-${Date.now()}.json`;
  await fs.writeFile(backup, JSON.stringify({ model, classes: before }, null, 2));
  const change = rules => {
    const rule = rules.find(r => r.attribute === 'vitality' && r.target === 'healthRegen');
    assert.ok(rule); assert.ok(rule.amountPerPoint === 4 || rule.amountPerPoint === 0.9);
    rule.amountPerPoint = 0.9;
  };
  change(model.conversions);
  const local = JSON.parse(await fs.readFile('data/class-templates.json', 'utf8'));
  for (const previous of before) {
    const next = structuredClone(previous.statConversions);
    change(next.defaults.conversions);
    await new ClassTemplateModel({ ...previous, statConversions: next }).validate();
    const result = await ClassTemplateModel.collection.updateOne({ _id: previous._id, statConversions: previous.statConversions }, { $set: { statConversions: next } });
    assert.equal(result.matchedCount, 1);
    const after = await ClassTemplateModel.findById(previous._id).lean();
    assert.deepEqual(after.statConversions, next);
    assert.deepEqual(after.regeneration, previous.regeneration);
    assert.deepEqual(after.statFoundation, previous.statFoundation);
    const oldProfile = buildCharacterStatProfile(previous, 1), profile = buildCharacterStatProfile(after, 1);
    for (const rule of profile.conversions) {
      const old = oldProfile.conversions.find(r => r.attribute === rule.attribute && r.target === rule.target);
      assert.ok(Math.abs(rule.factor - (rule.attribute === 'vitality' && rule.target === 'healthRegen' ? old.factor * 0.9 / 4 : old.factor)) < 1e-9);
    }
    local.find(c => c.key === previous.key).statConversions = after.statConversions;
  }
  const baseline = JSON.parse(await fs.readFile('data/balancing/class-baselines.json', 'utf8'));
  for (const row of baseline.classes) row.statConversions = local.find(c => c.key === row.key).statConversions;
  for (const [path, value] of [['data/balancing/attribute-model.json', model], ['data/class-templates.json', local], ['data/balancing/class-baselines.json', baseline]]) await fs.writeFile(path, JSON.stringify(value, null, 2) + '\n');
  console.log('Verified 13 classes: Vitality HP regeneration 0.9 base, Gladiator 0.945, Knight 0.99 per tick. Other conversions, base regeneration and timing unchanged. Backup: ' + backup);
} catch (error) {
  console.error('Vitality regeneration update failed (' + error.name + '); credentials omitted.'); process.exitCode = 1;
} finally { await mongoose.disconnect(); }
