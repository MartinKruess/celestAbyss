#include "CelestCharacter.h"
#include "CelestOriginalRoll.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "CelestPlayerState.h"
#include "CelestCreature.h"
#include "CelestArrowProjectile.h"
#include "CelestBoundTether.h"
#include "CelestSkillDamage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/AnimSequence.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

void ACelestCharacter::StartBoundShot(const FCelestSkillSummary &Skill, const FCelestProjectileRank &Rank,
                                      ACelestCreature *Target)
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    if (!HasAuthority() || !S || S->IsRooted() || !ValidateSkillTarget(Target, Rank.RangeCentimeters))
        return;

    CancelHealingAura();
    CancelMeleeAutoAttack();
    CastingSkill = 53;
    CastAction.AttackRank = Rank;
    CastAction.Target = Target;
    BoundShot.bFirstReleased = false;
    BeginSkillAction(Rank.CastSeconds);
    MulticastArrowFacing(Target->GetActorLocation());
    if (Rank.CastSeconds <= 0)
        ReleaseBoundShot();
    else
        GetWorldTimerManager().SetTimer(CastAction.Timer, this, &ACelestCharacter::ReleaseBoundShot, Rank.CastSeconds,
                                        false);
}
void ACelestCharacter::ReleaseBoundShot()
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    auto *T = CastAction.Target.Get();
    const auto *Skill = S ? S->Skills.FindByPredicate([](const auto &V) { return V.Number == 53; }) : nullptr;
    if (!HasAuthority() || CastingSkill != 53 || BoundShot.bFirstReleased || !S || !Skill || Skill->LearnedLevel < 1 ||
        !S->bCharacterLoaded || S->bDead || S->Health.Current <= 0 || !S->CanUseSkill(*Skill) || S->IsRooted() ||
        !ValidateSkillTarget(T, CastAction.AttackRank.RangeCentimeters) || GetCharacterMovement()->IsFalling() ||
        GetVelocity().SizeSquared2D() > 25 || S->SkillCooldownRemaining(53, GetWorld()->GetTimeSeconds()) > 0)
    {
        CancelSkillCast();
        return;
    }
    CelestCombat::FDamageParts Raw;
    if (!S->CanPayAttackSkill(CastAction.AttackRank.Mana) ||
        !CelestSkillDamage::Physical(S, CastAction.AttackRank, 53, Raw))
    {
        CancelSkillCast();
        return;
    }
    BoundShot.Damage = Raw.Total();
    if (!FMath::IsFinite(BoundShot.Damage) || BoundShot.Damage <= 0)
    {
        CancelSkillCast();
        return;
    }
    const FVector Toward = (GetActorLocation() - T->GetActorLocation()).GetSafeNormal2D();
    const FVector Proposed = T->GetActorLocation() + Toward * CastAction.AttackRank.BoundAnchorOffset;
    FHitResult Ground;
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(this);
    Query.AddIgnoredActor(T);
    if (!GetWorld()->LineTraceSingleByChannel(Ground, Proposed + FVector(0, 0, 100), Proposed - FVector(0, 0, 1500),
                                              ECC_WorldStatic, Query) ||
        Ground.ImpactNormal.Z < .5)
    {
        CancelSkillCast();
        return;
    }
    BoundShot.AnchorPoint = Ground.ImpactPoint;
    auto *Arrow = SpawnArrow(T, BoundShot.Damage);
    if (!Arrow)
    {
        CancelSkillCast();
        return;
    }
    if (!S->PayAttackSkill(CastAction.AttackRank.Mana))
    {
        Arrow->Destroy();
        CancelSkillCast();
        return;
    }
    BoundShot.ActionId = S->BeginTargetPassiveAction(53);
    Arrow->AimAtLowestVisible(T);
    Arrow->SourceSkillNumber = 53;
    Arrow->HitEffects = CastAction.AttackRank.HitEffects;
    Arrow->PassiveSource = S;
    Arrow->PassiveActionId = BoundShot.ActionId;
    BoundShot.bFirstReleased = true;
    GetWorldTimerManager().ClearTimer(CastAction.Timer);
    const double Now = GetWorld()->GetTimeSeconds();
    S->RecordSkillCooldown(53, S->EffectiveSkillCooldown(CastAction.AttackRank.CooldownSeconds, 53), Now);
    S->StatsChanged.Broadcast();
    S->ForceNetUpdate();
    S->TriggerOwnAttackPassives();
    FActorSpawnParameters P;
    P.Owner = this;
    P.Instigator = this;
    P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    auto *Anchor = GetWorld()->SpawnActor<ACelestArrowProjectile>(Arrow->GetActorLocation(), FRotator::ZeroRotator, P);
    if (Anchor)
    {
        Anchor->SourceSkillNumber = 53;
        Anchor->LaunchAnchor(BoundShot.AnchorPoint);
        if (auto *Tether = GetWorld()->SpawnActor<ACelestBoundTether>(BoundShot.AnchorPoint, FRotator::ZeroRotator, P))
            Tether->Initialize(T, S, Arrow, Anchor, BoundShot.AnchorPoint, CastAction.AttackRank);
    }
    FinishSkillAction();
    BoundShot.bFirstReleased = false;
}
void ACelestCharacter::ResetBoundShot()
{
    BoundShot = {};
}
void ACelestCharacter::MulticastBoundRoll_Implementation(FVector Direction, float Duration, uint8 Variant)
{
    if (Duration <= 0)
    {
        FinishOriginalRoll();
        return;
    }
    OriginalRollVariant = Variant <= 3 ? Variant : 0;
    auto *Clip = CelestOriginalRoll::Clip(OriginalRollVariant);
    if (!Clip)
        return;
    StartRollCamera();
    bArrowFacingActive = false;
    SetActorRotation(Direction.Rotation());
    bOriginalRoll = true;
    OriginalRollStart = GetWorld()->GetTimeSeconds();
    if (HasAuthority() || IsLocallyControlled())
    {
        auto Motion = MakeShared<FRootMotionSource_CelestOriginalRoll>();
        Motion->InstanceName = TEXT("CelestOriginalRoll");
        Motion->Priority = 500;
        Motion->AccumulateMode = ERootMotionAccumulateMode::Override;
        Motion->Start = GetActorLocation();
        Motion->Heading = GetMesh()->GetComponentQuat();
        Motion->Duration = Duration;
        Motion->Variant = OriginalRollVariant;
        Motion->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::SetVelocity;
        Motion->FinishVelocityParams.SetVelocity = FVector::ZeroVector;
        DashRootMotionId = GetCharacterMovement()->ApplyRootMotionSource(Motion);
    }
    if (GetNetMode() == NM_DedicatedServer)
        return;
    auto *RollMesh = GetMesh();
    RollMeshLocation = RollMesh->GetRelativeLocation();
    RollAnimClass = RollMesh->GetAnimClass();
    bRollPostProcessDisabled = RollMesh->GetDisablePostProcessBlueprint();
    RollMesh->SetDisablePostProcessBlueprint(true);
    RollMesh->PlayAnimation(Clip, false);
    RollMesh->SetPlayRate(CelestOriginalRoll::PlayRate);
    RollMesh->SetPosition(CelestOriginalRoll::StartSeconds, false);
    RollMesh->SetRelativeLocation(
        RollMeshLocation - RollMesh->GetRelativeRotation().RotateVector(
                               CelestOriginalRoll::Offset(CelestOriginalRoll::StartSeconds, OriginalRollVariant)));
    if (auto *Single = RollMesh->GetSingleNodeInstance())
        Single->SetPlaying(false);
}
void ACelestCharacter::TickOriginalRoll()
{
    if (!bOriginalRoll)
    {
        // Ease back to normal follow before restoring lag settings, including while moving.
        if (auto *Arm = RollCameraArm.Get())
            Arm->CameraLagSpeed = FMath::Lerp(
                12.f, 300.f,
                FMath::Clamp(GetWorldTimerManager().GetTimerElapsed(RollCameraRestoreTimer) / .35f, 0.f, 1.f));
        return;
    }
    auto *Clip = CelestOriginalRoll::Clip(OriginalRollVariant);
    auto *S = GetPlayerState<ACelestPlayerState>();
    const float Time = CelestOriginalRoll::StartSeconds +
                       (GetWorld()->GetTimeSeconds() - OriginalRollStart) * CelestOriginalRoll::PlayRate;
    if (!Clip || !S || S->bDead || Time >= Clip->GetPlayLength())
    {
        FinishOriginalRoll();
        return;
    }
    if (GetNetMode() == NM_DedicatedServer)
        return;
    auto *RollMesh = GetMesh();
    RollMesh->SetPosition(Time, false);
    // Capsule travels the original XY curve; subtract only that same displacement
    // from the visual component, leaving every original bone key unchanged.
    RollMesh->SetRelativeLocation(RollMeshLocation - RollMesh->GetRelativeRotation().RotateVector(
                                                         CelestOriginalRoll::Offset(Time, OriginalRollVariant)));
}
void ACelestCharacter::FinishOriginalRoll()
{
    if (!bOriginalRoll)
        return;
    bOriginalRoll = false;
    if (GetNetMode() == NM_DedicatedServer)
        return;
    GetWorldTimerManager().SetTimer(RollCameraRestoreTimer, this, &ACelestCharacter::RestoreRollCamera, .35f, false);
    auto *RollMesh = GetMesh();
    RollMesh->SetRelativeLocation(RollMeshLocation);
    RollMesh->SetAnimInstanceClass(RollAnimClass);
    RollMesh->SetDisablePostProcessBlueprint(bRollPostProcessDisabled);
}

void ACelestCharacter::StartRollCamera()
{
    if (!IsLocallyControlled() || GetNetMode() == NM_DedicatedServer)
        return;
    GetWorldTimerManager().ClearTimer(RollCameraRestoreTimer);
    // A second roll during recovery keeps the original settings and stable anchor.
    if (auto *Existing = RollCameraArm.Get())
    {
        Existing->CameraLagSpeed = 12.f;
        return;
    }
    auto *Arm = FindComponentByClass<USpringArmComponent>();
    if (!Arm)
        return;
    RollCameraArm = Arm;
    RollCameraParent = Arm->GetAttachParent();
    RollCameraSocket = Arm->GetAttachSocketName();
    RollCameraRelative = Arm->GetRelativeTransform();
    bRollCameraLag = Arm->bEnableCameraLag;
    RollCameraLagSpeed = Arm->CameraLagSpeed;
    RollCameraLagMaxDistance = Arm->CameraLagMaxDistance;
    Arm->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::KeepWorldTransform);
    Arm->bEnableCameraLag = true;
    Arm->CameraLagSpeed = 12.f;
    Arm->CameraLagMaxDistance = 60.f;
}
void ACelestCharacter::RestoreRollCamera()
{
    GetWorldTimerManager().ClearTimer(RollCameraRestoreTimer);
    if (auto *Arm = RollCameraArm.Get())
    {
        if (auto *Parent = RollCameraParent.Get())
        {
            Arm->AttachToComponent(Parent, FAttachmentTransformRules::KeepRelativeTransform, RollCameraSocket);
            Arm->SetRelativeTransform(RollCameraRelative);
        }
        Arm->bEnableCameraLag = bRollCameraLag;
        Arm->CameraLagSpeed = RollCameraLagSpeed;
        Arm->CameraLagMaxDistance = RollCameraLagMaxDistance;
    }
    RollCameraArm.Reset();
    RollCameraParent.Reset();
}
