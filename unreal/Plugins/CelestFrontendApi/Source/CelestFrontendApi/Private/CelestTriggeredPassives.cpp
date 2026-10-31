#include "CelestPlayerState.h"
#include "CelestCombatHit.h"
#include "Engine/World.h"

void ACelestPlayerState::TriggerOwnAttackPassives()
{EvaluateOwnAttackPassives([](){return CelestCombat::RandomRoll();});}
void ACelestPlayerState::EvaluateOwnAttackPassives(TFunctionRef<double()> Roll)
{
    if(!HasAuthority()||!bCharacterLoaded||bDead||!Health.bReady||Health.Current<=0||Health.Maximum<=0)return;
    const double Now=GetWorld()->GetTimeSeconds();
    bool Changed=false;
    for(const auto& Skill:Skills)
    {
        if(Skill.Type!=TEXT("passive")||!Skill.bLearnedLevelKnown||Skill.LearnedLevel<1
            ||!Skill.AttackTriggerRanks.IsValidIndex(Skill.LearnedLevel-1)||!Skill.MovementBuffRanks.IsValidIndex(Skill.LearnedLevel-1)
            ||SkillCooldownRemaining(Skill.Number,Now)>0)continue;
        const auto Rule=Skill.AttackTriggerRanks[Skill.LearnedLevel-1];double Chance=Rule.Chance;
        if(Rule.HealthThresholds.Num()!=Rule.HealthChances.Num())continue;
        if(!Rule.HealthThresholds.IsEmpty())
        {
            Chance=0;double Selected=2;
            for(int32 I=0;I<Rule.HealthThresholds.Num();++I)
                if(Health.Current<Health.Maximum*Rule.HealthThresholds[I]&&Rule.HealthThresholds[I]<Selected){Selected=Rule.HealthThresholds[I];Chance=Rule.HealthChances[I];}
        }
        if(Chance<=0)continue;const double R=Roll();if(!FMath::IsFinite(R)||R<0||R>=1||R>=Chance)continue;
        const int32 Number=Skill.Number,Level=Skill.LearnedLevel;const auto Buff=Skill.MovementBuffRanks[Level-1];
        if(!ActivateMovementBuff(Number,Level,Buff.DurationSeconds))continue;
        SkillCooldowns.RemoveAll([=](const auto& C){return C.Number==Number||C.Until<=Now;});
        FCelestSkillCooldown CD;CD.Number=Number;CD.Duration=EffectiveSkillCooldown(Buff.CooldownSeconds);CD.Until=Now+CD.Duration;SkillCooldowns.Add(CD);
        Changed=true;
    }
    if(Changed){OnStatsChanged();ForceNetUpdate();}
}
double ACelestPlayerState::IncomingBuffDamageReduction() const
{
    const double Now=GetWorld()->GetTimeSeconds();double Amount=0;
    for(const auto& Buff:ActiveBuffs)if(Buff.Until>Now)
        if(const auto* S=Skills.FindByPredicate([&](const auto& V){return V.Number==Buff.Number;}))
            if(S->MovementBuffRanks.IsValidIndex(Buff.Level-1))Amount+=S->MovementBuffRanks[Buff.Level-1].IncomingDamageReduction;
    return FMath::Clamp(Amount,0.,1.);
}
