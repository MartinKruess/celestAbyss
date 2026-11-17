import mongoose from 'mongoose';

// Serializes a late admission commit with cancellation after a lost response.
// Only hashes are persisted; neither tickets nor lease secrets are stored here.
const schema = new mongoose.Schema({
  _id: String,
  serverID: { type: String, required: true },
  instanceID: String,
  aborted: { type: Boolean, required: true },
  expiresAt: { type: Date, required: true },
});
schema.index({ expiresAt: 1 }, { expireAfterSeconds: 0 });
export const PlayAdmissionModel = mongoose.model('playAdmissions', schema);
