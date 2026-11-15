#pragma once
class ACelestCharacter;
class ACelestPlayerState;
// Cosmetic prototype equipment; no combat stats, collision or replicated execution data.
void UpdateKnightWeapons(ACelestCharacter* Character,const ACelestPlayerState* State);
void UpdateTwoHandedWeapon(ACelestCharacter* Character, const ACelestPlayerState* State);
