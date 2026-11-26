import mongoose, { Schema } from 'mongoose';
import { runtimeItemCatalog } from '../services/runtimeItems.js';

const runtimeEntrySchema = new Schema({
    instanceId: { type: String, required: true },
    definitionId: { type: String, enum: runtimeItemCatalog.map(item => item.key), required: true },
    slot: { type: Number, min: 0, max: 63, required: true },
    amount: { type: Number, min: 1, max: 1000000, default: undefined },
}, { _id: false });

const string = {
    type: String,
}

const number = {
    type: Number,
    default: 0,
}

const toolbarSettingsSchema = new Schema({
    mode: { type: Number, min: 0, max: 3, default: 0 },
    isLocked: { type: Boolean, default: false },
}, { _id: false });
const hudProfileSchema = new Schema({
    fastSettings: { type: new Schema({
        toolbar: { type: toolbarSettingsSchema, default: () => ({}) },
    }, { _id: false }), default: () => ({}) },
    settings: { type: new Schema({}, { _id: false }), default: () => ({}) },
}, { _id: false, minimize: false });

const characterSchema = mongoose.Schema({
    accountID: {
        type: String,
        required: true,
    },
    charName: {
        type: String,
        required: true,
        unique: true,
    },
    class: {
        type: String,
        required: true,
    },
    race: {
        type: String,
        required: true,
    },
    server: {
        type: String,
        default: "Asgard",
        required: true,
    },
    level: {
        type: Number,
        default: 1,
    },
    experience: number,
    isDead: { type: Boolean, default: false },
    highestLevel: { type: Number, min: 1 },
    respawnPoint: { type: [Number], default: undefined },
    skillpoints: {
        type: Number,
        default: 0,
    },
    skills: [{
        type: Schema.Types.ObjectId,
        ref: 'skills'
    }],
    completedSkillQuests: { type: [{ type: String, enum: ['foundation', 'specialization'] }], default: () => [] },
    forgottenSpellTarget:{type:Number,min:0,max:263,default:0},
    unbrokenCooldownRemaining:{type:Number,min:0,max:86400,default:0},
    skillCooldowns: { type: [new Schema({
        number: {type:Number,required:true}, duration: {type:Number,required:true},
        startsAtUtc: {type:Number,required:true}, untilUtc: {type:Number,required:true},
    }, {_id:false})], default: () => [] },
    activeBuffs: { type: [new Schema({
        bonusLevels: { type: Number, min: 0, max: 1 },
        number: { type: Number, min: 1, max: 263, required: true },
        level: { type: Number, min: 1, max: 1000, required: true },
        remainingSeconds: { type: Number, min: 0, max: 86400, required: true },
        stealthDelayRemaining:{type:Number,min:0,max:10},
        stealthRevealRemaining:{type:Number,min:0,max:1},
        shieldRemaining:{type:Number,min:0,max:1e12},
        shieldSupport:Boolean,
        rolledDamage: {type:Number,min:0,max:1e9},
        exchangedVitality: {type:Number,min:0,max:1e9},
    }, { _id: false })], default: () => [] },
    toolbarSkills: { type: [new Schema({
        bar: { type: Number, min: 0, max: 3, required: true },
        index: { type: Number, min: 0, max: 9, required: true },
        number: { type: Number, min: 1, required: true },
    }, { _id: false })], default: () => [] },
    learnedSkills: { type: [new Schema({
        number: { type: Number, required: true, min: 1 },
        level: { type: Number, required: true, min: 1, max: 1000 },
    }, { _id: false })], default: () => [] },
    inventory: [{
        type: Schema.Types.ObjectId,
        ref: 'inventorys'
    }],
    titels: {
        type: Array
    },
    tribe: string,
    moral: {
        type: Number,
        default: 0
    },
    position: {
        type: String,
        default: "0,0,0",
    },
    lastSavedAt: Date,
    hudProfile: { type: hudProfileSchema, default: () => ({}) },
    // New server-authoritative runtime bag. Legacy inventory references remain intact.
    inventoryState: { type: new Schema({
        capacity: { type: Number, default: 64, min: 64, max: 64 },
        entries: { type: [runtimeEntrySchema], default: () => [] },
        storageEntries: { type: [runtimeEntrySchema], default: undefined },
        gold: { type: Number, min: 0, default: undefined },
        storageGold: { type: Number, min: 0, default: undefined },
        bronzeRemainder: { type: Number, min: 0, max: 9999, default: undefined },
        storageSilver: { type: Number, min: 0, max: 99, default: undefined },
        cooldowns: { type: [new Schema({definitionId:{type:String,required:true},untilUtc:{type:Number,min:0,required:true}}, {_id:false})], default: undefined },
        toolbar: { type: [String], default: () => Array(10).fill('') },
    }, { _id: false }), default: () => ({}) },
    currentHealth: { type: Number, min: 0 },
    grayWolfCompanionLevel: { type: Number, min: 1, max: 200 },
    companions: { type: [new Schema({
        id: {type: String, required: true},
        variant: {type: String, required: true},
        name: {type: String, minlength: 3, maxlength: 20, match: /^[\p{L}\p{N}_-]{3,20}$/u},
        level: {type: Number, min: 1, max: 200, required: true},
        experience: {type: Number, min: 0, required: true},
        skillpoints: {type: Number, min: 0, required: true},
        formationSlot: {type: Number, min: -1, max: 2, required: true},
        summoned: {type: Boolean},
        trust: {type: Number, min: 0, max: 100},
        care: {type: new Schema({
            version: {type: Number, enum: [1], required: true},
            kills: {type: Number, min: 0, max: 200, required: true},
            feedings: {type: Number, min: 0, max: 25, required: true},
            hungerMilliseconds: {type: Number, min: 0, max: 3600000, required: true},
            legacyTrust: {type: Number, min: 0, max: 100, required: true},
            diet: {type: Number, min: 0, max: 3, required: true},
            berries: {type: Number, min: 0, max: 4, required: true},
            iron: {type: Number, min: 0, max: 4, required: true},
            poison: {type: Number, min: 0, max: 4, required: true},
            evolution: {type: Number, min: 0, max: 3, required: true},
        }, {_id: false}), default: undefined},
    }, {_id: false})], default: undefined },
    currentMana: { type: Number, min: 0 },
    // Only the Dedicated API may set these fields; hidden from ordinary character replies.
    activePlay: { type: new Schema({
        leaseHash: String, serverID: String, instanceID: String, sessionID: String, expiresAt: Date, sequence: Number, closed: Boolean,
        lastSaveId: String, lastSaveHash: String, admissionHash: String,
    }, { _id: false }), select: false },
});

export const CharDataModel = mongoose.model('characters', characterSchema);


// optic: {
//     hairstyle: {
//         type: Schema.Types.ObjectId, ref: OpticModel,
//     },
//     haircolor: {
//         type: Schema.Types.ObjectId, ref: OpticModel,
//     },
//     head: {
//         type: Schema.Types.ObjectId, ref: OpticModel,
//     },
//     eyes: {
//         type: Schema.Types.ObjectId, ref: OpticModel,
//     },
//     nose: {
//         type: Schema.Types.ObjectId, ref: OpticModel,
//     },
//     mouth: {
//         type: Schema.Types.ObjectId, ref: OpticModel,
//     },
//     ears: {
//         type: Schema.Types.ObjectId, ref: OpticModel,
//     },
//     body: {
//         type: Schema.Types.ObjectId, ref: OpticModel,
//     },
//     arms: {
//         type: Schema.Types.ObjectId, ref: OpticModel,
//     },
//     hands: {
//         type: Schema.Types.ObjectId, ref: OpticModel,
//     },
//     legs: {
//         type: Schema.Types.ObjectId, ref: OpticModel,
//     },
//     feeds: {
//         type: Schema.Types.ObjectId, ref: OpticModel,
//     },
// },
