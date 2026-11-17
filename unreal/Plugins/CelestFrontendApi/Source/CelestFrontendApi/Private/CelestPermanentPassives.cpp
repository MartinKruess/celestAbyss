#include "CelestPlayerState.h"
#include "CelestPassiveMechanics.h"
#include "Engine/World.h"
#include "TimerManager.h"

double CelestPassiveMechanics::Cooldown(double BaseSeconds,const TArray<FCelestSkillSummary>& Catalog)
{
    double Reduction=0;
    for(const auto& S:Catalog)if(S.Number==123&&S.Type==TEXT("passive")&&S.bLearnedLevelKnown&&S.LearnedLevel>0
        &&S.PassiveCooldownReductions.IsValidIndex(S.LearnedLevel-1))
    {
        const double Value=S.PassiveCooldownReductions[S.LearnedLevel-1];
        if(FMath::IsFinite(Value)&&Value>=0&&Value<=86400)Reduction+=Value;
    }
    // A time reduction can make a skill ready immediately, never create negative time.
    return FMath::Max(0.,BaseSeconds-Reduction);
}
double ACelestPlayerState::EffectiveSkillCooldown(double BaseSeconds,int32 Number) const
{
    if (Number==136 || Number==137) return BaseSeconds; // Companion summon and recall have fixed cooldowns.
    const double IceReduction=PermafrostCooldownReduction(Number);
    const double Value=CelestPassiveMechanics::Cooldown(FMath::Max(0.,BaseSeconds-SkillModifiers(Number).CooldownSeconds-IceReduction),Skills);
    return IceReduction>0?FMath::Max(PermafrostMinimumCooldown(),Value):Value;
}

bool ACelestPlayerState::RefreshPermanentPassives()
{
    if(!HasAuthority()||!bCharacterLoaded)return false;
    const auto* S=Skills.FindByPredicate([](const auto& V){return V.Number==214;});
    TArray<FCelestStatBonus> Bonuses;
    if(S&&S->Type==TEXT("passive")&&S->bLearnedLevelKnown&&S->LearnedLevel>0)
    {
        if(!S->PassiveHealthDrainRanks.IsValidIndex(S->LearnedLevel-1))return false;
        const auto& R=S->PassiveHealthDrainRanks[S->LearnedLevel-1];
        if(!FMath::IsFinite(R.MagicalAttack)||R.MagicalAttack<=0||R.MagicalAttack>1e9
            ||!FMath::IsFinite(R.Health)||R.Health<=0||R.Health>1e9
            ||!FMath::IsFinite(R.IntervalSeconds)||R.IntervalSeconds<=0||R.IntervalSeconds>86400)return false;
        FCelestStatBonus B;B.Key=TEXT("magicalAttack");B.Amount=R.MagicalAttack;Bonuses.Add(B);
        if(PassiveDrainRank!=S->LearnedLevel||!GetWorldTimerManager().IsTimerActive(PassiveDrainTimer))
        {
            PassiveDrainRank=S->LearnedLevel;NextPassiveDrainAt=GetWorld()->GetTimeSeconds()+R.IntervalSeconds;
            GetWorldTimerManager().SetTimer(PassiveDrainTimer,this,&ACelestPlayerState::ProcessPassiveHealthDrain,R.IntervalSeconds,true);
        }
    }
    else
    {
        PassiveDrainRank=0;NextPassiveDrainAt=0;GetWorldTimerManager().ClearTimer(PassiveDrainTimer);
        if(!Sources.Contains(TEXT("passive.burnout")))return true;
        Sources.Remove(TEXT("passive.burnout"));SourceKinds.Remove(TEXT("passive.burnout"));return Recalculate();
    }
    Sources.Add(TEXT("passive.burnout"),MoveTemp(Bonuses));SourceKinds.Add(TEXT("passive.burnout"),ECelestBonusSource::Passive);
    return Recalculate();
}
void ACelestPlayerState::ProcessPassiveHealthDrain()
{
    if(!HasAuthority()||!bCharacterLoaded||bDead||!Health.bReady||Health.Current<=0)return;
    const auto* S=Skills.FindByPredicate([](const auto& V){return V.Number==214;});
    if(!S||!S->bLearnedLevelKnown||S->LearnedLevel!=PassiveDrainRank||!S->PassiveHealthDrainRanks.IsValidIndex(PassiveDrainRank-1))return;
    const auto R=S->PassiveHealthDrainRanks[PassiveDrainRank-1];
    const double Now=GetWorld()->GetTimeSeconds();
    if(Now+1e-6<NextPassiveDrainAt)return;
    // Catch up only live elapsed ticks. No offline drain and no per-frame extra charge.
    const int32 Due=FMath::Clamp(FMath::FloorToInt((Now-NextPassiveDrainAt+1e-6)/R.IntervalSeconds)+1,1,1000000);
    NextPassiveDrainAt+=Due*R.IntervalSeconds;
    Health.Current=FMath::Max(0.,Health.Current-R.Health*Due);
    // A resource drain does not count as an incoming hit or pause regeneration.
    if(Health.Current<=0)EnterDeath();
    OnStatsChanged();ForceNetUpdate();
}
