#include "CelestPlayerState.h"
#include "Engine/World.h"

bool ACelestPlayerState::CanUseKunai(const FCelestProjectileRank& R,double Now) const
{
    if(!HasAuthority()||!bCharacterLoaded||bDead||R.BurstWindowSeconds<=0)return false;
    if(KunaiUses>0&&KunaiLifeId==CombatLifeId&&Now<=KunaiWindowUntil+1e-6)
        return KunaiUses<KunaiAllowedUses&&Now+1e-6>=KunaiNextUseAt;
    const auto* C=SkillCooldowns.FindByPredicate([](const auto& V){return V.Number==70;});
    return !C||Now>=C->Until;
}
void ACelestPlayerState::CommitKunai(const FCelestProjectileRank& R,double TargetHealthFraction,double Now)
{
    if(!CanUseKunai(R,Now))return;
    if(KunaiUses==0||KunaiLifeId!=CombatLifeId||Now>KunaiWindowUntil+1e-6)
    {
        KunaiUses=0;KunaiLifeId=CombatLifeId;KunaiWindowUntil=Now+R.BurstWindowSeconds;
        KunaiAllowedUses=TargetHealthFraction<R.BurstThreshold?R.BurstUses:1;
        SkillCooldowns.RemoveAll([](const auto& C){return C.Number==70;});
        FCelestSkillCooldown C;C.Number=70;C.StartsAt=KunaiWindowUntil;C.Duration=EffectiveSkillCooldown(R.CooldownSeconds,70);C.Until=C.StartsAt+C.Duration;SkillCooldowns.Add(C);
    }
    ++KunaiUses;KunaiNextUseAt=Now+R.BurstIntervalSeconds;StatsChanged.Broadcast();ForceNetUpdate();
}
