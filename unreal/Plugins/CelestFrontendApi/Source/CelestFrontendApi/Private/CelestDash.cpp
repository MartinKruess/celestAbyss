#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "CelestArrowProjectile.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Engine/World.h"

double ACelestPlayerState::EffectiveDashStaminaCost(double BaseFraction) const
{
    if(!FMath::IsFinite(BaseFraction)||BaseFraction<0||BaseFraction>1)return MAX_dbl;
    double Reduction=0;const double Now=GetWorld()->GetTimeSeconds();
    for(const auto& B:ActiveBuffs)if(B.Until>Now)if(const auto* S=Skills.FindByPredicate([&](const auto& V){return V.Number==B.Number;}))if(S->MovementBuffRanks.IsValidIndex(B.Level-1))Reduction+=S->MovementBuffRanks[B.Level-1].DashStaminaReduction;
    return FMath::Max(0.,BaseFraction-Reduction)*Stamina.Maximum;
}
bool ACelestPlayerState::SpendDashStamina(double BaseFraction)
{
    if(!HasAuthority()||!bCharacterLoaded||bDead||Health.Current<=0||!Stamina.bReady)return false;
    const double Cost=EffectiveDashStaminaCost(BaseFraction);if(!FMath::IsFinite(Cost)||Cost<0||Stamina.Current+1e-9<Cost)return false;
    Stamina.Current=FMath::Max(0.,Stamina.Current-Cost);if(Cost>0)StaminaRecoveryDelay=2;OnStatsChanged();ForceNetUpdate();return true;
}
void ACelestCharacter::StartDash(const FCelestSkillSummary& Skill)
{
    auto* S=GetPlayerState<ACelestPlayerState>();auto* M=GetCharacterMovement();
    if(!HasAuthority()||!S||!S->bCharacterLoaded||S->bDead||S->Health.Current<=0||bDashActive||CastingSkill||!S->CanUseSkill(Skill)||S->IsRooted()||!M->IsMovingOnGround()||!Skill.DashRanks.IsValidIndex(Skill.LearnedLevel-1))return;
    const auto R=Skill.DashRanks[Skill.LearnedLevel-1];const double Now=GetWorld()->GetTimeSeconds();if(S->SkillCooldownRemaining(Skill.Number,Now)>0)return;
    FVector Direction=GetVelocity().GetSafeNormal2D();if(Direction.IsNearlyZero())Direction=GetActorForwardVector().GetSafeNormal2D();
    const FVector Goal=GetActorLocation()+Direction*R.DistanceCentimeters;
    // Reuse the existing capsule sweep and sampled walkable-ground checks.
    if(!ShieldPathSafe(Goal)||!S->SpendDashStamina(R.StaminaFraction))return;
    StopAutoAttack();CancelMeleeAutoAttack();CancelHealingAura();bWantsToRun=false;BeginSkillAction(R.DurationSeconds);
    StartDashMotion(Goal,R.DurationSeconds);
    S->SkillCooldowns.RemoveAll([=](const auto& CD){return CD.Number==Skill.Number||CD.Until<=Now;});FCelestSkillCooldown CD;CD.Number=Skill.Number;CD.Duration=S->EffectiveSkillCooldown(R.CooldownSeconds,Skill.Number);CD.Until=Now+CD.Duration;S->SkillCooldowns.Add(CD);S->StatsChanged.Broadcast();S->ForceNetUpdate();
}
void ACelestCharacter::TickDash()
{
    if(!bDashActive)return;const auto* S=GetPlayerState<ACelestPlayerState>();
    if(!S||!S->bCharacterLoaded||S->bDead||S->Health.Current<=0||S->IsRooted()||GetCharacterMovement()->IsFalling()||(CastingSkill==230&&BreakthroughLife!=S->CombatLifeId)||(CastingSkill==113&&DanceLifeId!=S->CombatLifeId)||(CastingSkill==90&&ShadowChargeLifeId!=S->CombatLifeId)||(CastingSkill==53&&(!BoundPair.IsValid()||BoundPair->LifeId!=S->CombatLifeId))){CancelDash();return;}
    if(CastingSkill==230)SetActorRotation(BreakthroughForward.Rotation());
    if(GetWorld()->GetTimeSeconds()>=DashUntil)
    {
        const bool Shadow=CastingSkill==90&&bShadowChargeAuthorized;const bool Bound=CastingSkill==53;const bool Dance=CastingSkill==113;const bool Breakthrough=CastingSkill==230;CancelDash(false);
        if(Breakthrough)FinishBreakthrough();
        if(Dance)AdvanceDanceLeg();
        if(Bound)FinishBoundShotRoll();
        if(Shadow){CastingRank.RangeCentimeters=130;CompleteSkillCast();if(CastingSkill==90)CancelSkillCast();bShadowChargeAuthorized=false;ShadowChargeLifeId=0;}
    }
}
void ACelestCharacter::CancelDash(bool bCancelShadow)
{
    if(DashRootMotionId)GetCharacterMovement()->RemoveRootMotionSourceByID(DashRootMotionId);
    DashRootMotionId=0;bDashActive=false;DashUntil=0;GetCharacterMovement()->StopMovementImmediately();
    if(HasAuthority())MulticastDash(FVector::ZeroVector,0);
    if(HasAuthority()&&bCancelShadow&&CastingSkill==230)CancelSkillCast();
    if(HasAuthority()&&bCancelShadow&&CastingSkill==113)CancelSkillCast();
    if(HasAuthority()&&bCancelShadow&&CastingSkill==53)CancelSkillCast();
    if(HasAuthority()&&bCancelShadow&&CastingSkill==90){bShadowChargeAuthorized=false;ShadowChargeLifeId=0;CancelSkillCast();}
}
void ACelestCharacter::MulticastDash_Implementation(FVector Goal,float Duration)
{
    if(HasAuthority()||!IsLocallyControlled())return;
    if(Duration<=0){CancelDash();return;}
    auto Motion=MakeShared<FRootMotionSource_MoveToForce>();Motion->InstanceName=TEXT("CelestDash");Motion->Priority=500;Motion->AccumulateMode=ERootMotionAccumulateMode::Override;Motion->StartLocation=GetActorLocation();Motion->TargetLocation=Goal;Motion->Duration=Duration;Motion->bRestrictSpeedToExpected=true;Motion->FinishVelocityParams.Mode=ERootMotionFinishVelocityMode::SetVelocity;Motion->FinishVelocityParams.SetVelocity=FVector::ZeroVector;
    DashRootMotionId=GetCharacterMovement()->ApplyRootMotionSource(Motion);
}

void ACelestCharacter::StartDashMotion(FVector Goal,double Duration)
{
    auto Motion=MakeShared<FRootMotionSource_MoveToForce>();Motion->InstanceName=TEXT("CelestDash");Motion->Priority=500;Motion->AccumulateMode=ERootMotionAccumulateMode::Override;Motion->StartLocation=GetActorLocation();Motion->TargetLocation=Goal;Motion->Duration=float(Duration);Motion->bRestrictSpeedToExpected=true;Motion->FinishVelocityParams.Mode=ERootMotionFinishVelocityMode::SetVelocity;Motion->FinishVelocityParams.SetVelocity=FVector::ZeroVector;
    DashRootMotionId=GetCharacterMovement()->ApplyRootMotionSource(Motion);bDashActive=true;DashUntil=GetWorld()->GetTimeSeconds()+Duration;MulticastDash(Goal,float(Duration));
}
