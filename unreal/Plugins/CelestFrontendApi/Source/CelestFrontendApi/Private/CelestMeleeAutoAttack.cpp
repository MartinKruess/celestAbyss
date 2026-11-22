#include "CelestMeleeAutoAttack.h"
#include "CelestButcherAutoAttackContact.h"
#include "CelestButcherPresentation.h"
#include "CelestCharacter.h"
#include "CelestCombatRange.h"
#include "CelestCombatHit.h"
#include "CelestCreature.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"

void ACelestCharacter::CancelMeleeAutoAttack()
{
    GetWorldTimerManager().ClearTimer(MeleeHitTimer);
    MeleeHitTarget.Reset();
    PendingMeleeHand = INDEX_NONE;
}
bool ACelestCharacter::TryMeleeAutoAttack(ACelestCreature *Target, bool bSilent)
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    if (!CanStartAutoAttack() || !CelestMeleeAuto::IsClass(S->Character.ClassKey))
        return false;
    const bool bCrystalGreataxe = CelestButcher::IsClass(S->Character.ClassKey) &&
        GetMesh()->GetSkeletalMeshAsset() && CelestButcherAutoAttack::LoadCombo();
    const double StartRange = bCrystalGreataxe ? CelestButcherAutoAttack::ApproachRange : CelestMeleeAuto::Range;
    if (!ValidateSkillTarget(Target, StartRange))
    {
        if (!bSilent)
            if (auto *PC = Cast<APlayerController>(GetController()))
                if (auto *Viewer = Cast<ACelestPlayerController>(PC))
                    Viewer->ClientInventoryNotice(
                        TEXT("Nahkampf: lebendes Ziel in Waffenreichweite und freie Sicht erforderlich."));
        return false;
    }
    if (CelestMeleeAuto::Damage(S->CombatStat(TEXT("physicalAttack")), false) <= 0)
        return false;
    const double RawSpeed = S->Stats.Get(TEXT("attackSpeed"));
    MeleeCycleSeconds = CelestMeleeAuto::Cycle(RawSpeed, S->DebuffAttackMultiplier());
    if (!FMath::IsFinite(MeleeCycleSeconds) || MeleeCycleSeconds <= 0)
        return false;
    CancelHealingAura();
    const double Now = GetWorld()->GetTimeSeconds();
    AutoAttack.Started(Now, MeleeCycleSeconds);
    if (Now > MeleeComboExpires)
        MeleeSwingIndex = 0;
    MeleeComboExpires = Now + MeleeCycleSeconds + .15;
    MeleeHitTarget = Target;
    PendingMeleeHand = 0;
    bWantsToRun = false;
    const float Delay = float(MeleeCycleSeconds * CelestMeleeAuto::FirstContactFraction);
    MulticastMeleeWindup(Target->GetActorLocation(), false, Delay, float(MeleeCycleSeconds), MeleeSwingIndex);
    if (bCrystalGreataxe)
    {
        const auto& Swing = CelestButcherAutoAttack::Swing(MeleeSwingIndex);
        const double Rate = Swing.Length() / MeleeCycleSeconds;
        FTimerManagerTimerParameters Timer;
        Timer.bLoop = true;
        Timer.bMaxOncePerFrame = true;
        Timer.FirstDelay = float((Swing.ContactStart - Swing.Start) / Rate);
        const auto CheckContact = FTimerDelegate::CreateWeakLambda(this, [
            this, Now, Rate, Swing, Index = MeleeSwingIndex, MeshOrigin = GetMesh()->GetComponentTransform(),
            CheckedThrough = Swing.ContactStart]() mutable
        {
            auto* CurrentTarget = MeleeHitTarget.Get();
            if (!CurrentTarget || CurrentTarget->bDead || CastingSkill || GetCharacterMovement()->IsFalling() ||
                GetVelocity().SizeSquared2D() > 25)
            {
                CancelMeleeAutoAttack();
                return;
            }
            const double Time = Swing.Start + (GetWorld()->GetTimeSeconds() - Now) * Rate;
            if (Time < Swing.ContactStart)
                return;
            const double Through = FMath::Min(Time, Swing.ContactEnd);
            if (CelestButcherAutoAttack::SweepBlade(*CurrentTarget, MeshOrigin, Index, CheckedThrough, Through))
                ReleaseMeleeAutoAttack();
            else if (Time >= Swing.ContactEnd)
                CancelMeleeAutoAttack();
            else
                CheckedThrough = Through;
        });
        GetWorldTimerManager().SetTimer(MeleeHitTimer, CheckContact, 1.f / 120.f, Timer);
    }
    else
        GetWorldTimerManager().SetTimer(MeleeHitTimer, this, &ACelestCharacter::ReleaseMeleeAutoAttack, Delay, false);
    MeleeSwingIndex = (MeleeSwingIndex + 1) % 3;
    return true;
}
void ACelestCharacter::ReleaseMeleeAutoAttack()
{
    auto *S = GetPlayerState<ACelestPlayerState>();
    auto *Target = MeleeHitTarget.Get();
    const int32 Hand = PendingMeleeHand;
    GetWorldTimerManager().ClearTimer(MeleeHitTimer);
    if (!HasAuthority() || Hand == INDEX_NONE || !S || !S->bCharacterLoaded || S->bDead || S->Health.Current <= 0 ||
        !CelestMeleeAuto::IsClass(S->Character.ClassKey) || S->IsStunned() || S->DebuffAttackMultiplier() <= 0 ||
        CastingSkill || GetWorldTimerManager().IsTimerActive(ArrowWaveTimer) ||
        GetWorld()->GetTimeSeconds() < AutoAttack.SkillUntil || GetCharacterMovement()->IsFalling() ||
        GetVelocity().SizeSquared2D() > 25 || !ValidateSkillTarget(Target, CelestMeleeAuto::Range) ||
        (AutoAttack.bEnabled && AutoAttackTarget.Get() != Target) ||
        (Hand == 1 && !CelestMeleeAuto::IsDual(S->Character.ClassKey)))
    {
        CancelMeleeAutoAttack();
        return;
    }
    const double Damage = CelestMeleeAuto::Damage(S->CombatStat(TEXT("physicalAttack")), Hand == 1);
    if (!FMath::IsFinite(Damage) || Damage <= 0)
    {
        CancelMeleeAutoAttack();
        return;
    }
    // Each hand is an independent direct physical attack, with its own hit/block/crit roll.
    auto Event = CelestCombat::HitEvent({Damage, 0}, S->Progress.Level);
    if (Hand == 0)
        MeleePassiveActionId = S->BeginTargetPassiveAction(0);
    Event.PassiveSource = S;
    Event.PassiveActionId = MeleePassiveActionId;
    const FVector TargetCenter = Target->GetComponentsBoundingBox().GetCenter();
    const float AppliedDamage = Target->TakeDamage(float(Damage), Event, GetController(), this);
    if (AppliedDamage > 0.f)
        MulticastMeleeContactCut(TargetCenter, Hand != 0);
    if (Hand == 0)
    {
        S->TriggerOwnAttackPassives();
        S->TriggerBasicAttackResourceGains();
    }
    UE_LOG(LogTemp, Display, TEXT("[CelestMeleeAuto] hand=%d raw=%.3f cycle=%.3f"), Hand, Damage, MeleeCycleSeconds);
    // TakeDamage can synchronously end combat, kill the target or remove the source.
    if (Hand == 0 && PendingMeleeHand == 0 && IsValid(Target) && !Target->bDead && S->bCharacterLoaded && !S->bDead &&
        CelestMeleeAuto::IsDual(S->Character.ClassKey))
    {
        PendingMeleeHand = 1;
        const float Delay = float(MeleeCycleSeconds * CelestMeleeAuto::OffHandSpacingFraction);
        MulticastMeleeWindup(Target->GetActorLocation(), true, Delay, float(MeleeCycleSeconds), 0);
        GetWorldTimerManager().SetTimer(MeleeHitTimer, this, &ACelestCharacter::ReleaseMeleeAutoAttack, Delay, false);
    }
    else
        CancelMeleeAutoAttack();
}
void ACelestCharacter::MulticastMeleeWindup_Implementation(FVector Aim, bool bOffHand, float HitDelay,
                                                           float CycleSeconds, uint8 SwingIndex)
{
    FRotator Facing = (Aim - GetActorLocation()).Rotation();
    Facing.Pitch = 0;
    Facing.Roll = 0;
    SetActorRotation(Facing);
    if (GetNetMode() == NM_DedicatedServer || IsSkillMontagePlaying())
        return;
    const auto *State = GetPlayerState<ACelestPlayerState>();
    const bool bAdventurer = State && State->Character.ClassKey.Equals(TEXT("adventurer"), ESearchCase::IgnoreCase);
    const bool bKnight = State && State->Character.ClassKey.Equals(TEXT("knight"), ESearchCase::IgnoreCase);
    const bool bButcher = State && State->Character.ClassKey.Equals(TEXT("butcher"), ESearchCase::IgnoreCase);
    if (bKnight && !bOffHand)
    {
        if (auto *Instance = GetMesh()->GetAnimInstance())
        {
            // Keep the full three-strike source across three authoritative attack cycles.
            if (AttackMontage && Instance->Montage_IsPlaying(AttackMontage))
                return;
            const TCHAR* ClipPath =
                TEXT("/Game/Combat/Animations/Shield/A_OneHand_ClubCombo_Quinn.A_OneHand_ClubCombo_Quinn");
            if (auto* Clip = LoadObject<UAnimSequence>(nullptr, ClipPath))
            {
                const float Rate = Clip->GetPlayLength() / FMath::Max(.03f, 3.f * CycleSeconds - .02f);
                AttackMontage =
                    PlayCombatMontage(Clip, .04f, .04f, Rate, 1, -1.f, true);
                if (AttackMontage)
                    return;
            }
        }
    }
    if ((bAdventurer || bButcher) && !bOffHand && CycleSeconds > 0.f)
    {
        auto* Instance = GetMesh()->GetAnimInstance();
        auto* Clip = CelestButcherAutoAttack::LoadCombo();
        if (Instance && Clip)
        {
            const auto& AxeSwing = CelestButcherAutoAttack::Swing(SwingIndex);
            const float DefaultSwingLength = Clip->GetPlayLength() / 3.f;
            const float SwingStart = bButcher ? float(AxeSwing.Start) : SwingIndex * DefaultSwingLength;
            const float Rate = (bButcher ? float(AxeSwing.Length()) : DefaultSwingLength) / CycleSeconds;
            if (SwingIndex == 0 || !AttackMontage || !Instance->Montage_IsPlaying(AttackMontage))
                AttackMontage = PlayCombatMontage(Clip, .12f, .12f, Rate, 1, 0.f, true);
            if (AttackMontage)
            {
                Instance->Montage_SetPosition(AttackMontage, SwingStart);
                Instance->Montage_SetPlayRate(AttackMontage, Rate);
                return;
            }
        }
    }
    MeleeAutoAttackSwing(bOffHand, HitDelay, CycleSeconds);
}

void ACelestCharacter::MulticastMeleeContactCut_Implementation(FVector_NetQuantize TargetCenter, bool bOffHand, bool bChargedStrike)
{
    if (GetNetMode() == NM_DedicatedServer)
        return;

    // Place the cosmetic cut on the cutting edge in the pose visible to this client.
    const FName WeaponNames[] = {
        bOffHand ? FName(TEXT("GladiatorAxeLeft")) : FName(TEXT("GladiatorAxeRight")),
        TEXT("ButcherCrystalGreataxe"), TEXT("KnightPrototypeSword"), TEXT("AdventurerGreatsword")
    };
    const FVector EdgePaths[][3] = {
        {FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector},
        {FVector(28., 0., 47.), FVector(42.88, 0., 69.19), FVector(30., 0., 88.)},
        {FVector(2.85, 0., 8.), FVector(1.95, 0., 65.), FVector(0., 0., 86.)},
        {FVector(4.1, 0., 16.), FVector(3., 0., 93.), FVector(0., 0., 122.)}
    };
    UStaticMeshComponent* Weapon = nullptr;
    FVector Contact;
    FVector Tangent;
    double ClosestSquared = TNumericLimits<double>::Max();
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(WeaponNames); ++Index)
    {
        auto* Candidate = FindObjectFast<UStaticMeshComponent>(this, WeaponNames[Index]);
        if (!Candidate || !Candidate->IsVisible())
            continue;

        for (const double Side : {-1., 1.})
        {
            for (int32 Segment = 0; Segment < 2; ++Segment)
            {
                FVector Start = EdgePaths[Index][Segment];
                FVector End = EdgePaths[Index][Segment + 1];
                if (Index == 0)
                {
                    if (!Candidate->DoesSocketExist(TEXT("BladeEdgeBase")) ||
                        !Candidate->DoesSocketExist(TEXT("BladeEdgeTip")))
                        break;
                    Start = Candidate->GetSocketLocation(TEXT("BladeEdgeBase"));
                    End = Candidate->GetSocketLocation(TEXT("BladeEdgeTip"));
                }
                else
                {
                    Start.X *= Side;
                    End.X *= Side;
                    Start = Candidate->GetComponentTransform().TransformPosition(Start);
                    End = Candidate->GetComponentTransform().TransformPosition(End);
                }

                const FVector Point = FMath::ClosestPointOnSegment(TargetCenter, Start, End);
                const double DistanceSquared = FVector::DistSquared(TargetCenter, Point);
                if (DistanceSquared < ClosestSquared && !Start.Equals(End))
                {
                    ClosestSquared = DistanceSquared;
                    Contact = Point;
                    Tangent = (End - Start).GetSafeNormal();
                    Weapon = Candidate;
                }
                if (Index == 0)
                    break;
            }
        }
    }
    if (!Weapon)
        return;

    auto* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto* Material = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Combat/VFX/WeaponEnergy/M_AutoAttackContactCut.M_AutoAttackContactCut"), nullptr, LOAD_NoWarn);
    if (!Plane || !Material)
        return;

    auto* Cut = NewObject<UStaticMeshComponent>(this);
    Cut->SetMobility(EComponentMobility::Movable);
    Cut->SetStaticMesh(Plane);
    Cut->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Cut->SetCastShadow(false);
    Cut->SetCanEverAffectNavigation(false);
    Cut->RegisterComponent();
    const FVector Across = Weapon->GetForwardVector();
    const FVector Normal = FVector::CrossProduct(Tangent, Across).GetSafeNormal();
    Cut->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXY(Tangent, Across).ToQuat(),
                                     Contact + Normal * .6, FVector(bChargedStrike ? .22 : .15, bChargedStrike ? .033 : .023, 1.)));
    Cut->AttachToComponent(Weapon, FAttachmentTransformRules::KeepWorldTransform);
    auto* Dynamic = Cut->CreateDynamicMaterialInstance(0, Material);

    constexpr double HoldSeconds = .10;
    constexpr double LifetimeSeconds = .50;
    const double StartedAt = GetWorld()->GetTimeSeconds();
    const auto Timer = MakeShared<FTimerHandle>();
    const TWeakObjectPtr<UStaticMeshComponent> WeakCut(Cut);
    const TWeakObjectPtr<UMaterialInstanceDynamic> WeakMaterial(Dynamic);
    GetWorldTimerManager().SetTimer(*Timer, FTimerDelegate::CreateWeakLambda(this,
        [this, WeakCut, WeakMaterial, StartedAt, Timer]
        {
            const double Age = GetWorld()->GetTimeSeconds() - StartedAt;
            auto* Component = WeakCut.Get();
            if (Age >= LifetimeSeconds || !Component)
            {
                GetWorldTimerManager().ClearTimer(*Timer);
                if (Component)
                    Component->DestroyComponent();
                return;
            }
            if (auto* Instance = WeakMaterial.Get())
                Instance->SetScalarParameterValue(TEXT("ContactFade"),
                    FMath::Square(1. - FMath::Clamp((Age - HoldSeconds) / (LifetimeSeconds - HoldSeconds), 0., 1.)));
        }), .016f, true);
}
