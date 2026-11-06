#include "CelestCharacter.h"
#include "CelestSpatialTargets.h"
#include "CelestShieldAnimation.h"
#include "CelestBreakerVisual.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestCombatRange.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"
#include "TimerManager.h"
#include "EngineUtils.h"

namespace
{
constexpr double ChargeSpeed = 850., StopDistance = 80., ImpactRange = 130.;
constexpr double StartSeconds = .4, FinishImpactSeconds = .3;
constexpr double StartClipSeconds = 7. / 30., StrikeContactSeconds = 6. / 30.;
} // namespace

bool ACelestCharacter::ShieldPathSafe(const FVector &Goal) const
{
    return MovementPathSafe(GetActorLocation(), Goal);
}
bool ACelestCharacter::MovementPathSafe(const FVector &From, const FVector &Goal, bool bIgnoreCreatures) const
{
    const FVector Delta = Goal - From;
    if (Goal.ContainsNaN() || FMath::Abs(Delta.Z) > 60)
        return false;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(CelestShieldCharge), false, this);

    const double Radius = GetCapsuleComponent()->GetScaledCapsuleRadius(),
                 Half = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    if (bIgnoreCreatures)
        CelestSpatialTargets::IgnoreCombatants(GetWorld(), From, Goal, FVector(Radius, Radius, Half + 90), Query,
                                               false);
    FHitResult Hit;
    if (GetWorld()->SweepSingleByChannel(Hit, From, Goal, FQuat::Identity, ECC_Pawn,
                                         FCollisionShape::MakeCapsule(Radius, Half - 2), Query))
        return false;
    const int32 Steps = FMath::Max(1, FMath::CeilToInt(Delta.Size2D() / 40.));
    for (int32 I = 0; I <= Steps; ++I)
    {
        const FVector P = From + Delta * (double(I) / Steps) - FVector(0, 0, Half);
        if (!GetWorld()->LineTraceSingleByChannel(Hit, P + FVector(0, 0, 45), P - FVector(0, 0, 90), ECC_Visibility,
                                                  Query) ||
            !GetCharacterMovement()->IsWalkable(Hit))
            return false;
    }
    return true;
}

void ACelestCharacter::StartShieldSkillCast(const FCelestSkillSummary &Skill, const FCelestProjectileRank &Rank,
                                            ACelestCreature *Target)
{
    if (!HasAuthority() || !Target || Rank.bCharge != (Skill.Number == 23 || Skill.Number == 95))
        return;
    CastingSkill = Skill.Number;
    CastAction.AttackRank = Rank;
    CastAction.Target = Target;
    Shield.bActive = true;
    bWantsToRun = false;
    if (Rank.bCharge)
    {
        if (const auto *S = GetPlayerState<ACelestPlayerState>())
            if (S->IsRooted())
            {
                CancelSkillCast();
                return;
            }
        FVector Surface;
        if (!CelestCombatRange::FacingSurface(Target, GetActorLocation(), Surface))
        {
            CancelSkillCast();
            return;
        }
        const FVector Direction = (Surface - GetActorLocation()).GetSafeNormal2D();
        Shield.Goal = GetActorLocation() +
                      Direction * FMath::Max(0., FVector::Dist2D(GetActorLocation(), Surface) - StopDistance);
        if (!ShieldPathSafe(Shield.Goal))
        {
            if (auto *PC = Cast<ACelestPlayerController>(GetController()))
                PC->ClientInventoryNotice(TEXT("Ansturm: Weg blockiert oder kein sicherer Boden."));
            CancelSkillCast();
            return;
        }
    }
    // Cast time is a delay before the authored attack, never an animation rate.
    Shield.Phase = 4;
    const double Delay = FMath::Max(0., Rank.CastSeconds);
    BeginSkillAction(Delay + (Rank.bCharge
                                  ? StartSeconds + FVector::Dist2D(GetActorLocation(), Shield.Goal) / ChargeSpeed +
                                        FinishImpactSeconds
                              : Skill.Number == 19 ? CelestShieldAnimation::BreakerContact(2)
                                                   : CelestShieldAnimation::ContactSeconds(Skill.Number)));
    if (Delay > 0)
        GetWorldTimerManager().SetTimer(CastAction.Timer, this, &ACelestCharacter::BeginShieldAnimation, Delay, false);
    else
        BeginShieldAnimation();
}

void ACelestCharacter::BeginShieldAnimation()
{
    auto *Target = CastAction.Target.Get();
    auto *S = GetPlayerState<ACelestPlayerState>();
    if (!HasAuthority() || !Shield.bActive || Shield.Phase != 4)
        return;
    if (!S || S->Health.Current <= 0 || !ValidateSkillTarget(Target, CastAction.AttackRank.RangeCentimeters) ||
        GetCharacterMovement()->IsFalling() || GetVelocity().SizeSquared2D() > 25)
    {
        CancelSkillCast();
        return;
    }
    // Manual phase completion in fixtures must also consume its delay timer.
    GetWorldTimerManager().ClearTimer(CastAction.Timer);
    if (CastAction.AttackRank.bCharge)
    {
        Shield.Phase = 1;
        MulticastShieldSkill(Target->GetActorLocation(), 1, float(StartClipSeconds / StartSeconds));
        GetWorldTimerManager().SetTimer(CastAction.Timer, this, &ACelestCharacter::BeginShieldCharge,
                                        float(StartSeconds), false);
    }
    else
    {
        Shield.Phase = 3;
        MulticastShieldSkill(Target->GetActorLocation(), CelestShieldAnimation::Phase(CastingSkill),
                             float(CelestShieldAnimation::Rate(CastingSkill)));
        GetWorldTimerManager().SetTimer(CastAction.Timer, this, &ACelestCharacter::CompleteShieldImpact,
                                        float(CelestShieldAnimation::ContactSeconds(CastingSkill)), false);
    }
}

void ACelestCharacter::BeginShieldCharge()
{
    auto *Target = CastAction.Target.Get();
    auto *S = GetPlayerState<ACelestPlayerState>();
    if (!Shield.bActive || Shield.Phase != 1 || !S || S->Health.Current <= 0 ||
        !ValidateSkillTarget(Target, CastAction.AttackRank.RangeCentimeters) || GetCharacterMovement()->IsFalling() ||
        GetVelocity().SizeSquared2D() > 25)
    {
        CancelSkillCast();
        return;
    }
    // Targets can approach or wander during the preparation animation. An old
    // destination may now lie inside their collision, so resolve it again.
    FVector Surface;
    if (!CelestCombatRange::FacingSurface(Target, GetActorLocation(), Surface))
    {
        CancelSkillCast();
        return;
    }
    const FVector Direction = (Surface - GetActorLocation()).GetSafeNormal2D();
    Shield.Goal =
        GetActorLocation() + Direction * FMath::Max(0., FVector::Dist2D(GetActorLocation(), Surface) - StopDistance);
    if (!ShieldPathSafe(Shield.Goal))
    {
        CancelSkillCast();
        return;
    }
    if (FVector::Dist2D(GetActorLocation(), Shield.Goal) < 5)
    {
        FinishShieldCharge();
        return;
    }
    Shield.Phase = 2;
    Shield.MoveStarted = GetWorld()->GetTimeSeconds();
    Shield.MoveDuration = FMath::Max(.1, FVector::Dist2D(GetActorLocation(), Shield.Goal) / ChargeSpeed);
    auto Motion = MakeShared<FRootMotionSource_MoveToForce>();
    Motion->InstanceName = TEXT("CelestShieldCharge");
    Motion->Priority = 500;
    Motion->AccumulateMode = ERootMotionAccumulateMode::Override;
    Motion->StartLocation = GetActorLocation();
    Motion->TargetLocation = Shield.Goal;
    Motion->Duration = float(Shield.MoveDuration);
    Motion->bRestrictSpeedToExpected = true;
    Motion->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
    Motion->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
    Shield.RootMotionId = GetCharacterMovement()->ApplyRootMotionSource(Motion);
    UE_LOG(LogTemp, Display,
           TEXT("[CelestShield] server charge start skill=%d from=%s goal=%s duration=%.3f source=%u"), CastingSkill,
           *GetActorLocation().ToString(), *Shield.Goal.ToString(), Shield.MoveDuration, uint32(Shield.RootMotionId));
    // For the run phase the third argument carries movement duration. The owner
    // applies the same source locally; ordinary root-motion corrections reconcile it.
    MulticastShieldSkill(Shield.Goal, 2, float(Shield.MoveDuration));
}

void ACelestCharacter::TickShieldCharge()
{
    if (!HasAuthority() || !Shield.bActive)
        return;
    auto *Target = CastAction.Target.Get();
    auto *S = GetPlayerState<ACelestPlayerState>();
    // Root-motion velocity is authored movement; ordinary player acceleration cancels it.
    if (!S || S->Health.Current <= 0 || !IsValid(Target) || Target->bDead || GetCharacterMovement()->IsFalling() ||
        !GetCharacterMovement()->GetCurrentAcceleration().IsNearlyZero())
    {
        UE_LOG(LogTemp, Display,
               TEXT("[CelestShield] interrupted phase=%d state=%d target=%d falling=%d acceleration=%s"),
               int32(Shield.Phase), S != nullptr, IsValid(Target), GetCharacterMovement()->IsFalling(),
               *GetCharacterMovement()->GetCurrentAcceleration().ToString());
        CancelSkillCast();
        return;
    }
    if (Shield.Phase != 2)
        return;
    const double Elapsed = GetWorld()->GetTimeSeconds() - Shield.MoveStarted;
    if (!ValidateSkillTarget(Target, CastAction.AttackRank.RangeCentimeters + 50))
    {
        CancelSkillCast();
        return;
    }
    // A moving enemy can meet the charge before its original destination.
    if (FVector::Dist2D(GetActorLocation(), Shield.Goal) <= 6 || ValidateSkillTarget(Target, StopDistance + 5))
    {
        FinishShieldCharge();
        return;
    }
    if (Elapsed > Shield.MoveDuration + .25)
    {
        UE_LOG(LogTemp, Display, TEXT("[CelestShield] movement timeout elapsed=%.3f duration=%.3f pos=%s goal=%s"),
               Elapsed, Shield.MoveDuration, *GetActorLocation().ToString(), *Shield.Goal.ToString());
        CancelSkillCast();
        return;
    }
}

void ACelestCharacter::FinishShieldCharge()
{
    auto *Movement = GetCharacterMovement();
    if (Shield.RootMotionId)
        Movement->RemoveRootMotionSourceByID(Shield.RootMotionId);
    Shield.RootMotionId = 0;
    Movement->StopMovementImmediately();
    auto *Target = CastAction.Target.Get();
    if (!ValidateSkillTarget(Target, ImpactRange))
    {
        CancelSkillCast();
        return;
    }
    Shield.Phase = 3;
    MulticastShieldSkill(Target->GetActorLocation(), 3, float(StrikeContactSeconds / FinishImpactSeconds));
    BeginSkillAction(FinishImpactSeconds);
    GetWorldTimerManager().SetTimer(CastAction.Timer, this, &ACelestCharacter::CompleteShieldImpact,
                                    float(FinishImpactSeconds), false);
}

void ACelestCharacter::CompleteShieldImpact()
{
    if (Shield.ComboNext > 0)
        return;
    if (!Shield.bActive || Shield.Phase != 3)
        return;
    // Charge acquisition range must never become a ranged damage check.
    if (CastAction.AttackRank.bCharge)
        CastAction.AttackRank.RangeCentimeters = ImpactRange;
    const bool Charge = CastAction.AttackRank.bCharge;
    CompleteSkillCast();
    if (Shield.ComboNext > 0)
        return;
    if (CastingSkill)
    {
        CancelSkillCast();
        return;
    }
    ResetShieldSkill();
    // Keep the unmodified recovery movement, but do not permit another skill to
    // inherit a pending impact or suppress manual movement after the hit.
    if (Charge)
        UE_LOG(LogTemp, Display, TEXT("[CelestShield] charge impact at %s"), *GetActorLocation().ToString());
}

void ACelestCharacter::ResetShieldSkill()
{
    if (Shield.ComboNext > 0)
        GetWorldTimerManager().ClearTimer(CastAction.Timer);
    Shield.ComboNext = 0;
    Shield.ComboLife = 0;
    Shield.ComboHit = {};
    if (Shield.RootMotionId)
    {
        GetCharacterMovement()->RemoveRootMotionSourceByID(Shield.RootMotionId);
        GetCharacterMovement()->StopMovementImmediately();
    }
    Shield = {};
}

void ACelestCharacter::ReleaseShieldComboHit()
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    auto *Target = CastAction.Target.Get();
    if (!HasAuthority() || !Shield.bActive || CastingSkill != 19 || Shield.ComboNext < 1 || Shield.ComboNext > 3)
        return;
    if (!S || !S->bCharacterLoaded || S->Health.Current <= 0 || S->CombatLifeId != Shield.ComboLife ||
        !ValidateSkillTarget(Target, CastAction.AttackRank.RangeCentimeters) || GetCharacterMovement()->IsFalling() ||
        GetVelocity().SizeSquared2D() > 25 || !GetCharacterMovement()->GetCurrentAcceleration().IsNearlyZero())
    {
        CancelSkillCast();
        return;
    }
    const int32 Index = Shield.ComboNext - 1;
    auto Hit = Shield.ComboHit;
    const double Share = CelestShieldAnimation::BreakerShare(Index);
    Hit.Parts.Physical *= Share;
    Hit.Parts.Magical *= Share;
    Hit.HitEffects.HealFlat *= Share;
    Hit.HitEffects.CreatureBonusBase *= Share;
    // The armor reduction belongs to the finishing strike, once per activation.
    if (Index < 2)
        Hit.Debuffs.Reset();
    ++Shield.ComboNext; // Fence reentrant callbacks before applying the hit.
    MulticastShieldSkill(Target->GetActorLocation(), uint8(20 + Index), 0);
    Target->TakeDamage(float(Hit.Parts.Total()), Hit, GetController(), this);
    UE_LOG(LogTemp, Display, TEXT("[CelestShield] breaker hit=%d share=%.2f raw=%.3f"), Index + 1, Share,
           Hit.Parts.Total());
    if (CastingSkill != 19 || !Shield.bActive)
        return;
    if (Index == 2)
    {
        FinishSkillAction();
        ResetShieldSkill();
        return;
    }
    GetWorldTimerManager().SetTimer(
        CastAction.Timer, this, &ACelestCharacter::ReleaseShieldComboHit,
        float(CelestShieldAnimation::BreakerContact(Index + 1) - CelestShieldAnimation::BreakerContact(Index)), false);
}

void ACelestCharacter::MulticastShieldSkill_Implementation(FVector Aim, uint8 Phase, float PlayRate)
{
    if (Phase == 24)
    {
        CelestBreakerVisual::Cancel(this);
        return;
    }
    if (Phase >= 20 && Phase <= 23)
    {
        CelestBreakerVisual::Contact(this, Phase == 23 ? 1 : int32(Phase) - 19);
        return;
    }
    if (Phase == 5 || Phase == 6)
        CelestBreakerVisual::Start(this, Aim, Phase == 6);
    if (!HasAuthority() && IsLocallyControlled())
    {
        if (Shield.RootMotionId)
            ResetShieldSkill();
        if (Phase == 2)
        {
            auto Motion = MakeShared<FRootMotionSource_MoveToForce>();
            Motion->InstanceName = TEXT("CelestShieldCharge");
            Motion->Priority = 500;
            Motion->AccumulateMode = ERootMotionAccumulateMode::Override;
            Motion->StartLocation = GetActorLocation();
            Motion->TargetLocation = Aim;
            Motion->Duration = FMath::Clamp(PlayRate, .1f, 3.f);
            Motion->bRestrictSpeedToExpected = true;
            Motion->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
            Motion->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
            Shield.RootMotionId = GetCharacterMovement()->ApplyRootMotionSource(Motion);
            UE_LOG(LogTemp, Display, TEXT("[CelestShield] owner charge start from=%s goal=%s duration=%.3f source=%u"),
                   *GetActorLocation().ToString(), *Aim.ToString(), double(Motion->Duration),
                   uint32(Shield.RootMotionId));
        }
    }
    if (Phase == 2)
        PlayRate = 1.2f;
    FRotator Facing = (Aim - GetActorLocation()).Rotation();
    Facing.Pitch = 0;
    Facing.Roll = 0;
    SetActorRotation(Facing);
    const TCHAR *Name = Phase == 0   ? TEXT("A_ShieldStrike_Quinn")
                        : Phase == 1 ? TEXT("A_ShieldStorm_Start_Quinn")
                        : Phase == 2 ? TEXT("A_ShieldStorm_Run_Quinn")
                                     : TEXT("A_ShieldStorm_Finish_Quinn");
    FString Path = FString::Printf(TEXT("/Game/Combat/Animations/Shield/%s.%s"), Name, Name);
    if (Phase == 5 || Phase == 6)
    {
        const TCHAR *Breaker = Phase == 5 ? TEXT("A_SwordShield_Slash_Quinn") : TEXT("A_SwordShield_Attack_Quinn");
        Path = FString::Printf(TEXT("/Game/Weapon_Shield_Animations/Animations/Downloads/%s.%s"), Breaker, Breaker);
    }
    if (auto *Clip = LoadObject<UAnimSequence>(nullptr, *Path))
        if (auto *Instance = GetMesh()->GetAnimInstance())
        {
            if (AttackMontage)
                Instance->Montage_Stop(.04f, AttackMontage);
            AttackMontage = Instance->PlaySlotAnimationAsDynamicMontage(
                Clip, TEXT("DefaultSlot"), .04f, .06f, FMath::Clamp(PlayRate, .01f, 10.f), Phase == 2 ? 100 : 1);
        }
}
