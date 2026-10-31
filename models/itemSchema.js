import mongoose from 'mongoose';

// Funktion zum Entfernen leerer Werte
function removeEmpty(value) {
  if (value === '' || value === null || value === undefined || value === 0) {
    return undefined;
  }
  return value;
}

const itemSchema = mongoose.Schema({
  name: { type: String, required: true, unique: true },
  description: { type: String },
  name_de: { type: String },
  name_eng: { type: String },
  description_de: { type: String },
  description_eng: { type: String },
  thumbnail: { type: String },
  // Optional pixel rectangle for an icon stored in an unchanged source sheet.
  thumbnailRegion: {
    x: {type:Number,min:0}, y: {type:Number,min:0},
    width: {type:Number,min:1}, height: {type:Number,min:1},
  },
  type: { type: String },
  category: { type: String },
  rang: { type: Number, default: 0 },
  weight: { type: Number, default: 1 },
  stacksize: { type: Number, default: 1 },
  sellable: { type: Boolean, default: true },
  tradable: { type: Boolean, default: true },
  sell: { type: Number, default: 0 },
  // An absent purchase price means no purchase offer; do not hydrate it as free.
  price: { type: Number, set: value => Number(value) === 0 ? undefined : removeEmpty(value) },
  rare: { type: Number, default: 3 },
  attributes: {
    slots: { type: Number, set: removeEmpty },
    level: { type: Number, set: removeEmpty },
    maxLevel: { type: Number, set: removeEmpty },
    upgrade: { type: Number, set: removeEmpty },
    maxUpgrade: { type: Number, set: removeEmpty },
    pang: { type: Number, set: removeEmpty },
    mang: { type: Number, set: removeEmpty },
    pdeff: { type: Number, set: removeEmpty },
    crit: { type: Number, set: removeEmpty },
    block: { type: Number, set: removeEmpty },
    speed: { type: Number, set: removeEmpty },
    health: { type: Number, set: removeEmpty },
    mana: { type: Number, set: removeEmpty },
    agility: { type: Number, set: removeEmpty },
    ambush: { type: Number, set: removeEmpty },
    dexerity: { type: Number, set: removeEmpty },
    faith: { type: Number, set: removeEmpty },
    int: { type: Number, set: removeEmpty },
    strength: { type: Number, set: removeEmpty },
    victim: { type: Number, set: removeEmpty },
    vita: { type: Number, set: removeEmpty },
    wisdom: { type: Number, set: removeEmpty },
    luck: { type: Number, set: removeEmpty },
    boni: {
      description: { type: String, set: removeEmpty },
      type: { type: String, set: removeEmpty },
      value: { type: Number, set: removeEmpty },
    },
  },
  set: {
    amount: { type: Number, set: removeEmpty },
    description: { type: String, set: removeEmpty },
    type: { type: String, set: removeEmpty },
    value: { type: Number, set: removeEmpty },
  },
  effect: {
    description: { type: String, set: removeEmpty },
    type: { type: String, set: removeEmpty },
    chance: { type: Number, set: removeEmpty },
    value: { type: Number, set: removeEmpty },
    duration: { type: Number, set: removeEmpty },
    resurrectionTarget: { type: String, enum: ['self','otherPlayer'] },
    experienceRestorationFraction: { type: Number, min: 0, max: 1 },
    restorationValuesStatus: { type: String, enum: ['pending','defined'] },
  },
  cd: { type: Number, set: removeEmpty },
  duration: { type: Number, set: removeEmpty },
  range: { type: Number, set: removeEmpty },
  contentStatus: { type: String, enum: ['available','deferred'] },
  bindingStone: {
    key: { type: String },
    rarityKey: { type: String, enum: ['common','uncommon','rare','unique'] },
    mechanicsStatus: { type: String, enum: ['pending','defined'] },
  },
  crafting: {
    professionKey: { type: String },
    ingredientForProfession: { type: String },
    unlockLevelStatus: { type: String, enum: ['pending','defined'] },
    requiredProfessionLevel: { type: Number, min: 1, validate: Number.isInteger },
    recipeStatus: { type: String, enum: ['pending','defined'] },
  },
  isLegendary: { type: Boolean, default: false },
  armorDefinitionId: { type: String },
  equipmentSlot: { type: String, enum: ['chest','pants','helmet','gloves','boots','cloak'] },
  allowedClassKeys: { type: [String], default: undefined },
  armorSetId: { type: String },
  armorNameStatus: { type: String },
  armorDefenseStatus: { type: String, enum: ['assigned','pending'] },
  armorBonusSlots: { type: [mongoose.Schema.Types.Mixed], default: undefined },
  armorBonusSlotLimit: { type: Number, min: 0, max: 6 },
});
itemSchema.add({'attributes.mdeff':{type:Number,set:removeEmpty}});
itemSchema.index({armorDefinitionId:1},{unique:true,partialFilterExpression:{armorDefinitionId:{$type:'string'}}});

export const ItemModel = mongoose.model('items', itemSchema);
