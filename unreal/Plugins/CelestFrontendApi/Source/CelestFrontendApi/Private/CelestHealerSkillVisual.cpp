#include "CelestHealerSkillVisual.h"
#include "CelestBatchArea.h"
#include "CelestDebuffs.h"
#include "CelestLightSword.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SplineComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
    const TCHAR* PlanePath = TEXT("/Engine/BasicShapes/Plane.Plane");
    constexpr double FieldRadius = 750.;
    constexpr double Sweep = .66;

    double Clock(const UWorld* World)
    {
        if (const auto* State = World->GetGameState())
            return State->GetServerWorldTimeSeconds();
        return World->GetTimeSeconds();
    }

    void Configure(UStaticMeshComponent* Component)
    {
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetGenerateOverlapEvents(false);
        Component->SetCanEverAffectNavigation(false);
        Component->SetCastShadow(false);
    }

    FVector TamingGround(AActor* Creature)
    {
        return Creature->GetActorLocation() - FVector(0, 0, Creature->GetSimpleCollisionHalfHeight() - 2.);
    }
}

UCelestFreezeVisual::UCelestFreezeVisual()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickInterval = 1.f / 30.f;
}

void UCelestFreezeVisual::Sync(AActor* Target, const TArray<FCelestCreatureDebuff>& Debuffs, bool bDead)
{
    if (!IsValid(Target) || Target->GetNetMode() == NM_DedicatedServer)
        return;
    auto* Visual = Target->FindComponentByClass<UCelestFreezeVisual>();
    if (bDead)
    {
        if (Visual)
            Visual->DestroyComponent();
        return;
    }
    const double Now = Clock(Target->GetWorld());
    double FreezeEnd = Now, BurnEnd = Now;
    for (const auto& Debuff : Debuffs)
    {
        if (Debuff.Kind == TEXT("freeze"))
            FreezeEnd = FMath::Max(FreezeEnd, Debuff.Until);
        if (Debuff.Key == TEXT("frostburn-periodic-damage"))
            BurnEnd = FMath::Max(BurnEnd, Debuff.Until);
    }
    if (!Visual && FreezeEnd > Now)
    {
        TArray<UMeshComponent*> Meshes;
        Target->GetComponents(Meshes);
        UMeshComponent* Body = nullptr;
        for (auto* Candidate : Meshes)
        {
            if (!Candidate->IsVisible())
                continue;
            if (const auto* Skeletal = Cast<USkeletalMeshComponent>(Candidate); Skeletal && Skeletal->GetSkeletalMeshAsset())
            {
                Body = Candidate;
                break;
            }
            if (const auto* Static = Cast<UStaticMeshComponent>(Candidate); !Body && Static && Static->GetStaticMesh())
                Body = Candidate;
        }
        if (!Body)
            return;
        auto* Material = LoadObject<UMaterialInterface>(nullptr,
            TEXT("/Game/Combat/VFX/HealerSkills/M_FrozenSurface.M_FrozenSurface"));
        if (!Material)
            return;
        Visual = NewObject<UCelestFreezeVisual>(Target);
        Visual->StartedAt = Now;
        Visual->Mesh = Body;
        Visual->Previous = Body->GetOverlayMaterial();
        Visual->Ice = UMaterialInstanceDynamic::Create(Material, Visual);
        Visual->Ice->SetScalarParameterValue(TEXT("FreezeCoverage"), 0.);
        Visual->Ice->SetScalarParameterValue(TEXT("RestToCentimeters"), Body->GetComponentScale().GetAbsMax());
        Body->SetOverlayMaterial(Visual->Ice);
        Visual->RegisterComponent();
    }
    if (Visual)
    {
        if (Visual->BurnUntil <= Now && BurnEnd > Now)
            Visual->BurnStartedAt = Now;
        if (FreezeEnd > Now || Visual->FrozenUntil > Now)
            Visual->FrozenUntil = FreezeEnd;
        Visual->BurnUntil = BurnEnd;
    }
}

void UCelestFreezeVisual::TickComponent(float Seconds, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
    Super::TickComponent(Seconds, TickType, TickFunction);
    const double Now = Clock(GetWorld());
    if (!IsValid(Mesh) || Now >= FrozenUntil + .13)
    {
        DestroyComponent();
        return;
    }
    const double Coverage = FMath::SmoothStep(0., .17, Now - StartedAt) *
        (1. - FMath::SmoothStep(0., .13, Now - FrozenUntil));
    Ice->SetScalarParameterValue(TEXT("FreezeCoverage"), Coverage);
    const double BurnAge = Now - BurnStartedAt;
    const double Burn = FMath::SmoothStep(.25, .37, BurnAge) *
        FMath::SmoothStep(.25, .37, FMath::Min(BurnUntil, FrozenUntil) - Now);
    Ice->SetScalarParameterValue(TEXT("BurnStrength"), Burn * (.86 + .14 * FMath::Cos(6.283 * (BurnAge - .55))));
    if (Burn <= 0.)
        return;
    const auto& Bounds = Mesh->Bounds;
    const auto* Viewer = GetWorld()->GetFirstPlayerController();
    FVector Camera = Bounds.Origin + GetOwner()->GetActorRightVector() * 200.;
    FRotator View;
    if (Viewer)
        Viewer->GetPlayerViewPoint(Camera, View);
    const FVector Side = GetOwner()->GetActorRightVector();
    const FVector Forward = GetOwner()->GetActorForwardVector();
    const double Radius = FMath::Clamp(Bounds.BoxExtent.Z * .19, 7., 45.);
    FVector Spots[] = {Bounds.Origin + FVector::UpVector * Bounds.BoxExtent.Z * .27,
        Bounds.Origin - Forward * Bounds.BoxExtent.GetMax() * .33,
        Bounds.Origin - FVector::UpVector * Bounds.BoxExtent.Z * .35 + Side * Bounds.BoxExtent.GetMin() * .48};
    if (const auto* Body = Cast<USkeletalMeshComponent>(Mesh))
    {
        static const FName Bones[][3] = {{TEXT("spine_04"), TEXT("spine_01"), TEXT("upperarm_l")},
            {TEXT("leg_front_left_top0"), TEXT("tail0"), TEXT("leg_front_left_bot0")}};
        for (const auto& Rig : Bones)
        {
            if (!Body->DoesSocketExist(Rig[0]))
                continue;
            for (int32 I = 0; I < 3; ++I)
                if (Body->DoesSocketExist(Rig[I]))
                    Spots[I] = Body->GetSocketLocation(Rig[I]);
            break;
        }
    }
    static const FName Parameters[] = {TEXT("BurnSpot0"), TEXT("BurnSpot1"), TEXT("BurnSpot2")};
    for (int32 I = 0; I < 3; ++I)
    {
        const FVector Point = Spots[I] + (Camera - Spots[I]).GetSafeNormal() * (Radius * .65);
        Ice->SetVectorParameterValue(Parameters[I], FLinearColor(Point.X, Point.Y, Point.Z, Radius));
    }
}

void UCelestFreezeVisual::RestoreOverlay()
{
    if (IsValid(Mesh) && Mesh->GetOverlayMaterial() == Ice)
        Mesh->SetOverlayMaterial(Previous);
}

void UCelestFreezeVisual::EndPlay(const EEndPlayReason::Type Reason)
{
    RestoreOverlay();
    Super::EndPlay(Reason);
}

ACelestHealerSkillVisual::ACelestHealerSkillVisual()
{
    SetReplicates(false);
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    PrimaryActorTick.TickInterval = 1.f / 30.f;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    Sword = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Sword"));
    Ground = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Field"));
    Sparks = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Sparks"));
    for (auto* Component : {Sword.Get(), Ground.Get(), static_cast<UStaticMeshComponent*>(Sparks.Get())})
    {
        Component->SetupAttachment(RootComponent);
        Configure(Component);
    }
}

void ACelestHealerSkillVisual::SetupParticles(const FLinearColor& Tint, int32 Count)
{
    auto* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Combat/Healing/Drafts/M_HealingSpark.M_HealingSpark"));
    Sparks->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, PlanePath));
    if (!Material)
        return;
    SparkMaterial = Sparks->CreateDynamicMaterialInstance(0, Material);
    if (!SparkMaterial)
        return;
    SparkMaterial->SetVectorParameterValue(TEXT("Tint"), Tint);
    TArray<FTransform> Hidden;
    Hidden.Init(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector), Count);
    Sparks->AddInstances(Hidden, false, false, false);
}

void ACelestHealerSkillVisual::StartLightSword(AActor* Field, double ServerReleasedAt)
{
    Anchor = Field;
    StartedAt = ServerReleasedAt;
    const auto* Area = CastChecked<ACelestBatchArea>(Field);
    Sword->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,
        TEXT("/Game/Combat/VFX/HealerSkills/SM_LightSwordAtlasContinuousReview.SM_LightSwordAtlasContinuousReview")));
    if (auto* Material = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Combat/VFX/HealerSkills/M_LightSwordReviewContinuousAtlas.M_LightSwordReviewContinuousAtlas")))
        SwordMaterial = Sword->CreateDynamicMaterialInstance(0, Material);
    Ground->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, PlanePath));
    Ground->SetWorldLocation(Center + FVector(0, 0, 1.5));
    Ground->SetWorldScale3D(FVector(15.75, 15.75, 1.));
    if (auto* Material = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Combat/VFX/HealerSkills/M_LightSwordReviewRuneField.M_LightSwordReviewRuneField")))
        GroundMaterial = Ground->CreateDynamicMaterialInstance(0, Material);
    if (SwordMaterial)
        SwordMaterial->SetScalarParameterValue(TEXT("RevealHeight"),
            Area->LightSwordInitialImpact.Z - CelestLightSword::TipAtHit + CelestLightSword::RevealHeight);
    Sword->SetVisibility(SwordMaterial != nullptr);
    SetupParticles(FLinearColor(2.65f, 1.61f, .52f), 48);
    SetActorTickEnabled(true);
    Tick(0);
}

void ACelestHealerSkillVisual::StartTaming(AActor* Caster, AActor* Creature, double CastSeconds)
{
    bTaming = true;
    Anchor = Creature;
    TamingCaster = Caster;
    Center = TamingGround(Creature);
    StartedAt = Clock(GetWorld());
    Duration = FMath::Max(.05, CastSeconds);
    Ground->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, PlanePath));
    if (auto* Material = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Combat/VFX/HealerSkills/M_Taming_Ring.M_Taming_Ring")))
        GroundMaterial = Ground->CreateDynamicMaterialInstance(0, Material);
    Ground->SetVisibility(GroundMaterial != nullptr);
    const double Width = FMath::Clamp(Creature->GetSimpleCollisionRadius() * 5.4, 180., 435.);
    Ground->SetWorldScale3D(FVector(Width / 100., Width / 100., 1.));
    auto* Body = Creature->FindComponentByClass<USkeletalMeshComponent>();
    auto* BodyMaterial = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Combat/VFX/HealerSkills/M_Taming_WolfLight.M_Taming_WolfLight"));
    if (Body && Body->GetSkeletalMeshAsset() && BodyMaterial)
    {
        TamingBody = Body;
        TamingGlow = NewObject<USkeletalMeshComponent>(this);
        TamingGlow->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        TamingGlow->SetGenerateOverlapEvents(false);
        TamingGlow->SetCanEverAffectNavigation(false);
        TamingGlow->SetCastShadow(false);
        TamingGlow->SetSkeletalMeshAsset(Body->GetSkeletalMeshAsset());
        TamingGlow->SetWorldTransform(Body->GetComponentTransform());
        TamingBodyMaterial = UMaterialInstanceDynamic::Create(BodyMaterial, TamingGlow);
        TamingBodyMaterial->SetScalarParameterValue(TEXT("BodyScale"), Body->GetComponentScale().GetAbsMax());
        for (int32 Slot = 0; Slot < TamingGlow->GetNumMaterials(); ++Slot)
            TamingGlow->SetMaterial(Slot, TamingBodyMaterial);
        TamingGlow->RegisterComponent();
        TamingGlow->SetLeaderPoseComponent(Body);
    }
    SetupParticles(FLinearColor(.22f, 1.12f, 2.4f), 32);
    SetActorTickEnabled(true);
    Tick(0);
}

void ACelestHealerSkillVisual::EndTaming(ECelestTamingVisualPhase Phase, FVector GroundCenter)
{
    if (Phase == ECelestTamingVisualPhase::Cancel)
    {
        Destroy();
        return;
    }
    Center = GroundCenter;
    Outcome = Phase;
    StartedAt = Clock(GetWorld());
    Anchor.Reset();
    Tick(0);
}

void ACelestHealerSkillVisual::Tick(float Seconds)
{
    Super::Tick(Seconds);
    const double Age = FMath::Max(0., Clock(GetWorld()) - StartedAt);
    if (bTaming)
    {
        if ((Outcome == ECelestTamingVisualPhase::Channel && (!Anchor.IsValid() || Age > Duration + 1.)) ||
            (Outcome != ECelestTamingVisualPhase::Channel && Age >= .78))
            Destroy();
        else
            RenderTaming(Age);
    }
    else if (Anchor.IsValid())
        RenderLightSword(Age);
    else
        Destroy();
}

void ACelestHealerSkillVisual::RenderLightSword(double Age)
{
    using namespace CelestLightSword;
    const auto* Field = CastChecked<ACelestBatchArea>(Anchor.Get());
    const FVector InitialDown = Field->LightSwordInitialDown;
    const FVector Impact = Field->LightSwordImpact;
    const FVector Hover = HoverTip(Field->LightSwordInitialImpact, InitialDown);
    const FVector Aimed = (Impact - Hover).GetSafeNormal();
    const double RevealZ = Field->LightSwordInitialImpact.Z - TipAtHit + RevealHeight;
    const auto Ease = [](double Value)
    {
        const double T = FMath::Clamp(Value, 0., 1.);
        return T * T * (3. - 2. * T);
    };
    FVector Down = Aimed;
    FVector Tip;
    if (Age < Launch)
    {
        Tip = FVector(Hover.X, Hover.Y, FMath::Lerp(RevealZ + 2., Hover.Z, Ease(Age / Emerged)));
        Down = FMath::Lerp(InitialDown, Aimed, Ease((Age - AimStart) / (Launch - AimStart))).GetSafeNormal();
    }
    else if (Age < Contact)
    {
        const double T = (Age - Launch) / Flight;
        Tip = FMath::Lerp(Hover, Impact, T * (.22 + .78 * T));
    }
    else
    {
        const double T = FMath::Clamp((Age - Contact) / (Plant - Contact), 0., 1.);
        const double Drop = (TipAtHit - BuriedTip) * (1. - FMath::Square(1. - T));
        Tip = Impact + Down * (-Drop / Down.Z);
    }
    Center = Impact + Aimed * (-TipAtHit / Aimed.Z);
    Ground->SetWorldLocation(Center + FVector(0, 0, 1.5));
    const FVector Right = FVector::CrossProduct(FVector::UpVector, InitialDown).GetSafeNormal();
    const FVector Across = FVector::CrossProduct(Right, Down).GetSafeNormal();
    Sword->SetWorldLocationAndRotation(Tip - Down * 305., FRotationMatrix::MakeFromZY(Down, Right).Rotator());
    Sword->SetWorldScale3D(FVector(3.1, 2.5, 2.5));
    Ground->SetVisibility(GroundMaterial != nullptr && Age >= Plant);
    if (GroundMaterial && Age >= Plant)
    {
        GroundMaterial->SetScalarParameterValue(TEXT("Strength"), 1.);
        GroundMaterial->SetScalarParameterValue(TEXT("Sweep"), FMath::Min(1.02, (Age - Plant) * 1.02 / Sweep));
        GroundMaterial->SetScalarParameterValue(TEXT("FieldAge"), Age - Plant);
    }
    if (!bHolyAttempted && Age >= Plant + Sweep)
    {
        bHolyAttempted = true;
        auto* Class = LoadClass<AActor>(nullptr,
            TEXT("/Game/_SplineVFX/_GenericSource/BP/BP_SplineVFX_Holy.BP_SplineVFX_Holy_C"), nullptr, LOAD_NoWarn);
        if (Class)
        {
            Holy = GetWorld()->SpawnActor<AActor>(Class, Center, FRotator::ZeroRotator);
            if (auto* Spline = Holy ? Holy->FindComponentByClass<USplineComponent>() : nullptr)
            {
                TArray<FVector> Points;
                for (int32 I = 0; I < 24; ++I)
                {
                    const double Angle = I * UE_TWO_PI / 24.;
                    Points.Emplace(FMath::Cos(Angle) * FieldRadius * .985, FMath::Sin(Angle) * FieldRadius * .985, 3.);
                }
                Spline->SetSplinePoints(Points, ESplineCoordinateSpace::Local, false);
                Spline->SetClosedLoop(true, true);
            }
        }
    }
    const auto* Viewer = GetWorld()->GetFirstPlayerController();
    if (!Viewer || !SparkMaterial)
        return;
    FVector Camera;
    FRotator View;
    Viewer->GetPlayerViewPoint(Camera, View);
    SparkMaterial->SetScalarParameterValue(TEXT("Fade"), Age < Plant ? .74f : .61f);
    TArray<FTransform> Batch;
    const double FieldAge = FMath::Max(0., Age - Plant);
    const double FieldSweep = FMath::Min(1.02, FieldAge * 1.02 / Sweep);
    for (int32 I = 0; I < Sparks->GetInstanceCount(); ++I)
    {
        constexpr int32 BladeSparks = 40;
        if (I >= BladeSparks)
        {
            constexpr double Radii[] = {.66, .94, .43, .82, .71, .52, .88, .62};
            const int32 Mote = I - BladeSparks;
            const double Angle = Mote * 2.39996;
            const double Phase = FMath::Frac(FieldAge * (.55 + .06 * Mote) + .24 * Mote);
            const double Radius = Radii[Mote] * FieldRadius;
            const FVector Point = Center + FVector(Radius * FMath::Cos(Angle) + 5. * FMath::Sin(Mote + Phase * UE_TWO_PI),
                Radius * FMath::Sin(Angle) + 4. * FMath::Cos(Mote + Phase * UE_TWO_PI), 8. + 38. * Phase);
            const double Size = FieldSweep >= Radii[Mote] ? (.025 + .005 * (Mote % 3)) * FMath::Sin(UE_PI * Phase) : 0.;
            Batch.Emplace(FRotationMatrix::MakeFromZ(Camera - Point).ToQuat(), Point, FVector(Size, Size, 1.));
            continue;
        }
        const double Phase = FMath::Frac(Age * (.18 + .03 * (I % 5)) + I * .61803399);
        const double Angle = I * 2.39996 + Age * (1.25 + .07 * (I % 7)) + .24 * FMath::Sin(Age * 2.9 + I);
        const double Radius = 16. + 5. * (I % 7) + 4. * FMath::Sin(Age * 2.1 + I);
        const FVector Point = Tip - Down * (370. * Phase) + Radius * (Across * FMath::Cos(Angle) + Right * FMath::Sin(Angle));
        const double Size = Point.Z > Center.Z + 8. && Point.Z <= RevealZ ?
            (.012 + .005 * (I % 5)) * FMath::Sqrt(FMath::Sin(UE_PI * Phase)) : 0.;
        Batch.Emplace(FRotationMatrix::MakeFromZ(Camera - Point).ToQuat(), Point, FVector(Size, Size, 1.));
    }
    Sparks->BatchUpdateInstancesTransforms(0, Batch, true, true, true);
}

void ACelestHealerSkillVisual::RenderTaming(double Age)
{
    if (Anchor.IsValid())
        Center = TamingGround(Anchor.Get());
    Ground->SetWorldLocation(Center);
    const bool bChannel = Outcome == ECelestTamingVisualPhase::Channel;
    const bool bSuccess = Outcome == ECelestTamingVisualPhase::Success;
    const double Progress = bChannel ? FMath::Clamp(Age / Duration, 0., 1.) : 1.;
    if (GroundMaterial)
    {
        GroundMaterial->SetScalarParameterValue(TEXT("Clock"), Age);
        GroundMaterial->SetScalarParameterValue(TEXT("Progress"), Progress);
        GroundMaterial->SetScalarParameterValue(TEXT("Outcome"), int32(Outcome));
        GroundMaterial->SetScalarParameterValue(TEXT("ResultAge"), bChannel ? 0. : Age);
    }
    if (TamingBodyMaterial)
    {
        if (TamingBody.IsValid() && !bSuccess)
            TamingGlow->SetWorldTransform(TamingBody->GetComponentTransform());
        const double Visibility = bChannel ? FMath::SmoothStep(0., .35, Age) :
            (bSuccess ? 1. - FMath::SmoothStep(.39, .60, Age) : 1. - FMath::SmoothStep(0., .32, Age));
        TamingBodyMaterial->SetScalarParameterValue(TEXT("Clock"), Age);
        TamingBodyMaterial->SetScalarParameterValue(TEXT("Visibility"), Visibility);
        TamingBodyMaterial->SetScalarParameterValue(TEXT("Releasing"), bSuccess ? 1.f : 0.f);
        TamingBodyMaterial->SetScalarParameterValue(TEXT("Dissolve"), bSuccess ? Age : 0.);
    }
    const auto* Viewer = GetWorld()->GetFirstPlayerController();
    if (!Viewer || !SparkMaterial)
        return;
    FVector Camera;
    FRotator View;
    Viewer->GetPlayerViewPoint(Camera, View);
    SparkMaterial->SetScalarParameterValue(TEXT("Fade"), bChannel ? .55 : FMath::Max(0., 1. - Age / .65));
    FVector Hand = FVector::ZeroVector;
    if (auto* Caster = TamingCaster.Get())
    {
        Hand = Caster->GetActorLocation();
        if (const auto* Body = Caster->FindComponentByClass<USkeletalMeshComponent>())
            if (Body->DoesSocketExist(TEXT("hand_r")))
                Hand = Body->GetSocketLocation(TEXT("hand_r"));
    }
    TArray<FTransform> Batch;
    for (int32 I = 0; I < Sparks->GetInstanceCount(); ++I)
    {
        const double Phase = FMath::Frac(Age * .73 + I * .171);
        const double Angle = I * 2.39996 + Age * .92;
        const double Radius = (.25 + (I % 6) * .012) * Ground->GetComponentScale().X * 100.;
        const double Spread = Outcome == ECelestTamingVisualPhase::Failure ? 1. + Age : 1.;
        FVector Point = Center + FVector(FMath::Cos(Angle) * Radius * Spread, FMath::Sin(Angle) * Radius * Spread, 15. + Phase * 115.);
        double Size = (.014 + .004 * (I % 5)) * FMath::Sin(UE_PI * Phase);
        if (TamingCaster.IsValid() && (bSuccess || (bChannel && I >= 24)))
        {
            const double Travel = bSuccess ? FMath::Clamp((Age - (I % 8) * .018) / .63, 0., 1.) : Phase;
            Point = bSuccess ? FMath::Lerp(Point, Hand, Travel) : FMath::Lerp(Hand, Point, Travel);
            Point.Z += 29. * FMath::Sin(UE_PI * Travel);
            Size *= FMath::Sin(UE_PI * Travel);
        }
        Batch.Emplace(FRotationMatrix::MakeFromZ(Camera - Point).ToQuat(), Point, FVector(Size, Size, 1.));
    }
    Sparks->BatchUpdateInstancesTransforms(0, Batch, true, true, true);
}

void ACelestHealerSkillVisual::EndPlay(const EEndPlayReason::Type Reason)
{
    if (IsValid(Holy))
        Holy->Destroy();
    Super::EndPlay(Reason);
}
