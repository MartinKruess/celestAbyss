#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "CelestHealingVisual.h"

void ACelestCharacter::CancelHealingAura()
{
    PendingHeals.RemoveAll([](const auto& P){return P.bAura;});
}

void ACelestCharacter::StartHealingCast(const FCelestSkillSummary& Skill)
{
    auto* S=GetPlayerState<ACelestPlayerState>();auto* PC=Cast<ACelestPlayerController>(GetController());
    if(!HasAuthority()||!S||!S->CanUseSkill(Skill)||!Skill.HealingRanks.IsValidIndex(Skill.LearnedLevel-1))return;
    auto R=Skill.HealingRanks[Skill.LearnedLevel-1];R.Mana=S->EffectiveSkillMana(R.Mana,Skill.Number);
    if(S->SkillCooldownRemaining(Skill.Number,GetWorld()->GetTimeSeconds())>0)return;
    if(!S->Mana.bReady||S->Mana.Current<R.Mana){if(PC)PC->ClientInventoryNotice(TEXT("Nicht genug Mana."));return;}
    if(R.CastSeconds>0&&(GetVelocity().SizeSquared2D()>25||GetCharacterMovement()->IsFalling()))
    {if(PC)PC->ClientInventoryNotice(TEXT("Zum Heilen bitte stehen bleiben."));return;}
    CancelHealingAura();
    // Healing never acquires or replaces an enemy target. Cast delay is separate
    // from the future animation; no attack montage is borrowed for healing.
    CastingSkill=Skill.Number;CastingHealingLevel=Skill.LearnedLevel;SkillTarget.Reset();bWantsToRun=false;
    BeginSkillAction(R.CastSeconds);
    if(R.CastSeconds<=0)CompleteSkillCast();
    else GetWorldTimerManager().SetTimer(SkillCastTimer,this,&ACelestCharacter::CompleteSkillCast,R.CastSeconds,false);
}

void ACelestCharacter::CompleteHealingCast()
{
    auto* S=GetPlayerState<ACelestPlayerState>();const int32 Number=CastingSkill;
    const auto* Skill=S?S->Skills.FindByPredicate([=](const auto& V){return V.Number==Number;}):nullptr;
    if(!HasAuthority()||!S||!S->bCharacterLoaded||S->bDead||S->Health.Current<=0||!Skill||!S->CanUseSkill(*Skill)
        ||Skill->LearnedLevel!=CastingHealingLevel||!Skill->HealingRanks.IsValidIndex(CastingHealingLevel-1))
    {CancelSkillCast();return;}
    auto R=Skill->HealingRanks[CastingHealingLevel-1];R.Mana=S->EffectiveSkillMana(R.Mana,Number);
    if((R.CastSeconds>0&&(GetVelocity().SizeSquared2D()>25||GetCharacterMovement()->IsFalling()))||S->SkillCooldownRemaining(Number,GetWorld()->GetTimeSeconds())>0||R.Pulses.IsEmpty())
    {CancelSkillCast();return;}
    for(double V:{R.Mana,R.CastSeconds,R.CooldownSeconds})if(!FMath::IsFinite(V)||V<0||V>1e9){CancelSkillCast();return;}
    for(const auto& P:R.Pulses)
        if(!FMath::IsFinite(P.Delay)||P.Delay<0||P.Delay>60||!FMath::IsFinite(P.Flat)||P.Flat<0||P.Flat>1e9||!FMath::IsFinite(P.Fraction)||P.Fraction<0||P.Fraction>1)
        {CancelSkillCast();return;}
    if(!S->SpendMana(R.Mana)){CancelSkillCast();return;}
    const double Now=GetWorld()->GetTimeSeconds();
    // Same spell refreshes rather than stacking its previous remaining pulses.
    PendingHeals.RemoveAll([=](const auto& P){return P.Number==Number;});
    for(const auto& P:R.Pulses)
    {FPendingHeal H;H.Number=Number;H.At=Now+P.Delay;H.Amount=P.Flat+S->Health.Maximum*P.Fraction;H.bAura=R.bAura;PendingHeals.Add(H);}
    // One continuous halo, starting at release; ticks only drive its pulses.
    if(Number==124)if(auto* Viewer=Cast<APlayerController>(GetController()))
    {
        if(RecoveryVisual.IsValid())RecoveryVisual->Destroy();
        double Duration=0;for(const auto& P:R.Pulses)Duration=FMath::Max(Duration,P.Delay);
        FActorSpawnParameters Params;Params.Owner=Viewer;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        RecoveryVisual=GetWorld()->SpawnActor<ACelestHealingVisual>(GetActorLocation(),FRotator::ZeroRotator,Params);
        if(RecoveryVisual.IsValid())RecoveryVisual->StartForOwner(this,3,Viewer,Duration);
    }
    S->SkillCooldowns.RemoveAll([=](const auto& C){return C.Number==Number||C.Until<=Now;});
    FCelestSkillCooldown C;C.Number=Number;C.Duration=S->EffectiveSkillCooldown(R.CooldownSeconds,Number);C.Until=Now+C.Duration;S->SkillCooldowns.Add(C);
    CastingSkill=0;CastingHealingLevel=0;SkillTarget.Reset();GetWorldTimerManager().ClearTimer(SkillCastTimer);
    ProcessHealing();
    if(!PendingHeals.IsEmpty())GetWorldTimerManager().SetTimer(HealingTimer,this,&ACelestCharacter::ProcessHealing,.05f,true);
    S->StatsChanged.Broadcast();S->ForceNetUpdate();
    UE_LOG(LogTemp,Display,TEXT("[CelestHealing] nr=%d rank=%d mana=%g pulses=%d selfTarget=1"),Number,Skill->LearnedLevel,R.Mana,R.Pulses.Num());
}

void ACelestCharacter::ProcessHealing()
{
    auto* S=GetPlayerState<ACelestPlayerState>();
    if(!HasAuthority()||!S||!S->bCharacterLoaded||S->bDead||S->Health.Current<=0)
    {PendingHeals.Reset();if(RecoveryVisual.IsValid())RecoveryVisual->Destroy();GetWorldTimerManager().ClearTimer(HealingTimer);return;}
    if(S->IsStunned()||S->IsSilenced())CancelHealingAura();
    const double Now=GetWorld()->GetTimeSeconds();
    TArray<FPendingHeal> Due;
    PendingHeals.RemoveAll([&](const auto& P){if(P.At<=Now+1e-6){Due.Add(P);return true;}return false;});
    Due.Sort([](const auto& A,const auto& B){return A.At<B.At;});
    for(const auto& P:Due)
    {
        S->ChangeHealth(P.Amount); // Flat/fractional healing: no hit roll, armor or crit.
        const int32 Style=CelestHealingVisual::StyleForSkill(P.Number);
        if(Style!=INDEX_NONE&&Style!=3)if(auto* Viewer=Cast<APlayerController>(GetController()))
        {
            FActorSpawnParameters Params;Params.Owner=Viewer;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
            if(auto* Visual=GetWorld()->SpawnActor<ACelestHealingVisual>(GetActorLocation(),FRotator::ZeroRotator,Params))Visual->StartForOwner(this,Style,Viewer);
        }
    }
    if(PendingHeals.IsEmpty())GetWorldTimerManager().ClearTimer(HealingTimer);
}
