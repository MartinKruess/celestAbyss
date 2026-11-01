#include "CelestPlayerState.h"

bool ACelestPlayerState::AttackSkillModifier(double& HealthCost,double& DamageMultiplier) const
{
    HealthCost=0;DamageMultiplier=1;
    const auto* Passive=Skills.FindByPredicate([](const auto& S){return S.Number==83;});
    if(!Passive||Passive->LearnedLevel<1)return true;
    if(!Passive->bLearnedLevelKnown)return false;
    const int32 Rank=Passive->LearnedLevel-1;
    if(!Passive->SacrificeHealthFractions.IsValidIndex(Rank)||!Passive->SacrificeDamageFractions.IsValidIndex(Rank))return false;
    const double HP=Passive->SacrificeHealthFractions[Rank],Damage=Passive->SacrificeDamageFractions[Rank];
    if(!FMath::IsFinite(HP)||HP<0||HP>=1||!FMath::IsFinite(Damage)||Damage<0||Damage>10
        ||!Health.bReady||!FMath::IsFinite(Health.Maximum)||Health.Maximum<=0)return false;
    HealthCost=Health.Maximum*HP;DamageMultiplier=1.+Damage;
    return FMath::IsFinite(HealthCost);
}
bool ACelestPlayerState::CanPayAttackSkill(double ManaCost,double ExtraHealthCost) const
{
    double Cost,Multiplier;
    return bCharacterLoaded&&!bDead&&Health.bReady&&Mana.bReady&&FMath::IsFinite(Health.Current)&&Health.Current>0
        &&FMath::IsFinite(ManaCost)&&ManaCost>=0&&Mana.Current>=ManaCost&&AttackSkillModifier(Cost,Multiplier)&&FMath::IsFinite(ExtraHealthCost)&&ExtraHealthCost>=0&&Health.Current>Cost+ExtraHealthCost;
}
bool ACelestPlayerState::PayAttackSkill(double ManaCost,double ExtraHealthCost)
{
    if(!HasAuthority()||!CanPayAttackSkill(ManaCost,ExtraHealthCost))return false;
    double Cost,Multiplier;if(!AttackSkillModifier(Cost,Multiplier))return false;
    // Single atomic payment at release. A resource cost is not incoming damage:
    // do not trigger retaliation, hurt numbers or pause ordinary regeneration.
    Health.Current-=Cost+ExtraHealthCost;Mana.Current-=ManaCost;
    OnStatsChanged();ForceNetUpdate();return true;
}
