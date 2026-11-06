import {classLineages} from './classIdentity.js';
export const classRaces = Object.freeze(Object.fromEntries(classLineages.map(c=>[c.creationClass,c.race])));
export function characterRace(charClass) {
  if (!Object.hasOwn(classRaces, charClass)) {
    const error = new Error('INVALID_CLASS'); error.status = 400; throw error;
  }
  return classRaces[charClass];
}
export function characterError(code, status) {
  const error = new Error(code); error.status = status; return error;
}
