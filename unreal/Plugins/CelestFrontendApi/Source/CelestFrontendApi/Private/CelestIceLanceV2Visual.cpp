#include "CelestIceLanceV2Visual.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

FVector CelestIceLanceV2::ScaleAtAge(double Age)
{
    const double Rise = 1.0 - FMath::Square(1.0 - FMath::Clamp(Age / RiseSeconds, 0.0, 1.0));
    const double Collapse = FMath::Clamp((Age - RiseSeconds - HoldSeconds) / CollapseSeconds, 0.0, 1.0);
    const double Width = .38 + .62 * Rise;
    return FVector(Width, Width, FMath::Max(.005, Rise * (1.0 - FMath::Pow(Collapse, 1.35))));
}

ACelestIceLanceV2Visual::ACelestIceLanceV2Visual()
{
    bReplicates = true;
    SetCanBeDamaged(false);
    SetReplicateMovement(false);
    SetNetCullDistanceSquared(FMath::Square(5000.0));
    InitialLifeSpan = CelestIceLanceV2::Lifetime;
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bAllowTickOnDedicatedServer = false;

    Formation = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("IceLanceV2Formation"));
    SetRootComponent(Formation);
    Formation->SetMobility(EComponentMobility::Movable);
    Formation->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Formation->SetGenerateOverlapEvents(false);
    Formation->SetCanEverAffectNavigation(false);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(
        TEXT("/Game/Combat/VFX/IceLanceV2/SM_IceLanceV2_Formation.SM_IceLanceV2_Formation"));
    if (Mesh.Succeeded())
        Formation->SetStaticMesh(Mesh.Object);
}

bool ACelestIceLanceV2Visual::HasFormation()
{
    return GetDefault<ACelestIceLanceV2Visual>()->Formation->GetStaticMesh() != nullptr;
}

void ACelestIceLanceV2Visual::AtImpact(UWorld& World, const AActor& Target, const AActor* Caster,
                                    const FVector& CastOrigin)
{
    FVector Ground = Target.GetActorLocation();
    float Radius = 0.0f;
    float HalfHeight = 0.0f;
    Target.GetSimpleCollisionCylinder(Radius, HalfHeight);
    Ground.Z -= HalfHeight;

    FCollisionQueryParams Query(SCENE_QUERY_STAT(IceLanceV2Ground), false, &Target);
    if (Caster)
        Query.AddIgnoredActor(Caster);
    FHitResult Trace;
    if (World.LineTraceSingleByObjectType(Trace, Ground + FVector(0, 0, 45), Ground - FVector(0, 0, 55),
                                          FCollisionObjectQueryParams(ECC_WorldStatic), Query))
        Ground = Trace.ImpactPoint;

    const FRotator Rotation(0, (Ground - CastOrigin).Rotation().Yaw, 0);
    const FTransform Transform(Rotation, Ground);
    auto* Visual = World.SpawnActorDeferred<ACelestIceLanceV2Visual>(
        StaticClass(), Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (Visual)
    {
        Visual->StartedAt = World.GetTimeSeconds();
        Visual->FinishSpawning(Transform);
    }
}

void ACelestIceLanceV2Visual::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(ACelestIceLanceV2Visual, StartedAt, COND_InitialOnly);
}

void ACelestIceLanceV2Visual::BeginPlay()
{
    Super::BeginPlay();
    if (GetNetMode() != NM_DedicatedServer)
        UpdateFormation();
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
    const double Age = Now - StartedAt;
    Formation->SetVisibility(Age < CelestIceLanceV2::Lifetime);
    Formation->SetRelativeScale3D(CelestIceLanceV2::ScaleAtAge(Age));
}
