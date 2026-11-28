#include "CelestIceLanceV2Visual.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    // Local roots in cm and growth onsets of the baked review meshes.
    constexpr double Onsets[] = {.40, .72, .83, .86, 1.04, .77, 1.08, .92};
    constexpr double PreparationOnset = .32;
    constexpr double EruptionSeconds = .34;
    const FVector MainCastScale(.50, .50, .21);
    const FVector SideCastScale(.54, .54, .36);
    const FVector Roots[] = {{4,3,1}, {20,1,1}, {-7,-5,1}, {24,-9,1},
                             {-27,9,1}, {2,-24,1}, {36,8,1}, {-43,-8,1}};
}

FVector CelestIceLanceV2::GrowthScale(double Age, double Onset)
{
    const double T = FMath::Clamp((Age-Onset)/(RiseSeconds-Onset), 0., 1.);
    return FVector(FMath::Pow(T,.98), FMath::Pow(T,.91), FMath::Pow(T,1.95));
}

ACelestIceLanceV2Visual::ACelestIceLanceV2Visual()
{
    bReplicates = true;
    SetCanBeDamaged(false);
    SetReplicateMovement(false);
    SetNetCullDistanceSquared(FMath::Square(5000.0));
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bAllowTickOnDedicatedServer = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("CrystalRoot")));
    auto AddPart = [this](const FString& Name, const FVector& Position)
    {
        auto* Part = CreateDefaultSubobject<UStaticMeshComponent>(*Name);
        Part->SetupAttachment(RootComponent);
        Part->SetRelativeLocation(Position);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        const FString Path = FString::Printf(TEXT("/Game/Combat/VFX/CrystalLance/SM_%s.SM_%s"), *Name, *Name);
        ConstructorHelpers::FObjectFinder<UStaticMesh> Asset(*Path);
        Part->SetStaticMesh(Asset.Object);
        return Part;
    };
    Shelf = AddPart(TEXT("Bed"), FVector(0,0,.18));
    Ferns = AddPart(TEXT("Ferns"), FVector(0,0,.42));
    for (int32 I=0; I<UE_ARRAY_COUNT(Roots); ++I)
        Shards.Add(AddPart(FString::Printf(TEXT("Shard%d"), I), Roots[I]));
}

bool ACelestIceLanceV2Visual::HasFormation()
{
    const auto* Visual = GetDefault<ACelestIceLanceV2Visual>();
    if (!Visual->Shelf->GetStaticMesh() || !Visual->Ferns->GetStaticMesh())
        return false;
    for (const auto& Part : Visual->Shards)
        if (!Part->GetStaticMesh()) return false;
    return Visual->Shards.Num() == UE_ARRAY_COUNT(Roots);
}

FVector CelestIceLanceV2::ResolveGround(UWorld& World, const AActor& Target, const AActor& Caster)
{
    FVector Ground = Target.GetActorLocation();
    float Radius = 0.0f;
    float HalfHeight = 0.0f;
    Target.GetSimpleCollisionCylinder(Radius, HalfHeight);
    Ground.Z -= HalfHeight;

    FCollisionQueryParams Query(SCENE_QUERY_STAT(IceLanceV2Ground), false, &Target);
    Query.AddIgnoredActor(&Caster);
    FHitResult Trace;
    if (World.LineTraceSingleByObjectType(Trace, Ground + FVector(0, 0, 45), Ground - FVector(0, 0, 250),
                                          FCollisionObjectQueryParams(ECC_WorldStatic), Query))
        Ground = Trace.ImpactPoint;

    return Ground;
}

bool CelestIceLanceV2::OverlapsEruption(const FVector& Ground, const AActor& Target)
{
    constexpr double Radius = 50.;
    constexpr double Height = 140.;
    const FVector Offset = Target.GetActorLocation() - Ground;
    float TargetRadius = 0.f;
    float TargetHalfHeight = 0.f;
    Target.GetSimpleCollisionCylinder(TargetRadius, TargetHalfHeight);
    return Offset.SizeSquared2D() <= FMath::Square(Radius + TargetRadius) &&
           Offset.Z + TargetHalfHeight >= -20. && Offset.Z - TargetHalfHeight <= Height;
}

ACelestIceLanceV2Visual* ACelestIceLanceV2Visual::StartCast(UWorld& World, const FVector& Ground,
                                                         const AActor& Caster, double CastSeconds)
{
    if (!HasFormation())
        return nullptr;
    const FRotator Rotation(0, (Ground - Caster.GetActorLocation()).Rotation().Yaw, 0);
    const FTransform Transform(Rotation, Ground);
    auto* Visual = World.SpawnActorDeferred<ACelestIceLanceV2Visual>(
        StaticClass(), Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (Visual)
    {
        Visual->StartedAt = World.GetTimeSeconds();
        Visual->CastDuration = CastSeconds;
        Visual->InitialLifeSpan = CastSeconds + CelestIceLanceV2::Lifetime;
        Visual->FinishSpawning(Transform);
        if (Visual->GetNetMode() != NM_DedicatedServer)
            Visual->UpdateFormation();
    }
    return Visual;
}

void ACelestIceLanceV2Visual::Erupt()
{
    if (!HasAuthority() || EruptedAt >= 0.)
        return;
    EruptedAt = GetWorld()->GetTimeSeconds();
    SetLifeSpan(CelestIceLanceV2::Lifetime);
    ForceNetUpdate();
    if (GetNetMode() != NM_DedicatedServer)
        UpdateFormation();
}

void ACelestIceLanceV2Visual::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(ACelestIceLanceV2Visual, StartedAt, COND_InitialOnly);
    DOREPLIFETIME_CONDITION(ACelestIceLanceV2Visual, CastDuration, COND_InitialOnly);
    DOREPLIFETIME(ACelestIceLanceV2Visual, EruptedAt);
}

void ACelestIceLanceV2Visual::BeginPlay()
{
    Super::BeginPlay();
    if (GetNetMode() != NM_DedicatedServer)
    {
        UpdateFormation();
    }
}

void ACelestIceLanceV2Visual::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    UpdateFormation();
}

void ACelestIceLanceV2Visual::UpdateFormation()
{
    const AGameStateBase* GameState = GetWorld()->GetGameState();
    const double Now = GameState ? GameState->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
    if (EruptedAt >= 0.)
        PreviewEruption(FMath::Max(0., Now - EruptedAt));
    else
        PreviewCast(CastDuration > 0. ? (Now - StartedAt) / CastDuration : 1.);
}

void ACelestIceLanceV2Visual::UpdateGround(double Progress, bool bVisible)
{
    if (!ShelfClock) ShelfClock = Shelf->CreateDynamicMaterialInstance(0);
    if (!FernClock) FernClock = Ferns->CreateDynamicMaterialInstance(0);
    Ferns->SetVisibility(bVisible);
    Shelf->SetVisibility(bVisible && Progress > .05);
    const double Spread = .2 + .8 * Progress;
    Shelf->SetRelativeScale3D(FVector(Spread, Spread, .015 + .985 * FMath::Square(Progress)));
    Ferns->SetRelativeScale3D(FVector(Spread, Spread, 1.));
    if (ShelfClock) ShelfClock->SetScalarParameterValue(TEXT("GrowthAge"), Progress * 2.5 / 3.);
    if (FernClock) FernClock->SetScalarParameterValue(TEXT("GrowthAge"), .4 + 2.1 * Progress);
}

void ACelestIceLanceV2Visual::PreviewCast(double Progress)
{
    UpdateGround(FMath::Clamp(Progress, 0., 1.), true);
    for (int32 I = 0; I < Shards.Num(); ++I)
    {
        const double Onset = PreparationOnset + (Onsets[I] - Onsets[0]) * .40;
        const double Growth = FMath::Clamp((Progress - Onset) / (1. - Onset), 0., 1.);
        Shards[I]->SetVisibility(Growth > .002);
        const FVector Scale = I == 0 ? MainCastScale : SideCastScale;
        Shards[I]->SetRelativeScale3D((Scale * Growth).ComponentMax(FVector(.001)));
    }
}

void ACelestIceLanceV2Visual::PreviewEruption(double Age)
{
    const bool bActive = Age >= 0. && Age < CelestIceLanceV2::Lifetime;
    UpdateGround(1., bActive);
    for (int32 I = 0; I < Shards.Num(); ++I)
    {
        const FVector Scale = I == 0 ? MainCastScale : SideCastScale;
        const double Duration = EruptionSeconds + (Onsets[I] - Onsets[0]) * .60;
        const double Growth = FMath::Clamp(Age / Duration, 0., 1.);
        Shards[I]->SetVisibility(bActive);
        Shards[I]->SetRelativeScale3D(FMath::Lerp(Scale, FVector::OneVector, Growth * Growth * (3. - 2. * Growth)));
    }
}

void ACelestIceLanceV2Visual::PreviewAt(double Age)
{
    if (!ShelfClock) ShelfClock = Shelf->CreateDynamicMaterialInstance(0);
    if (!FernClock) FernClock = Ferns->CreateDynamicMaterialInstance(0);
    const bool bActive = Age >= 0. && Age < CelestIceLanceV2::Lifetime;
    Ferns->SetVisibility(bActive);
    Ferns->SetRelativeScale3D(FVector::OneVector);
    Shelf->SetVisibility(bActive && Age >= .62);
    const double T = FMath::Clamp((Age-.70)/1.1, 0., 1.);
    Shelf->SetRelativeScale3D(FVector(1., 1., .015+.985*T*T*(3.-2.*T)));
    if (ShelfClock) ShelfClock->SetScalarParameterValue(TEXT("GrowthAge"), FMath::Min(Age,2.5)/3.);
    if (FernClock) FernClock->SetScalarParameterValue(TEXT("GrowthAge"), Age);
    for (int32 I=0; I<Shards.Num(); ++I)
    {
        Shards[I]->SetVisibility(bActive && Age > Onsets[I]);
        Shards[I]->SetRelativeScale3D(CelestIceLanceV2::GrowthScale(Age, Onsets[I]).ComponentMax(FVector(.001)));
    }
}
