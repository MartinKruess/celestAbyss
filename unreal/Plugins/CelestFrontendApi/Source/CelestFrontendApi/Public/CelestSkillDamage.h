#pragma once
#include "CelestCombatDamage.h"
class ACelestPlayerState;
struct FCelestProjectileRank;

namespace CelestSkillDamage
{
// Attack is already assigned to its damage channel; e.g. a magical stat may drive physical damage.
bool Channel(const ACelestPlayerState *State, int32 Number, double Base, double Attack, bool Physical,
             CelestCombat::FDamageParts &Damage, double &AppliedMultiplier, double PhaseMultiplier = 1);
bool Physical(const ACelestPlayerState *State, const FCelestProjectileRank &Rank, int32 Number,
              CelestCombat::FDamageParts &Damage);
} // namespace CelestSkillDamage
