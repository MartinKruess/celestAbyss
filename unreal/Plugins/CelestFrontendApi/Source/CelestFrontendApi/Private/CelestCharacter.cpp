#include "CelestCharacter.h"
#include "CelestButcherPresentation.h"
#include "CelestBreakerVisual.h"
#include "CelestSoulVisual.h"
#include "CelestKnightWeapons.h"
#include "CelestRoguePresentation.h"
#include "CelestDevMapConfig.inl"
#include "CelestMeleeAutoAttack.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCreature.h"
#include "CelestTrainingTarget.h"
#include "CelestMagicProjectile.h"
#include "CelestArrowProjectile.h"
#include "CelestArrowFacing.h"
#include "CelestPrototypeBow.h"
#include "CelestBowPose.h"
#include "CelestPrototypeCrossbow.h"
#include "CelestCrossbowPose.h"
#include "CelestCombatRange.h"
#include "CelestMagicFlight.h"
#include "CelestAttackSpeed.h"
#include "CelestCometStyle.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimMontage.h"
#include "CelestBreathing.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/UnrealNetwork.h"

namespace
{
void UpdateNightHunterCrossbow(ACelestCharacter *Character, const ACelestPlayerState *State)
{
    if (Character->GetNetMode() == NM_DedicatedServer)
        return;
    TArray<AActor *> Attached;
    Character->GetAttachedActors(Attached);
    ACelestPrototypeCrossbow *Weapon = nullptr;
    for (auto *A : Attached)
        if (A->ActorHasTag(TEXT("NightHunterCrossbow")))
            Weapon = Cast<ACelestPrototypeCrossbow>(A);
    if (!CelestArrow::IsCrossbowClass(State->Character.ClassKey))
    {
        if (Weapon)
            Weapon->Destroy();
        return;
    }
    auto *Mesh = Character->GetMesh();
    if (!Mesh->GetSkeletalMeshAsset())
        return;
    if (!Weapon)
    {
        FActorSpawnParameters P;
        P.Owner = Character;
        P.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        Weapon = Character->GetWorld()->SpawnActor<ACelestPrototypeCrossbow>(Character->GetActorLocation(),
                                                                             Character->GetActorRotation(), P);
        if (!Weapon)
            return;
        Weapon->Tags.Add(TEXT("NightHunterCrossbow"));
    }
    const uint8 Presentation =
        Character->IsBeforeWeaponDrawGrip() ? 0 :
        Character->bOriginalRoll && Character->OriginalRollVariant == 2 ? 1 : Character->BowPresentation;
    const bool Running = Character->GetVelocity().SizeSquared2D() > 25;
    const uint8 Pose = Presentation == 0 ? 1 : Presentation >= 3 ? 4 : Presentation == 2 && Running ? 3 : 2;
    const FName Socket = Pose == 1 ? FName(TEXT("spine_03")) : FName(TEXT("hand_r"));
    if (Weapon->GetRootComponent()->GetAttachParent() != Mesh ||
        Weapon->GetRootComponent()->GetAttachSocketName() != Socket)
        Weapon->AttachToComponent(Mesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket);
    Weapon->SetActorRelativeTransform(CelestCrossbowPose::Dock(Pose));
    Weapon->SetSoulEnergy(Character->bSoulWeaponPose);
    const bool Loaded = Presentation != 3 && Presentation != 4;
    if (Weapon->bLoaded != Loaded)
    {
        Weapon->bLoaded = Loaded;
        Weapon->SetDrawAmount(1.f);
    }
    Weapon->SetActorHiddenInGame(!Mesh->IsVisible());
}
void UpdateHunterTestBow(ACelestCharacter *Character, const ACelestPlayerState *State)
{
    if (Character->GetNetMode() == NM_DedicatedServer)
        return;
    TArray<AActor *> Attached;
    Character->GetAttachedActors(Attached);
    ACelestPrototypeBow *Bow = nullptr;
    for (auto *A : Attached)
        if (A->ActorHasTag(TEXT("HunterTestBow")))
            Bow = Cast<ACelestPrototypeBow>(A);
    const bool Hunter = State->Character.ClassKey == TEXT("hunter") || State->Character.ClassKey == TEXT("archer");
    auto *Mesh = Character->GetMesh();
    if (!Hunter)
    {
        if (Bow)
            Bow->Destroy();
        return;
    }
    if (!Bow && Mesh->GetSkeletalMeshAsset() && Mesh->DoesSocketExist(TEXT("hand_l")))
    {
        FActorSpawnParameters Params;
        Params.Owner = Character;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        const FTransform Hand = Mesh->GetSocketTransform(TEXT("hand_l"));
        Bow = Character->GetWorld()->SpawnActor<ACelestPrototypeBow>(Hand.TransformPosition(FVector(7, 0, 0)),
                                                                     Character->GetActorRotation(), Params);
        if (Bow)
        {
            Bow->Tags.Add(TEXT("HunterTestBow"));
            Bow->AttachToComponent(Mesh, FAttachmentTransformRules::KeepWorldTransform, TEXT("hand_l"));
            Bow->HandDock = FTransform(FQuat(FVector::ForwardVector, PI), FVector(7, -3, 0));
            Bow->SetActorRelativeTransform(Bow->HandDock);
        }
    }
    if (Bow)
    {
        auto Anchor = [&](const TCHAR *Name, FVector Offset, FRotator Rotation) {
            for (auto *Component : Character->GetComponents())
                if (Component && Component->GetFName() == FName(Name))
                    return Cast<USceneComponent>(Component);
            auto *Component = NewObject<USceneComponent>(Character, FName(Name));
            Character->AddInstanceComponent(Component);
            Component->RegisterComponent();
            Component->SetWorldLocationAndRotation(Character->GetActorLocation() +
                                                       Character->GetActorQuat().RotateVector(Offset),
                                                   Character->GetActorRotation() + Rotation);
            Component->AttachToComponent(Mesh, FAttachmentTransformRules::KeepWorldTransform, TEXT("spine_03"));
            return Component;
        };
        auto *Back = Anchor(TEXT("Bow_BackAnchor"), FVector(-24, 0, 40), FRotator(25, 90, 0));
        Anchor(TEXT("Quiver_BackAnchor"), FVector(-26, 12, 48), FRotator(0, 0, -15));
        const bool Stowed =
            Character->IsBeforeWeaponDrawGrip() ||
            (Character->BowPresentation == 0 && !(Character->bOriginalRoll && Character->OriginalRollVariant == 1));
        USceneComponent *Parent = Stowed ? Back : Mesh;
        const FName Socket = Stowed ? NAME_None : FName(TEXT("hand_l"));
        if (Bow->GetRootComponent()->GetAttachParent() != Parent ||
            Bow->GetRootComponent()->GetAttachSocketName() != Socket)
        {
            Bow->AttachToComponent(Parent, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket);
            Bow->SetActorRelativeTransform(Stowed ? FTransform::Identity : Bow->HandDock);
        }
        if (!Stowed)
        {
            const bool Reviewed = Character->BowPresentation >= 2;
            const FQuat Rotation = Character->BowPresentation >= 3   ? CelestBowPose::FightRotation()
                                   : Character->BowPresentation == 2 ? CelestBowPose::PrepareRotation()
                                                                     : FQuat(FVector::ForwardVector, PI);
            Bow->SetActorRelativeTransform(FTransform(Rotation, Reviewed ? CelestBowPose::Palm() : FVector(7, -3, 0)));
        }
        const float Draw = Character->BowPresentation == 3   ? CelestBowPose::FightDraw
                           : Character->BowPresentation == 2 ? CelestBowPose::PrepareDraw
                                                             : 0.f;
        const float DrawNow = FMath::FInterpTo(Bow->DrawAmount, Draw, Character->GetWorld()->GetDeltaSeconds(),
                                               Character->BowPresentation == 4 ? 45.f : 24.f);
        if (!FMath::IsNearlyEqual(Bow->DrawAmount, DrawNow))
            Bow->SetDrawAmount(DrawNow);
        if (Character->BowPresentation == 4)
            for (auto *Component : Bow->GetComponents())
                if (auto *Part = Cast<UStaticMeshComponent>(Component))
                    if (Part->GetFName() == TEXT("NockedArrowShaft") || Part->GetFName() == TEXT("NockedArrowTip"))
                        Part->SetVisibility(false);
        Bow->SetActorHiddenInGame(!Mesh->IsVisible());
    }
}
} // namespace

ACelestCharacter::ACelestCharacter()
{
    PrimaryActorTick.bCanEverTick = true;
    GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
    ChargeOrb = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MagicChargeOrb"));
    ChargeOrb->SetupAttachment(GetMesh(), TEXT("hand_r"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> OrbMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    if (OrbMesh.Succeeded())
        ChargeOrb->SetStaticMesh(OrbMesh.Object);
    ChargeOrb->SetRelativeLocation(CelestMagic::PalmOffset(0));
    ChargeOrb->SetRelativeScale3D(FVector(CelestMagic::OrbScale));
    ChargeOrb->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ChargeOrb->SetCastShadow(false);
    ChargeOrb->SetAffectDistanceFieldLighting(false);
    ChargeHalo = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MagicChargeHalo"));
    ChargeHalo->SetupAttachment(ChargeOrb);
    if (OrbMesh.Succeeded())
        ChargeHalo->SetStaticMesh(OrbMesh.Object);
    ChargeHalo->SetRelativeScale3D(FVector(CelestMagic::CometHaloDiameterCm / CelestMagic::OrbDiameterCm));
    ChargeHalo->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ChargeHalo->SetCastShadow(false);
    ChargeHalo->SetAffectDistanceFieldLighting(false);
    ChargeOrb->SetVisibility(false, true);
}
void ACelestCharacter::BeginPlay()
{
    CelestBreakerVisual::Preload(this);
    Super::BeginPlay();
    if (!GetMesh()->GetPostProcessAnimBPClassToBeUsed())
    {
        if (auto *Layer = LoadClass<UAnimInstance>(
                nullptr, TEXT("/Game/Combat/Animations/ABP_CelestBreathing.ABP_CelestBreathing_C")))
            GetMesh()->SetOverridePostProcessAnimBP(Layer);
    }
    else if (!GetMesh()->GetPostProcessAnimBPClassToBeUsed()->IsChildOf(UCelestBreathingAnimInstance::StaticClass()))
        UE_LOG(LogTemp, Warning,
               TEXT("[CelestBreathing] Existing post-process graph retained; integrate breathing into that graph for "
                    "this mesh."));
    if (GetNetMode() != NM_DedicatedServer)
    {
        if (auto *Material = LoadObject<UMaterialInterface>(
                nullptr, TEXT("/Game/Combat/Materials/M_AutoAttackCometCore.M_AutoAttackCometCore"), nullptr,
                LOAD_NoWarn))
            ChargeOrb->SetMaterial(0, Material);
        if (auto *Material = LoadObject<UMaterialInterface>(
                nullptr, TEXT("/Game/Combat/Materials/M_AutoAttackCometGlow.M_AutoAttackCometGlow"), nullptr,
                LOAD_NoWarn))
            ChargeHalo->SetMaterial(0, Material);
    }
}
void ACelestCharacter::EndPlay(const EEndPlayReason::Type Reason)
{
    if (SoulVisual)
        SoulVisual->Destroy();
    RestoreRollCamera();
    TArray<AActor *> Attached;
    GetAttachedActors(Attached);
    for (auto *A : Attached)
        if (A->ActorHasTag(TEXT("HunterTestBow")))
            A->Destroy();
    CancelMeleeAutoAttack();
    GetWorldTimerManager().ClearTimer(HealingTimer);
    PendingHeals.Reset();
    GetWorldTimerManager().ClearTimer(ArrowWaveTimer);
    GetWorldTimerManager().ClearTimer(ReleaseTimer);
    GetWorldTimerManager().ClearTimer(ChargeTimer);
    GetWorldTimerManager().ClearTimer(CastAction.Timer);
    Super::EndPlay(Reason);
}
void ACelestCharacter::HideCharge()
{
    ChargeOrb->SetVisibility(false, true);
}
void ACelestCharacter::CastUnarmedMagic(ACelestCreature *Target)
{
    if (IsLocallyControlled())
        ServerCastUnarmedMagic(Target);
}
void ACelestCharacter::PreviewWindGesture()
{
    if (IsLocallyControlled())
        ServerPreviewWindGesture();
}
void ACelestCharacter::ServerPreviewWindGesture_Implementation()
{
    const auto *State = GetPlayerState<ACelestPlayerState>();
    if (!State || !State->bCharacterLoaded || State->Health.Current <= 0 || CastingSkill != 0 ||
        GetWorld()->GetTimeSeconds() < AutoAttack.SkillUntil)
        return;
    auto *PC = Cast<ACelestPlayerController>(GetController());
    if (GetVelocity().SizeSquared2D() > 25 || GetCharacterMovement()->IsFalling())
    {
        if (PC)
            PC->ClientInventoryNotice(TEXT("Fuer die Windvorschau bitte kurz stehen bleiben."));
        return;
    }
    auto *Animation = LoadObject<UAnimSequence>(
        nullptr, TEXT("/Game/Combat/Animations/Prototypes/A_WindPalmPush_Draft.A_WindPalmPush_Draft"));
    if (!Animation)
    {
        if (PC)
            PC->ClientInventoryNotice(TEXT("Der neue Windentwurf ist nicht installiert."));
        return;
    }
    bWantsToRun = false;
    BeginSkillAction(Animation->GetPlayLength());
    MulticastPreviewWindGesture();
}
void ACelestCharacter::MulticastPreviewWindGesture_Implementation()
{
    // Dedicated preview path: no charge orb, release timer, projectile or damage.
    if (auto *Animation = LoadObject<UAnimSequence>(
            nullptr, TEXT("/Game/Combat/Animations/Prototypes/A_WindPalmPush_Draft.A_WindPalmPush_Draft")))
        PlayCombatMontage(Animation, .02f, .10f);
}
bool ACelestCharacter::ValidateMagicTarget(ACelestCreature *Target) const
{
    return IsValid(Target) && !Target->bDead &&
           CelestCombatRange::VisibleWithin(const_cast<ACelestCharacter *>(this), Target, CelestCombatRange::Magic);
}
void ACelestCharacter::ServerCastUnarmedMagic_Implementation(ACelestCreature *Target)
{
    TryUnarmedMagic(Target, false);
}
void ACelestCharacter::ServerToggleAutoAttack_Implementation(ACelestCreature *Target)
{
    if (AutoAttack.bEnabled)
    {
        StopAutoAttack();
        return;
    }
    auto *State = GetPlayerState<ACelestPlayerState>();
    if (!State || !State->bCharacterLoaded || State->Health.Current <= 0 || !IsValid(Target) || Target->bDead ||
        Target->GetWorld() != GetWorld())
        return;
    if (!CelestMagic::IsMagicAutoAttackClass(State->Character.ClassKey) &&
        !CelestArrow::IsAutoAttackClass(State->Character.ClassKey) &&
        !CelestMeleeAuto::IsClass(State->Character.ClassKey))
    {
        if (auto *PC = Cast<ACelestPlayerController>(GetController()))
            PC->ClientInventoryNotice(TEXT("Fuer diese Klasse ist noch kein Autoangriff angeschlossen."));
        return;
    }
    AutoAttack.bEnabled = true;
    AutoAttackTarget = Target;
    if (auto *PC = Cast<ACelestPlayerController>(GetController()))
        PC->ClientInventoryNotice(TEXT("Auto-Attack an (Rechtsklick: aus)."));
}
void ACelestCharacter::ServerUpdateAutoAttackTarget_Implementation(ACelestCreature *Target)
{
    CancelMagicWindup();
    CancelSkillCast();
    if (!AutoAttack.bEnabled)
        return;
    if (!IsValid(Target) || Target->bDead || Target->GetWorld() != GetWorld())
    {
        StopAutoAttack();
        return;
    }
    CancelMagicWindup();
    AutoAttackTarget = Target;
}
void ACelestCharacter::StopAutoAttack()
{
    if (!HasAuthority())
        return;
    AutoAttack.bEnabled = false;
    AutoAttackTarget.Reset();
    CancelMagicWindup();
    CancelSkillCast();
    GetWorldTimerManager().ClearTimer(ArrowWaveTimer);
    PendingArrowWaves.Reset();
    ArrowWaveTarget.Reset();
    bCombatActionActive = false;
    bAutoAttackActive = false;
}
void ACelestCharacter::ServerCancelCombatAction_Implementation()
{
    StopAutoAttack();
}
void ACelestCharacter::CancelMagicWindup()
{
    CancelMeleeAutoAttack();
    if (!CastTarget.IsValid() && !GetWorldTimerManager().TimerExists(ReleaseTimer))
        return;
    GetWorldTimerManager().ClearTimer(ReleaseTimer);
    CastTarget.Reset();
    MulticastCancelMagicWindup();
}
void ACelestCharacter::MulticastCancelMagicWindup_Implementation()
{
    if (!HasAuthority() && Shield.RootMotionId)
        ResetShieldSkill();
    GetWorldTimerManager().ClearTimer(ChargeTimer);
    HideCharge();
    if (AttackMontage)
        if (auto *Instance = GetMesh()->GetAnimInstance())
            Instance->Montage_Stop(.06f, AttackMontage);
    AttackMontage = nullptr;
    ClearButcherShockwave();
}
bool ACelestCharacter::IsSkillMontagePlaying() const
{
    const auto* Instance = GetMesh()->GetAnimInstance();
    return Instance && SkillMontage.IsValid() && Instance->Montage_IsPlaying(SkillMontage.Get());
}

bool ACelestCharacter::IsWaitingForAdventurerWeaponDraw() const
{
    const auto* State = GetPlayerState<ACelestPlayerState>();
    if (!State || !State->Character.ClassKey.Equals(TEXT("adventurer"), ESearchCase::IgnoreCase))
        return false;

    // The controller can tick before the character sees the replicated ready pose.
    if (BowPresentation < 2 || PreviousDrawPresentation < 2)
        return true;
    const auto* Instance = GetMesh()->GetAnimInstance();
    const auto* Draw = WeaponDrawMontage.Get();
    return Instance && Draw && Instance->Montage_IsPlaying(Draw);
}

bool ACelestCharacter::IsBeforeWeaponDrawGrip() const
{
    const auto* Instance = GetMesh()->GetAnimInstance();
    const auto* Montage = WeaponDrawMontage.Get();
    return Instance && Montage && Instance->Montage_IsPlaying(Montage) &&
        Instance->Montage_GetPosition(Montage) < WeaponDrawGripTime;
}

UAnimMontage* ACelestCharacter::PlayCombatMontage(UAnimSequence* Clip, float BlendIn, float BlendOut,
                                                float PlayRate, int32 LoopCount, float BlendOutTriggerTime, bool bAutoAttack)
{
    auto* Instance = GetMesh()->GetAnimInstance();
    if (!Clip || !Instance || (bAutoAttack && IsSkillMontagePlaying()))
        return nullptr;

    // Give the outgoing pose time to blend when another combat clip takes over the slot.
    const FName Slot(TEXT("DefaultSlot"));
    const float Transition = Instance->GetSlotMontageGlobalWeight(Slot) > KINDA_SMALL_NUMBER
        ? FMath::Max(BlendIn, .06f) : BlendIn;
    auto* Montage = Instance->PlaySlotAnimationAsDynamicMontage(
        Clip, Slot, Transition, BlendOut, PlayRate, LoopCount, BlendOutTriggerTime);
    if (Montage && !bAutoAttack)
        SkillMontage = Montage;
    return Montage;
}

void ACelestCharacter::BeginSkillAction(double Duration)
{
    if (!HasAuthority() || !FMath::IsFinite(Duration) || Duration < 0)
        return;
    if (CastingSkill)
    {
        CastAction.Kind = CastAction.HealingLevel > 0 ? ECelestCastKind::Healing
                          : CastAction.BuffLevel > 0  ? ECelestCastKind::Buff
                                                      : ECelestCastKind::Attack;
        if (CastAction.Kind != ECelestCastKind::Attack)
            CastAction.AttackRank = FCelestProjectileRank{};
        if (CastAction.Kind != ECelestCastKind::Healing)
            CastAction.HealingLevel = 0;
        if (CastAction.Kind != ECelestCastKind::Buff)
        {
            CastAction.BuffLevel = 0;
        }
    }
    CancelMagicWindup();
    AutoAttack.SkillStarted(GetWorld()->GetTimeSeconds(), Duration);
    if (CastAction.Kind == ECelestCastKind::Attack)
    {
        const auto* State = GetPlayerState<ACelestPlayerState>();
        const bool bButcherAttack = State && CelestButcher::IsClass(State->Character.ClassKey) &&
            CelestButcher::AttackClip(CastingSkill);
        const bool bAdventurerAttack = State &&
            State->Character.ClassKey.Equals(TEXT("adventurer"), ESearchCase::IgnoreCase) &&
            (CastingSkill == 106 || CastingSkill == 126 || CastingSkill == 248 || CastingSkill == 249 || CastingSkill == 251);
        const bool bRogueAttack = State && CelestRogue::IsClass(State->Character.ClassKey) &&
            CelestRogue::ShouldStartSkillClip(CastingSkill, AreaSequence.bPaid, bShadowChargeAuthorized);
        if (bButcherAttack || bAdventurerAttack || bRogueAttack)
            MulticastAdventurerAttackAnimation(CastingSkill, bRogueAttack && CastingSkill == 65 ? float(Duration) : 0.f);
    }
    if (const auto *S = GetPlayerState<ACelestPlayerState>();
        S && CelestArrow::IsAutoAttackClass(S->Character.ClassKey) &&
        (CelestArrow::CanUseSkill(S->Character.ClassKey, CastingSkill) || CastingSkill == 53 ||
         CastAction.AttackRank.bPhysicalProjectile))
    {
        // A new shot owns the pose immediately, even during the previous shot's recovery.
        BowShotUntil = 0;
        BowPresentation = 3;
        ForceNetUpdate();
    }
}
bool ACelestCharacter::TryUnarmedMagic(ACelestCreature *Target, bool bSilent)
{
    auto *State = GetPlayerState<ACelestPlayerState>();
    auto *PC = Cast<ACelestPlayerController>(GetController());
    if (State && CelestMeleeAuto::IsClass(State->Character.ClassKey))
        return TryMeleeAutoAttack(Target, bSilent);
    if (State && CelestArrow::IsAutoAttackClass(State->Character.ClassKey))
        return TryArrowAutoAttack(Target, bSilent);
    if (!CanStartAutoAttack() || !CelestMagic::IsMagicAutoAttackClass(State->Character.ClassKey))
        return false;
    const double Now = GetWorld()->GetTimeSeconds();
    if (GetWorldTimerManager().TimerExists(ReleaseTimer))
        return false;
    if (!ValidateMagicTarget(Target))
    {
        if (!bSilent && PC)
            PC->ClientInventoryNotice(TEXT("Auto-Attack: Ziel braucht freie Sicht und hoechstens 10 Meter Abstand."));
        return false;
    }
    if (GetVelocity().SizeSquared2D() > 25 || GetCharacterMovement()->IsFalling())
        return false;
    auto *Animation = LoadObject<UAnimSequence>(nullptr, CelestMagic::AnimationPath(NextMagicVariant));
    if (!Animation)
        return false;
    // Preserve the source clips. Runtime attack speed and release share one rate.
    const double RawSpeed =
        State->Stats.Values.ContainsByPredicate([](const auto &V) { return V.Key == TEXT("attackSpeed"); })
            ? State->Stats.Get(TEXT("attackSpeed"))
            : 1.;
    const double Interval = CelestAttackSpeed::Interval(RawSpeed, CelestMagic::AutoAttacksPerSecond) /
                            FMath::Max(.001, State->DebuffAttackMultiplier());
    const float PlayRate =
        FMath::Max(1.f, Animation->GetPlayLength() / float((1. / CelestMagic::AutoAttacksPerSecond) * .9)) *
        float((1. / CelestMagic::AutoAttacksPerSecond) / Interval);
    ActiveMagicReleaseDelay = CelestMagic::ReleaseDelay(NextMagicVariant) / PlayRate;
    CancelHealingAura();
    CastTarget = Target;
    bWantsToRun = false;
    AutoAttack.Started(Now, Interval);
    ActiveMagicVariant = NextMagicVariant;
    MulticastMagicWindup(Target->GetActorLocation(), ActiveMagicVariant, PlayRate);
    GetWorldTimerManager().SetTimer(ReleaseTimer, this, &ACelestCharacter::ReleaseMagicProjectile,
                                    ActiveMagicReleaseDelay, false);
    UE_LOG(LogTemp, Display,
           TEXT("[CelestAutoAttack] windup variant=%d time=%.4f interval=%.4f rate=%.4f release=%.4f"),
           ActiveMagicVariant, Now, Interval, PlayRate, ActiveMagicReleaseDelay);
    return true;
}
void ACelestCharacter::MulticastMagicWindup_Implementation(FVector Aim, uint8 Variant, float PlayRate)
{
    FRotator Facing = (Aim - GetActorLocation()).Rotation();
    Facing.Pitch = 0;
    Facing.Roll = 0;
    SetActorRotation(Facing);
    if (auto *Animation = LoadObject<UAnimSequence>(nullptr, CelestMagic::AnimationPath(Variant)))
        if (auto* Montage = PlayCombatMontage(Animation, .04f, .08f, PlayRate, 1, -1.f, true))
            AttackMontage = Montage;
    ChargeOrb->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale,
                                 CelestMagic::CastingHand(Variant));
    ChargeOrb->SetRelativeLocation(CelestMagic::PalmOffset(Variant));
    if (GetNetMode() != NM_DedicatedServer)
        if (auto *State = GetPlayerState<ACelestPlayerState>())
        {
            const uint8 Style = CelestMagic::CometStyleForClass(State->Character.ClassKey);
            CelestMagic::ApplyCometStyle(ChargeOrb, Style, TEXT("Core"));
            CelestMagic::ApplyCometStyle(ChargeHalo, Style, TEXT("Glow"));
        }
    ChargeOrb->SetVisibility(true, true);
    GetWorldTimerManager().SetTimer(ChargeTimer, this, &ACelestCharacter::HideCharge,
                                    CelestMagic::ReleaseDelay(Variant) / PlayRate, false);
}
void ACelestCharacter::ReleaseMagicProjectile()
{
    auto *Target = CastTarget.Get();
    CastTarget.Reset();
    auto *State = GetPlayerState<ACelestPlayerState>();
    if (!HasAuthority() || !State || State->Health.Current <= 0 || !ValidateMagicTarget(Target) ||
        GetVelocity().SizeSquared2D() > 25 || GetCharacterMovement()->IsFalling())
        return;
    const double Damage = State->CombatStat(TEXT("magicalAttack"));
    if (!FMath::IsFinite(Damage) || Damage <= 0)
        return;
    FActorSpawnParameters Params;
    Params.Owner = this;
    Params.Instigator = this;
    Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    const FVector Origin = ChargeOrb->GetComponentLocation();
    FVector Aim = Target->GetActorLocation(), SurfaceNormal = FVector::ZeroVector;
    FHitResult Surface;
    FCollisionQueryParams Query;
    Query.AddIgnoredActor(this);
    // Choose one surface point from the character centre, independent of the
    // variant's hand position. End half a centimetre inside sphere contact.
    if (GetWorld()->LineTraceSingleByChannel(Surface, GetActorLocation(), Aim, ECC_Visibility, Query) &&
        Surface.GetActor() == Target)
    {
        SurfaceNormal = Surface.ImpactNormal;
        Aim = Surface.ImpactPoint + SurfaceNormal * 7.5;
    }
    if (auto *Projectile = GetWorld()->SpawnActor<ACelestMagicProjectile>(Origin, (Aim - Origin).Rotation(), Params))
    {
        Projectile->PassiveSource = State;
        Projectile->PassiveActionId = State->BeginTargetPassiveAction(0);
        Projectile->LaunchHoming(Aim, Target, Damage, CelestMagic::AttackRange, ActiveMagicVariant, SurfaceNormal,
                                 CelestMagic::CometStyleForClass(State->Character.ClassKey));
        // Capture the projectile's original endpoint first, then let the opt-in
        // target react to the actual release. Homing then follows its new position.
        if (auto *Training = Cast<ACelestTrainingTarget>(Target))
            Training->OnProjectileLaunchedFrom(GetActorLocation());
        NextMagicVariant = (ActiveMagicVariant + 1) % 3;
        State->TriggerOwnAttackPassives();
        State->TriggerBasicAttackResourceGains();
    }
}
void ACelestCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty> &OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACelestCharacter, bWantsToRun);
    DOREPLIFETIME(ACelestCharacter, bSitting);
    DOREPLIFETIME_CONDITION(ACelestCharacter, bCombatActionActive, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ACelestCharacter, bAutoAttackActive, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ACelestCharacter, SoulMarkedTarget, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ACelestCharacter, SoulMarkUntil, COND_OwnerOnly);
    DOREPLIFETIME_CONDITION(ACelestCharacter, SoulCount, COND_OwnerOnly);
    DOREPLIFETIME(ACelestCharacter, bSoulWeaponPose);
    DOREPLIFETIME_CONDITION(ACelestCharacter, CastingSkill, COND_OwnerOnly);
    DOREPLIFETIME(ACelestCharacter, BowPresentation);
}
void ACelestCharacter::SetRunning(bool Requested)
{
    if (!IsLocallyControlled())
        return;
    bWantsToRun = Requested;
    ServerSetRunning(Requested);
}
void ACelestCharacter::ServerSetRunning_Implementation(bool Requested)
{
    const auto *State = GetPlayerState<ACelestPlayerState>();
    bWantsToRun =
        Requested && State && State->bCharacterLoaded && State->Health.Current > 0 && State->Stamina.Current > 0;
    ForceNetUpdate();
}
void ACelestCharacter::Tick(float Seconds)
{
    Super::Tick(Seconds);
    EnforceDebuffControls();
    auto *State = GetPlayerState<ACelestPlayerState>();
    if (!State || !State->bCharacterLoaded)
        return;
    UpdateSoulPresentation(Seconds);
    if (HasAuthority())
    {
        if (CastingSkill==250 && (State->bDead || State->IsStunned() || State->IsSilenced() || bDashActive ||
            !CastAction.SupportTarget.IsValid() || GetVelocity().SizeSquared2D()>25. ||
            GetCharacterMovement()->IsFalling() || !GetCharacterMovement()->GetCurrentAcceleration().IsNearlyZero()))
            CancelSkillCast();
        if (bSitting && (State->bDead || State->Health.Current <= 0 || CastingSkill || bDashActive ||
                         AutoAttack.bEnabled || !GetCharacterMovement()->IsMovingOnGround() ||
                         GetVelocity().SizeSquared2D() > 25.))
            SetSitting(false);
        uint8 Next = 0;
        const double Now = GetWorld()->GetTimeSeconds();
        const bool bButcher = CelestButcher::IsClass(State->Character.ClassKey);
        const bool bRogue = CelestRogue::IsClass(State->Character.ClassKey);
        if ((State->Character.ClassKey.Equals(TEXT("knight"), ESearchCase::IgnoreCase) ||
             State->Character.ClassKey.Equals(TEXT("adventurer"), ESearchCase::IgnoreCase) ||
             bButcher || bRogue) && !State->bDead &&
            State->Health.Current > 0)
        {
            // A Butcher cast without a swing does not request the fight stance.
            const bool bAnimatedCast = CastingSkill != 0 &&
                (!bButcher || (CastAction.Kind == ECelestCastKind::Attack &&
                    (CelestButcher::AttackClip(CastingSkill) || CastingSkill == CelestButcher::ShockwaveSkill ||
                     CelestButcher::IsGroundSlam(CastingSkill) || CelestButcher::UsesDirectStrikePresentation(CastingSkill))));
            const bool bUseFightPose = AutoAttack.bEnabled || PendingMeleeHand != INDEX_NONE || bAnimatedCast;
            // Locomotion must not sheath a weapon while the target remains selected.
            const bool bField = bButcher || (bRogue && (!GetWorld()->GetMapName().EndsWith(TEXT("Lvl_ThirdPerson")) ||
                GetActorLocation().X >= CelestDevMap::cityBoundaryX));
            Next = bUseFightPose ? 3 : bBowTargetSelected ? 2 : bField ? 1 : 0;
        }
        if (CelestArrow::IsAutoAttackClass(State->Character.ClassKey) && !State->bDead && State->Health.Current > 0)
        {
            if (BowObservedHealth >= 0 && State->Health.Current < BowObservedHealth)
                BowReadyUntil = Now + 5.;
            const bool Busy =
                AutoAttack.bEnabled || CastingSkill != 0 || GetWorldTimerManager().IsTimerActive(ArrowWaveTimer);
            if (Busy)
                BowReadyUntil = Now + 5.;
            const bool Aiming = CastingSkill != 0 && (CelestArrow::IsSkill(CastingSkill) || CastingSkill == 53 ||
                                                      CastAction.AttackRank.bPhysicalProjectile);
            Next = Aiming                                        ? 3
                   : Now < BowShotUntil                          ? (BowPresentation == 4 ? 4 : 3)
                   : Busy                                        ? 2
                   : (bBowTargetSelected || Now < BowReadyUntil) ? 1
                                                                 : 0;
        }
        BowObservedHealth = State->Health.Current;
        if (bSoulWeaponPose && CastingSkill != 185 && CastingSkill != 186 && Now >= BowShotUntil)
        {
            bSoulWeaponPose = false;
            ForceNetUpdate();
        }
        if (BowPresentation != Next)
        {
            BowPresentation = Next;
            ForceNetUpdate();
        }
    }
    if (GetNetMode() != NM_DedicatedServer)
    {
        const FString& ClassKey = State->Character.ClassKey;
        const bool bRanged = CelestArrow::IsAutoAttackClass(ClassKey);
        const uint8 ReadyPose = bRanged ? 1 : 2;
        const bool bEnteredReady = PreviousDrawPresentation < ReadyPose && BowPresentation == ReadyPose;
        const bool bAdventurer = ClassKey.Equals(TEXT("adventurer"), ESearchCase::IgnoreCase);
        const bool bRogue = CelestRogue::IsClass(ClassKey);
        if ((bAdventurer || bRogue) && BowPresentation < ReadyPose)
        {
            if (auto* Instance = GetMesh()->GetAnimInstance())
                if (auto* Draw = WeaponDrawMontage.Get(); Draw && Instance->Montage_IsPlaying(Draw))
                    Instance->Montage_Stop(.12f, Draw);
            WeaponDrawMontage.Reset();
        }
        PreviousDrawPresentation = BowPresentation;
        if (bEnteredReady && !State->bDead)
        {
            const TCHAR* Name = bRanged ? TEXT("A_Draw_BowCrossbow")
                : bRogue ? TEXT("A_Draw_DualDaggers_InPlace")
                : ClassKey.Equals(TEXT("knight"), ESearchCase::IgnoreCase) ? TEXT("A_Draw_Knight")
                : bAdventurer ? TEXT("A_Draw_Adventurer")
                : nullptr;
            if (Name && GetMesh()->GetAnimInstance() && !GetMesh()->GetAnimInstance()->IsAnyMontagePlaying())
            {
                const FString Path = FString::Printf(TEXT("/Game/Combat/Animations/WeaponDraw/%s.%s"), Name, Name);
                if (auto* Clip = LoadObject<UAnimSequence>(nullptr, *Path))
                {
                    const auto* Grip = Clip->AuthoredSyncMarkers.FindByPredicate([](const FAnimSyncMarker& Marker) {
                        return Marker.MarkerName == FName(TEXT("WeaponDrawGrip"));
                    });
                    // The original Abenteurer package has no grip marker. The back
                    // dock is measured against this same hand pose.
                    const float AuthoredGrip = bAdventurer ? 60.f / 88.f : bRogue ? 126.f / 96.f : 0.f;
                    WeaponDrawGripTime = Grip ? Grip->Time : AuthoredGrip;
                    WeaponDrawMontage = PlayCombatMontage(Clip, .08f, .15f);
                }
            }
        }
    }

    UpdateStealthVisibility();
    UpdateHunterTestBow(this, State);
    UpdateNightHunterCrossbow(this, State);
    UpdateKnightWeapons(this, State);
    if (!ButcherShockwaveMontage ||
        !FindObjectFast<UStaticMeshComponent>(this, FName(TEXT("ButcherCrystalGreataxe"))))
        UpdateTwoHandedWeapon(this, State);
    UpdateButcherShockwave();
    UpdateAdventurerBladeWake();
    if (HasAuthority())
        TickDash();
    TickOriginalRoll();
    ApplyDeathState();
    if (State->bDead)
    {
        bArrowFacingActive = false;
        return;
    }
    if (bArrowFacingActive)
    {
        if (GetVelocity().SizeSquared2D() > 25 || GetCharacterMovement()->IsFalling())
            bArrowFacingActive = false;
        else
        {
            FRotator Facing = GetActorRotation();
            Facing.Yaw = CelestArrowFacing::Step(Facing.Yaw, ArrowFacingYaw, Seconds);
            Facing.Pitch = Facing.Roll = 0;
            SetActorRotation(Facing);
            if (FMath::Abs(FMath::FindDeltaAngleDegrees(Facing.Yaw, ArrowFacingYaw)) < .1)
                bArrowFacingActive = false;
        }
    }
    if (SelfBuffMontage &&
        (State->Health.Current <= 0 || GetVelocity().SizeSquared2D() > 25 || GetCharacterMovement()->IsFalling()))
    {
        if (auto *Instance = GetMesh()->GetAnimInstance())
            Instance->Montage_Stop(.06f, SelfBuffMontage);
        SelfBuffMontage = nullptr;
    }
    if (HasAuthority())
    {
        bAutoAttackActive = AutoAttack.bEnabled;
        bCombatActionActive = bDashActive || AutoAttack.bEnabled || CastingSkill != 0 || CastTarget.IsValid() ||
                              PendingMeleeHand != INDEX_NONE || GetWorldTimerManager().IsTimerActive(ArrowWaveTimer);
        if (State->Health.Current <= 0)
            StopAutoAttack();
        else
        {
            if (GetCharacterMovement()->IsFalling() ||
                (!Shield.bActive && !bDashActive && GetVelocity().SizeSquared2D() > 25))
            {
                CancelMagicWindup();
                CancelSkillCast();
            }
            if (Shield.bActive)
                TickShieldCharge();
            if (AutoAttack.bEnabled)
            {
                if (!AutoAttackTarget.IsValid() || AutoAttackTarget->bDead)
                    StopAutoAttack();
                else
                    TryUnarmedMagic(AutoAttackTarget.Get(), true);
            }
        }
    }
    auto *Movement = GetCharacterMovement();
    if (HasAuthority() && State->Stamina.Current <= 0 && bWantsToRun)
    {
        bWantsToRun = false;
        ForceNetUpdate();
    }
    const bool Running = bWantsToRun && State->Stamina.Current > 0 && State->Health.Current > 0;
    const float SpeedFactor = FMath::Max(.1, State->Stats.Get(TEXT("movementSpeed")));
    // Buff rating points are absolute centimetres per second, shared by both modes.
    Movement->MaxWalkSpeed =
        ((Running ? 600.f : 450.f) * SpeedFactor * (1. + State->MovementBuffFraction) + State->MovementBuffPoints) *
        State->DebuffMovementMultiplier();
    if (HasAuthority())
        State->AdvanceStamina(Seconds, Running && Movement->IsMovingOnGround() && GetVelocity().SizeSquared2D() > 1,
                              Movement->IsFalling());
}
bool ACelestCharacter::CanJumpInternal_Implementation() const
{
    const auto *State = GetPlayerState<ACelestPlayerState>();
    return State && !State->IsRooted() && State->bCharacterLoaded && State->Health.Current > 0 &&
           State->Stamina.bReady && State->Stamina.Current + 1e-9 >= .05 && Super::CanJumpInternal_Implementation();
}
void ACelestCharacter::OnJumped_Implementation()
{
    if (HasAuthority())
        if (auto *State = GetPlayerState<ACelestPlayerState>())
            State->SpendJumpStamina();
    Super::OnJumped_Implementation();
}

void ACelestCharacter::EnforceDebuffControls()
{
    const auto *S = GetPlayerState<ACelestPlayerState>();
    if (!S)
        return;
    if (CastingSkill == 99)
        ConsumeMovementInputVector();
    if (S->IsRooted())
    {
        ConsumeMovementInputVector();
        GetCharacterMovement()->StopMovementImmediately();
        if (HasAuthority() && Shield.bActive && CastAction.AttackRank.bCharge)
            CancelSkillCast();
        if (HasAuthority() && bDashActive)
            CancelDash();
    }
    if (!HasAuthority())
        return;
    if (S->IsStunned())
    {
        CancelHealingAura();
        StopAutoAttack();
        return;
    }
    if (auto *Forced = S->ForcedAttackTarget())
    {
        CancelHealingAura();
        CancelSkillCast();
        if (auto *Creature = Cast<ACelestCreature>(Forced))
        {
            if (AutoAttackTarget.Get() != Creature)
                CancelMagicWindup();
            AutoAttack.bEnabled = true;
            AutoAttackTarget = Creature;
        }
        else
            StopAutoAttack();
    }
    if (S->IsSilenced())
    {
        CancelHealingAura();
        if (const auto *Skill = S->Skills.FindByPredicate([&](const auto &V) { return V.Number == CastingSkill; }))
            if (!S->CanUseSkill(*Skill))
                CancelSkillCast();
    }
}

bool ACelestCharacter::CanStartAutoAttack() const
{
    const auto *State = GetPlayerState<ACelestPlayerState>();
    return HasAuthority() && State && State->bCharacterLoaded && !State->bDead && State->Health.Current > 0 &&
           !State->IsStunned() && State->DebuffAttackMultiplier() > 0 && CastingSkill == 0 &&
           PendingMeleeHand == INDEX_NONE && !GetWorldTimerManager().IsTimerActive(ArrowWaveTimer) &&
           !GetCharacterMovement()->IsFalling() && GetVelocity().SizeSquared2D() <= 25 &&
           AutoAttack.CanStart(GetWorld()->GetTimeSeconds());
}
