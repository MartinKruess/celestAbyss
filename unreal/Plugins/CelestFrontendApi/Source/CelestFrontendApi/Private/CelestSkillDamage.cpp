#include "CelestSkillDamage.h"
#include "CelestPlayerState.h"

namespace
{
bool Resolve(const ACelestPlayerState *State, int32 Number, CelestCombat::FDamageParts Base,
             CelestCombat::FDamageParts Attack, CelestCombat::FDamageParts Channels, CelestCombat::FDamageParts &Damage,
             CelestCombat::FDamageParts &Multipliers, double PhaseMultiplier = 1)
{
    if (!State)
        return false;
    const auto Mod = State->SkillModifiers(Number);
    double Cost, Factor;
    if (!State->AttackSkillModifier(Cost, Factor))
        return false;
    Factor *= State->TargetPassiveSkillMultiplier(Number) * PhaseMultiplier;
    Multipliers = {Factor * Mod.PhysicalMultiplier, Factor * Mod.MagicalMultiplier};
    const CelestCombat::FDamageParts Bonus{
        Channels.Physical ? State->BuffSkillDamageBonus(Number, true) + Mod.FlatPhysical : 0,
        Channels.Magical ? State->BuffSkillDamageBonus(Number, false) + Mod.FlatMagical : 0};
    if (!CelestCombat::BuildAttack(Base, Attack, Channels, Bonus, Damage))
        return false;
    Damage.Physical *= Multipliers.Physical;
    Damage.Magical *= Multipliers.Magical;
    return Damage.IsValid();
}
} // namespace
bool CelestSkillDamage::Channel(const ACelestPlayerState *State, int32 Number, double Base, double Attack,
                                bool Physical, CelestCombat::FDamageParts &Damage, double &AppliedMultiplier,
                                double PhaseMultiplier)
{
    CelestCombat::FDamageParts Factors;
    const bool Valid =
        Resolve(State, Number, Physical ? CelestCombat::FDamageParts{Base, 0} : CelestCombat::FDamageParts{0, Base},
                Physical ? CelestCombat::FDamageParts{Attack, 0} : CelestCombat::FDamageParts{0, Attack},
                Physical ? CelestCombat::FDamageParts{1, 0} : CelestCombat::FDamageParts{0, 1}, Damage, Factors,
                PhaseMultiplier);
    AppliedMultiplier = Physical ? Factors.Physical : Factors.Magical;
    return Valid;
}
bool CelestSkillDamage::Physical(const ACelestPlayerState *State, const FCelestProjectileRank &Rank, int32 Number,
                                 CelestCombat::FDamageParts &Damage)
{
    if (!State)
        return false;
    const bool Mixed = Number == 38;
    CelestCombat::FDamageParts Factors;
    return Resolve(State, Number, {Rank.BaseDamage, Mixed ? Rank.MagicalBaseDamage : 0},
                   {State->CombatStat(TEXT("physicalAttack")), Mixed ? State->CombatStat(TEXT("magicalAttack")) : 0},
                   {1, Mixed ? 1. : 0.}, Damage, Factors) &&
           Damage.Total() > 0;
}
