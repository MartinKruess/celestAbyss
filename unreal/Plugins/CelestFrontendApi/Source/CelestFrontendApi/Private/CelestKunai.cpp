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
        RecordSkillCooldown(70,EffectiveSkillCooldown(R.CooldownSeconds,70),Now,KunaiWindowUntil);
    }
    ++KunaiUses;
    KunaiNextUseAt=Now+R.BurstIntervalSeconds;
    if (auto* Cooldown=SkillCooldowns.FindByPredicate([](const auto& Entry){return Entry.Number==70;}))
    {
        Cooldown->FollowupsLeft=FMath::Clamp(KunaiAllowedUses-KunaiUses,0,255);
        Cooldown->NextFollowupAt=KunaiNextUseAt;
    }
    StatsChanged.Broadcast();
    ForceNetUpdate();
}
