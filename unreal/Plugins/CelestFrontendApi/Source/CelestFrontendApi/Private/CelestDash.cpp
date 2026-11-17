#include "CelestCharacter.h"
#include "CelestOriginalRoll.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "CelestPlayerState.h"
#include "CelestArrowProjectile.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "Engine/World.h"
#include "TimerManager.h"

double ACelestPlayerState::EffectiveDashStaminaCost(double BaseFraction) const
{
    if(!FMath::IsFinite(BaseFraction)||BaseFraction<0||BaseFraction>1)return MAX_dbl;
    double Reduction=0;const double Now=GetWorld()->GetTimeSeconds();
    for(const auto& B:ActiveBuffs)if(B.Until>Now)if(const auto* S=BuffDefinition(B))if(S->MovementBuffRanks.IsValidIndex(B.Level-1))Reduction+=S->MovementBuffRanks[B.Level-1].DashStaminaReduction;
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
    FVector Direction=PendingDashDirection.GetSafeNormal2D();if(Direction.IsNearlyZero())Direction=GetVelocity().GetSafeNormal2D();if(Direction.IsNearlyZero())Direction=GetActorForwardVector().GetSafeNormal2D();
    const uint8 RollVariant=CelestOriginalRoll::VariantForClass(S->Character.ClassKey);
    auto* Original=Skill.Number==14?CelestOriginalRoll::Clip(RollVariant):nullptr;
    if(Skill.Number==14&&!Original)return;
    const double Duration=Original?CelestOriginalRoll::Duration(RollVariant):R.DurationSeconds;
    const FVector Travel=Original?(Direction.Rotation().Quaternion()*GetMesh()->GetRelativeRotation().Quaternion()).RotateVector(CelestOriginalRoll::Travel(Duration,RollVariant)):Direction*R.DistanceCentimeters;
    const FVector Goal=GetActorLocation()+Travel;
    // Reuse the existing capsule sweep and sampled walkable-ground checks.
    if(!ShieldPathSafe(Goal)||!S->SpendDashStamina(R.StaminaFraction))return;
    StopAutoAttack();CancelMeleeAutoAttack();CancelHealingAura();bWantsToRun=false;BeginSkillAction(Duration);
    if(Original){bDashActive=true;DashUntil=Now+Duration;MulticastBoundRoll(Direction,float(Duration),RollVariant);}
    else StartDashMotion(Goal,Duration);
    S->RecordSkillCooldown(Skill.Number,S->EffectiveSkillCooldown(R.CooldownSeconds,Skill.Number),Now);S->StatsChanged.Broadcast();S->ForceNetUpdate();
}
void ACelestCharacter::TickDash()
{
    if(!bDashActive)return;const auto* S=GetPlayerState<ACelestPlayerState>();
    if(!S||!S->bCharacterLoaded||S->bDead||S->Health.Current<=0||S->IsRooted()||GetCharacterMovement()->IsFalling()||(CastingSkill==230&&Breakthrough.Life!=S->CombatLifeId)||(CastingSkill==113&&Dance.LifeId!=S->CombatLifeId)||(CastingSkill==90&&ShadowChargeLifeId!=S->CombatLifeId)){CancelDash();return;}
    if(CastingSkill==230)SetActorRotation(Breakthrough.Forward.Rotation());
    if(GetWorld()->GetTimeSeconds()>=DashUntil)
    {
        const bool Shadow=CastingSkill==90&&bShadowChargeAuthorized;const bool FinishDance=CastingSkill==113;const bool FinishPassage=CastingSkill==230;const bool FinishPackAttack=CastingSkill==249;CancelDash(false);
        if(FinishPassage)FinishBreakthrough();
        if(FinishDance)FinishDanceDash();
        if(FinishPackAttack)CompleteSkillCast();
        if(Shadow){CastAction.AttackRank.RangeCentimeters=130;CompleteSkillCast();if(CastingSkill==90)CancelSkillCast();bShadowChargeAuthorized=false;ShadowChargeLifeId=0;}
    }
}
void ACelestCharacter::CancelDash(bool bCancelShadow)
{
    if (HasAuthority() && bDashActive && CastingSkill == 113)
    {
        const FVector From = GetActorLocation();
        // An interruption can leave the capsule inside a creature. Roll back only
        // if the original stand and the way back still pass the world checks.
        if (!CreaturePassageLandingClear(From) && CreaturePassageLandingClear(Dance.DashStart) &&
            MovementPathSafe(From, Dance.DashStart, true))
            SetActorLocation(Dance.DashStart, false, nullptr, ETeleportType::TeleportPhysics);
        MulticastBreakthroughPassage(false);
    }
    if(bOriginalRoll){if(HasAuthority())MulticastBoundRoll(FVector::ZeroVector,0);else FinishOriginalRoll();}
    if(DashRootMotionId)GetCharacterMovement()->RemoveRootMotionSourceByID(DashRootMotionId);
    DashRootMotionId=0;bDashActive=false;DashUntil=0;GetCharacterMovement()->StopMovementImmediately();
    if(HasAuthority())MulticastDash(FVector::ZeroVector,0);
    if(HasAuthority()&&bCancelShadow&&(CastingSkill==230||CastingSkill==249))CancelSkillCast();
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

void ACelestCharacter::ServerCastDodgeRoll_Implementation(FVector Direction)
{
    if (!HasAuthority() || Direction.ContainsNaN() || Direction.SizeSquared() > 1.01 ||
        GetWorldTimerManager().IsTimerActive(ArrowWaveTimer))
        return;
    const auto* State = GetPlayerState<ACelestPlayerState>();
    if (!State)
        return;
    const auto* Roll = State->Skills.FindByPredicate([](const auto& Skill) { return Skill.Number == 14; });
    if (!Roll || !Roll->bLearnedLevelKnown || Roll->LearnedLevel < 1)
        return;

    if (CastingSkill==250 && Roll->DashRanks.IsValidIndex(Roll->LearnedLevel-1) && State->CanUseSkill(*Roll))
        CancelSkillCast();
    PendingDashDirection = Direction.GetSafeNormal2D();
    StartDash(*Roll);
    PendingDashDirection = FVector::ZeroVector;
}

void ACelestCharacter::ServerCastMovementSkill_Implementation(int32 Bar,int32 Index,FVector Direction)
{
 if(!HasAuthority()||Direction.ContainsNaN()||Direction.SizeSquared()>1.01)return;
 if(CastingSkill==250)
 {
    const auto* State=GetPlayerState<ACelestPlayerState>();
    const auto* Binding=State ? State->Progress.ToolbarSkills.FindByPredicate([=](const auto& Entry)
        {return Entry.Bar==Bar && Entry.Index==Index;}) : nullptr;
    const auto* Skill=Binding ? State->Skills.FindByPredicate([&](const auto& Entry){return Entry.Number==Binding->Number;}) : nullptr;
    if(!Skill || !Skill->DashRanks.IsValidIndex(Skill->LearnedLevel-1) || !State->CanUseSkill(*Skill))return;
    CancelSkillCast();
 }
 PendingDashDirection=FVector(Direction.X,Direction.Y,0).GetSafeNormal();
 ServerCastToolbarSkill_Implementation(Bar,Index,nullptr);PendingDashDirection=FVector::ZeroVector;
}
