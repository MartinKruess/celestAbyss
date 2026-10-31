#include "CelestPlayerState.h"
#include "Engine/World.h"

double ACelestPlayerState::AbsorbShieldDamage(double Damage)
{
    if(!HasAuthority()||Damage<=0)return Damage;
    const double Now=GetWorld()->GetTimeSeconds();bool Broken=false;
    for(auto& B:ActiveBuffs)if(B.Until>Now&&B.ShieldRemaining>0){const double Used=FMath::Min(Damage,B.ShieldRemaining);B.ShieldRemaining-=Used;Damage-=Used;if(B.ShieldRemaining<=0){B.Until=Now;Broken=true;}if(Damage<=0)break;}
    if(Broken)RefreshMovementBuffs();
    return Damage;
}
bool ACelestPlayerState::TryBeginLastStand()
{
    if(!HasAuthority()||!bCharacterLoaded||bDead||Health.Current>0||IsToggleActive(177)||UnbrokenCooldownUntil>GetWorld()->GetTimeSeconds())return false;
    const auto* S=Skills.FindByPredicate([](const auto& V){return V.Number==177;});
    if(!S||S->LearnedLevel<1||!S->MovementBuffRanks.IsValidIndex(S->LearnedLevel-1))return false;
    const auto R=S->MovementBuffRanks[S->LearnedLevel-1];if(R.ReprieveHealthFraction<=0)return false;
    // Establish the cooldown before stat refresh or health callbacks can re-enter.
    UnbrokenCooldownUntil=GetWorld()->GetTimeSeconds()+EffectiveSkillCooldown(R.CooldownSeconds,177);
    if(!ActivateMovementBuff(177,S->LearnedLevel,R.DurationSeconds))return false;
    Health.Current=Health.Maximum*R.ReprieveHealthFraction;return true;
}
double ACelestPlayerState::DamageThreatMultiplier() const
{
    double Multiplier=1;const double Now=GetWorld()->GetTimeSeconds();
    for(const auto& B:ActiveBuffs)if(B.Until>Now)if(const auto* S=Skills.FindByPredicate([&](const auto& V){return V.Number==B.Number;}))if(S->MovementBuffRanks.IsValidIndex(B.Level-1))Multiplier*=S->MovementBuffRanks[B.Level-1].ThreatMultiplier;
    return Multiplier;
}
double ACelestPlayerState::BasicAttackDamageMultiplier() const
{
    double Multiplier=1;const double Now=GetWorld()->GetTimeSeconds();
    for(const auto& B:ActiveBuffs)if(B.Until>Now&&B.ShieldRemaining>0&&B.bShieldSupport)if(const auto* S=Skills.FindByPredicate([&](const auto& V){return V.Number==B.Number;}))if(S->MovementBuffRanks.IsValidIndex(B.Level-1))Multiplier*=S->MovementBuffRanks[B.Level-1].BasicAttackMultiplier;
    return Multiplier;
}
