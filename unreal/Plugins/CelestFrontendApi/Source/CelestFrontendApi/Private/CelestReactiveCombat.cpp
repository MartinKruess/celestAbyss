#include "CelestPlayerState.h"
#include "Engine/World.h"

void ACelestPlayerState::TriggerReceivedCriticalPassives(double Roll)
{
    if(!HasAuthority()||!bCharacterLoaded||bDead||Health.Current<=0||!FMath::IsFinite(Roll)||Roll<0||Roll>=1)return;
    const double Now=GetWorld()->GetTimeSeconds();
    for(const auto& S:Skills)if(S.Type==TEXT("passive")&&S.bLearnedLevelKnown&&S.LearnedLevel>0&&S.ReactiveCritRanks.IsValidIndex(S.LearnedLevel-1)&&S.MovementBuffRanks.IsValidIndex(S.LearnedLevel-1)&&SkillCooldownRemaining(S.Number,Now)<=0)
    {
        const auto& R=S.ReactiveCritRanks[S.LearnedLevel-1];const auto B=S.MovementBuffRanks[S.LearnedLevel-1];
        if(Roll>=R.Chance||!ActivateMovementBuff(S.Number,S.LearnedLevel,B.DurationSeconds))continue;
        SkillCooldowns.RemoveAll([&](const auto& C){return C.Number==S.Number||C.Until<=Now;});
        FCelestSkillCooldown C;C.Number=S.Number;C.Duration=EffectiveSkillCooldown(B.CooldownSeconds,S.Number);C.Until=Now+C.Duration;SkillCooldowns.Add(C);
        ChangeHealth(R.Heal);
    }
}
void ACelestPlayerState::TriggerBasicAttackResourceGains()
{
    if(!HasAuthority()||!bCharacterLoaded||bDead||Health.Current<=0)return;
    const double Now=GetWorld()->GetTimeSeconds();double ManaGain=0;
    for(const auto& B:ActiveBuffs)if(B.Until>Now)
        if(const auto* S=Skills.FindByPredicate([&](const auto& V){return V.Number==B.Number;}))if(S->MovementBuffRanks.IsValidIndex(B.Level-1))
        {
            const auto& R=S->MovementBuffRanks[B.Level-1];bool Eligible=true;
            for(int32 N:R.RequiredActiveSkills)if(!ActiveBuffs.ContainsByPredicate([&](const auto& Other){return Other.Number==N&&Other.Until>Now;}))Eligible=false;
            if(Eligible)ManaGain+=R.BasicAttackManaGain;
        }
    if(ManaGain>0)RestoreMana(ManaGain);
}
