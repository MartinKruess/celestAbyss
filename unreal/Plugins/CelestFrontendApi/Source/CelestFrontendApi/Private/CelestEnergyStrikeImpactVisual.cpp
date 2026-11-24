#include "CelestEnergyStrikeImpactVisual.h"

#include "CelestCometStyle.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
const FLinearColor WaveColor(2.0f, 1.20f, .29f);
constexpr double SparkLengths[] = {1.7, 2.8, 1.8, 2.4, 1.4, 2.1, 1.6, 2.2};
constexpr double CriticalWaveMultiplier = 1.6;
}

ACelestEnergyStrikeImpactVisual::ACelestEnergyStrikeImpactVisual()
{
    bReplicates = true;
    SetReplicateMovement(false);
    SetCanBeDamaged(false);
    SetNetCullDistanceSquared(FMath::Square(5000.0));
    InitialLifeSpan = .55f;
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bAllowTickOnDedicatedServer = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("ImpactOrigin")));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Core(
        TEXT("/Game/Combat/Materials/M_AutoAttackCometCore.M_AutoAttackCometCore"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Glow(
        TEXT("/Game/Combat/Materials/M_AutoAttackCometGlow.M_AutoAttackCometGlow"));
    const auto MakePart = [this, Mesh = Sphere.Object](FName Name, UMaterialInterface* Material)
    {
        auto* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        Part->SetupAttachment(GetRootComponent());
        Part->SetStaticMesh(Mesh);
        Part->SetMaterial(0, Material);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Part->SetGenerateOverlapEvents(false);
        Part->SetCanEverAffectNavigation(false);
        Part->SetCastShadow(false);
        Part->SetAffectDistanceFieldLighting(false);
        Part->SetVisibility(false);
        return Part;
    };
    Flash = MakePart(TEXT("Flash"), Core.Object);
    Wave = MakePart(TEXT("Wave"), Glow.Object);
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(SparkLengths); ++Index)
        Sparks.Add(MakePart(*FString::Printf(TEXT("Spark%d"), Index), Glow.Object));
}

void ACelestEnergyStrikeImpactVisual::AtImpact(UWorld& World, const FVector& Position,
                                              const FVector& TravelDirection, bool bCritical)
{
    const FTransform Transform(TravelDirection.Rotation(), Position);
    auto* Visual = World.SpawnActorDeferred<ACelestEnergyStrikeImpactVisual>(
        StaticClass(), Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!Visual)
        return;
    Visual->bCriticalHit = bCritical;
    Visual->StartedAt = World.GetTimeSeconds();
    Visual->FinishSpawning(Transform);
}

void ACelestEnergyStrikeImpactVisual::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(ACelestEnergyStrikeImpactVisual, bCriticalHit, COND_InitialOnly);
    DOREPLIFETIME_CONDITION(ACelestEnergyStrikeImpactVisual, StartedAt, COND_InitialOnly);
}

void ACelestEnergyStrikeImpactVisual::BeginPlay()
{
    Super::BeginPlay();
    if (GetNetMode() == NM_DedicatedServer)
        return;
    CelestMagic::TintComet(*Flash, FLinearColor(.75f, .52f, .18f), CelestMagic::StrikeWhite);
    WaveTint = CelestMagic::TintComet(*Wave, CelestMagic::StrikeGold, WaveColor);
    for (UStaticMeshComponent* Spark : Sparks)
        CelestMagic::TintComet(*Spark, CelestMagic::StrikeGold, CelestMagic::StrikeWhite);
    Tick(0.0f);
}

void ACelestEnergyStrikeImpactVisual::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const auto* GameState = GetWorld()->GetGameState();
    const double Now = GameState ? GameState->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
    UpdateVisual(FMath::Max(0.0, Now - StartedAt));
}

void ACelestEnergyStrikeImpactVisual::UpdateVisual(double Age)
{
    Flash->SetVisibility(Age < .07);
    if (Age < .07)
    {
        const double Size = .16 * (1.0 - Age / .07);
        Flash->SetRelativeScale3D(FVector(Size * .56, Size, Size));
    }
    Wave->SetVisibility(Age < .15);
    if (Age < .15)
    {
        const double Progress = Age / .15;
        const double Size = (.15 + .46 * Progress) * (bCriticalHit ? CriticalWaveMultiplier : 1.0);
        Wave->SetRelativeScale3D(FVector(.065 + .045 * Progress, Size, Size));
        if (WaveTint)
            WaveTint->SetVectorParameterValue(CelestMagic::HotColorParameter, WaveColor * FMath::Square(1.0 - Progress));
    }
    for (int32 Index = 0; Index < Sparks.Num(); ++Index)
    {
        auto* Spark = Sparks[Index].Get();
        Spark->SetVisibility(Age < .24);
        if (Age >= .24)
            continue;
        const double Angle = Index * 2.39996;
        const FVector Velocity(-40 + (Index % 4) * 30, FMath::Cos(Angle) * (70 + Index * 5),
                               FMath::Sin(Angle) * (64 + Index * 7));
        const double Fade = 1.0 - Age / .24;
        Spark->SetRelativeLocation(Velocity * Age);
        Spark->SetRelativeRotation(Velocity.Rotation());
        Spark->SetRelativeScale3D(FVector(.038 * SparkLengths[Index], .023, .023) * Fade);
    }
}
