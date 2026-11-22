#include "CelestButcherPresentation.h"
#include "CelestButcherAutoAttackContact.h"
#include "CelestCharacter.h"
#include "CelestAdventurerExecution.h"
#include "CelestPlayerState.h"
#include "CelestRoguePresentation.h"
#include "CelestRogueExecution.h"
#include "CelestKnightWeapons.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RotationMatrix.h"
#include "TimerManager.h"

namespace
{
FQuat MirroredAdventurerBackRotation()
{
    // In spine_03 local space, Z runs across the back. Flipping the lateral
    // component preserves the original blade slope and clearance from the spine.
    const FQuat Original = FRotator(-58.318657, -144.552246, -47.213261).Quaternion();
    FVector PommelAxis = Original.GetAxisX();
    FVector BladeAxis = Original.GetAxisZ();
    PommelAxis.Z = -PommelAxis.Z;
    BladeAxis.Z = -BladeAxis.Z;
    return FRotationMatrix::MakeFromXZ(PommelAxis, BladeAxis).ToQuat();
}

void SpawnBladeWake(ACelestCharacter& Owner, const FVector& Center, const FVector& Along,
                    const FVector& Across, float Length, float Width, float Lifetime, bool bOrange)
{
    auto* Plane = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
    auto* Material = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Combat/VFX/WeaponEnergy/MI_WeaponBladeWake_Henker.MI_WeaponBladeWake_Henker"), nullptr, LOAD_NoWarn);
    if (!Plane || !Material)
        return;

    auto* Wake = NewObject<UStaticMeshComponent>(&Owner);
    Wake->SetMobility(EComponentMobility::Movable);
    Wake->SetStaticMesh(Plane);
    Wake->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Wake->SetCanEverAffectNavigation(false);
    Wake->SetCastShadow(false);
    Wake->RegisterComponent();
    Wake->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXY(Along, Across).ToQuat(),
                                      Center, FVector(Length / 100.f, Width / 100.f, 1.f)));
    auto* Dynamic = Wake->CreateDynamicMaterialInstance(0, Material);
    if (bOrange)
        Dynamic->SetVectorParameterValue(TEXT("EnergyTint"), FLinearColor(1.f, .24f, .025f));

    const auto FadeTimer = MakeShared<FTimerHandle>();
    FTimerDelegate Fade;
    const float Start = Owner.GetWorld()->GetTimeSeconds();
    Fade.BindWeakLambda(Wake, [Wake, Dynamic, Start, Lifetime, FadeTimer]() mutable
    {
        const float Age = Wake->GetWorld()->GetTimeSeconds() - Start;
        if (Age >= Lifetime)
        {
            Wake->GetWorld()->GetTimerManager().ClearTimer(*FadeTimer);
            Wake->DestroyComponent();
            return;
        }
        Dynamic->SetScalarParameterValue(TEXT("AgeFade"),
            FMath::Square(1.f - FMath::Clamp((Age - Lifetime * .25f) / (Lifetime * .75f), 0.f, 1.f)));
    });
    Owner.GetWorldTimerManager().SetTimer(*FadeTimer, Fade, .025f, true);
}
}

void ACelestCharacter::MulticastAdventurerAttackAnimation_Implementation(int32 SkillNumber, float PresentationSeconds)
{
    if (GetNetMode() == NM_DedicatedServer)
        return;

    const auto* State = GetPlayerState<ACelestPlayerState>();
    const TCHAR* RogueClip = State && CelestRogue::IsClass(State->Character.ClassKey) ? CelestRogue::SkillClip(SkillNumber) : nullptr;
    if (RogueClip)
    {
        auto* Clip = LoadObject<UAnimSequence>(nullptr, RogueClip);
        if (Clip && GetMesh()->GetAnimInstance())
        {
            if (CelestRogueExecution::HasTimedContacts(SkillNumber))
            {
                auto* Instance = GetMesh()->GetAnimInstance();
                const FName Slot(TEXT("DefaultSlot"));
                const float Blend = Instance->GetSlotMontageGlobalWeight(Slot) > KINDA_SMALL_NUMBER ? .06f : .04f;
                auto* Montage = UAnimMontage::CreateSlotAnimationAsDynamicMontage(Clip, Slot, Blend, .1f);
                if (!Montage) return;
                const float Prepare = float(CelestRogueExecution::PreparationSeconds(SkillNumber));
                const float Cast = FMath::IsFinite(PresentationSeconds) ? FMath::Max(0.f, PresentationSeconds) : 0.f;
                auto& Segments = Montage->SlotAnimTracks[0].AnimTrack.AnimSegments;
                FAnimSegment Execution = Segments[0];
                const float SourceRate = FMath::Max(.0001f, Clip->RateScale);
                Execution.AnimStartTime = Prepare;
                Execution.AnimPlayRate = 1.f / SourceRate;
                Execution.StartPos = Cast;
                Segments.Reset();
                if (Cast > 0.f)
                {
                    FAnimSegment Preparation = Execution;
                    Preparation.AnimStartTime = 0;
                    Preparation.AnimEndTime = Prepare;
                    Preparation.AnimPlayRate = Prepare / (Cast * SourceRate);
                    Preparation.StartPos = 0;
                    Segments.Add(Preparation);
                }
                Segments.Add(Execution);
                Montage->SetCompositeLength(Cast + Clip->GetPlayLength() - Prepare);
                if (Instance->Montage_Play(Montage) > 0.f)
                {
                    AttackMontage = Montage;
                    SkillMontage = Montage;
                    UpdateWeaponTransition(0.f);
                }
                return;
            }
            const float Rate = SkillNumber == 65 && FMath::IsFinite(PresentationSeconds) && PresentationSeconds > 0.f
                ? Clip->GetPlayLength() / PresentationSeconds : 1.f;
            AttackMontage = PlayCombatMontage(Clip, .04f, .10f, Rate);
        }
        return;
    }

    if (SkillNumber == 87 && State && CelestButcher::IsClass(State->Character.ClassKey))
    {
        constexpr TCHAR RotatingStrike[] =
            TEXT("/Game/Combat/Animations/CrystalGreataxe/Reviewed/A_Butcher_87_ChargeC.A_Butcher_87_ChargeC");
        if (auto* Clip = LoadObject<UAnimSequence>(nullptr, RotatingStrike, nullptr, LOAD_NoWarn))
        {
            AttackMontage = PlayCombatMontage(Clip, .04f, .15f);
            return;
        }
    }

    const TCHAR* ButcherClip = CelestButcher::AttackClip(SkillNumber);
    const TCHAR* AssetName = ButcherClip;
    switch (SkillNumber)
    {
    case 106: AssetName = TEXT("A_Adventurer_106_Game"); break;
    case 126: AssetName = TEXT("A_Great_Sword_High_Spin_Attack"); break;
    case 248: AssetName = TEXT("A_Great_Sword_Jump_Attack"); break;
    case 249: AssetName = TEXT("A_Great_Sword_Slide_Attack"); break;
    case 251: AssetName = TEXT("A_Adventurer_251_Game"); break;
    default: break;
    }
    if (!AssetName)
        return;
    if (GetMesh()->GetAnimInstance())
    {
        const FString Path = FString::Printf(TEXT("/Game/Combat/Animations/Adventurer/Candidates/%s.%s"), AssetName, AssetName);
        if (auto* Clip = LoadObject<UAnimSequence>(nullptr, *Path))
        {
            AttackMontage = PlayCombatMontage(
                Clip, .04f, .15f, ButcherClip ? 1.f : CelestAdventurerExecution::Rate);
            AdventurerWakeSkill = AttackMontage && (SkillNumber == 106 || SkillNumber == 126)
                ? SkillNumber : 0;
            AdventurerWakeSampleTime = -1.f;
        }
    }
}

void ACelestCharacter::UpdateAdventurerBladeWake()
{
    if (AdventurerWakeSkill == 0)
        return;

    const auto* State = GetPlayerState<ACelestPlayerState>();
    const auto* Instance = GetMesh()->GetAnimInstance();
    auto* Sword = FindObjectFast<UStaticMeshComponent>(this, FName(TEXT("AdventurerGreatsword")));
    if (!State || State->bDead || !Instance || !AttackMontage || !Instance->Montage_IsPlaying(AttackMontage))
    {
        AdventurerWakeSkill = 0;
        return;
    }
    if (!Sword || !Sword->IsVisible() || Sword->GetAttachSocketName() != FName(TEXT("hand_r")))
        return;

    const float Position = Instance->Montage_GetPosition(AttackMontage);
    const float Previous = AdventurerWakeSampleTime;
    if (AdventurerWakeSkill == 248)
    {
        // The two contact beats draw straight marks across a shared center.
        const FVector Right = GetActorRightVector();
        const FVector Up = FVector::UpVector;
        const FVector Center = GetActorLocation() + GetActorForwardVector() * 105.f;
        if (Previous < .45f && Position >= .45f)
            SpawnBladeWake(*this, Center, Right + Up, Right - Up, 105.f, 19.f, .48f, false);
        if (Previous < .69f && Position >= .69f)
            SpawnBladeWake(*this, Center, Right - Up, Right + Up, 105.f, 19.f, .32f, false);
        AdventurerWakeSampleTime = Position;
        return;
    }

    const bool bSpin = AdventurerWakeSkill == 126;
    const float Start = bSpin ? .32f : .90f;
    const float End = bSpin ? 1.40f : 1.46f;
    if (Previous >= 0.f && Position - Previous < .055f)
        return;

    const FTransform Transform = Sword->GetComponentTransform();
    const FVector Inner = Transform.TransformPosition(FVector(4.f, 0.f, 29.f));
    const FVector Outer = Transform.TransformPosition(FVector(2.f, 0.f, 108.f));
    const FVector Edge = (Inner + Outer) * .5f;
    const FVector Travel = Edge - AdventurerWakePreviousEdge;
    if (Previous >= Start && Position <= End && Travel.SizeSquared() >= 9.f && Travel.SizeSquared() < 16000.f)
        SpawnBladeWake(*this, (Edge + AdventurerWakePreviousEdge) * .5f, Travel, Outer - Inner,
                      Travel.Size() * 1.65f, 73.f, bSpin ? .15f : .19f, bSpin);

    AdventurerWakePreviousEdge = Edge;
    AdventurerWakeSampleTime = Position;
}

void UpdateTwoHandedWeapon(ACelestCharacter* Character, const ACelestPlayerState* State)
{
    const bool bButcher = CelestButcher::IsClass(State->Character.ClassKey);
    if (Character->GetNetMode() == NM_DedicatedServer ||
        (!bButcher && !State->Character.ClassKey.Equals(TEXT("adventurer"), ESearchCase::IgnoreCase)))
        return;

    auto* Body = Character->GetMesh();
    if (!Body || !Body->GetSkeletalMeshAsset())
        return;

    const FName Name(bButcher ? TEXT("ButcherCrystalGreataxe") : TEXT("AdventurerGreatsword"));
    UStaticMeshComponent* Sword = FindObjectFast<UStaticMeshComponent>(Character, Name);
    if (!Sword)
    {
        auto* Mesh = LoadObject<UStaticMesh>(nullptr,
            bButcher ? TEXT("/Game/Combat/Weapons/CrystalGreataxe/Draft/SM_CrystalGreataxe.SM_CrystalGreataxe")
                     : TEXT("/Game/Combat/Weapons/Adventurer/Draft/SM_AdventurerGreatsword.SM_AdventurerGreatsword"),
            nullptr, LOAD_NoWarn);
        if (!Mesh)
            return;
        Sword = NewObject<UStaticMeshComponent>(Character, Name);
        Character->AddInstanceComponent(Sword);
        Sword->SetStaticMesh(Mesh);
        Sword->SetMobility(EComponentMobility::Movable);
        Sword->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Sword->SetGenerateOverlapEvents(false);
        Sword->SetCanEverAffectNavigation(false);
        Sword->RegisterComponent();
    }

    const auto* Instance = Body->GetAnimInstance();
    const bool bAnimating = Instance && Instance->IsAnyMontagePlaying();
    const bool bDrawn = !State->bDead && Character->IsWeaponEquipped();
    const bool bDrawing = Character->bWeaponTransitionActive;
    const bool bPrepare = bDrawn && Character->BowPresentation <= 2 && (!bAnimating || bDrawing);
    if (bButcher)
    {
        const auto& Stance = CelestButcher::Stances[bDrawn ? (bPrepare ? 2 : 3) : 1];
        const FName Socket(Stance.Socket);
        const bool bSameSocket = Sword->GetAttachParent() == Body && Sword->GetAttachSocketName() == Socket;
        if (!bSameSocket)
            Sword->AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket);
        const FQuat TargetRotation = Stance.Rotation.Quaternion();
        const float Blend = 1.f - FMath::Exp(-24.f * Character->GetWorld()->GetDeltaSeconds());
        const FQuat Rotation = bSameSocket
            ? FQuat::Slerp(Sword->GetRelativeRotation().Quaternion(), TargetRotation, Blend)
            : TargetRotation;
        const FVector GripOffset = bDrawn
            ? Rotation.RotateVector(FVector(0., 0., CelestButcher::GripShiftCentimeters))
            : FVector::ZeroVector;
        Sword->SetRelativeLocationAndRotation(Stance.Position + GripOffset, Rotation);
        Sword->SetVisibility(Body->IsVisible(), true);
        return;
    }
    const FName Socket(bDrawn ? TEXT("hand_r") : TEXT("spine_03"));
    if (Sword->GetAttachSocketName() != Socket)
        Sword->AttachToComponent(Body, FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket);
    FQuat BladeRoll = FQuat::Identity;
    if (Character->AdventurerWakeSkill == 106 && Instance && Character->AttackMontage)
    {
        const float Frame = Instance->Montage_GetPosition(Character->AttackMontage) * 40.f;
        const float Degrees = Frame < 32.f ? 90.f * FMath::SmoothStep(13.f, 32.f, Frame)
            : Frame < 64.f ? 90.f
            : 90.f * (1.f - FMath::SmoothStep(64.f, 80.f, Frame));
        BladeRoll = FQuat(FVector::UpVector, FMath::DegreesToRadians(Degrees));
    }
    const auto CombatDock = CelestMeleeWeaponContact::GreatswordDock();
    Sword->SetRelativeLocationAndRotation(
        bPrepare ? FVector(-5.349102, 3.230129, -5.929521) :
        bDrawn ? CombatDock.GetLocation() : FVector(31.662637, -30.714115, 11.432868),
        bPrepare ? FRotator(7.139399, 90.344485, 11.026060).Quaternion() :
        bDrawn ? CombatDock.GetRotation() * BladeRoll
               : MirroredAdventurerBackRotation());
    Sword->SetVisibility(Body->IsVisible(), true);
}
