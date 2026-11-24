#include "CelestIceLanceV2Visual.h"
#include "CelestWaterSphereVisual.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

double CelestIceLanceV2::VerticalOffsetAtAge(double Age)
{
    const double Rise = FMath::Clamp(Age / RiseSeconds, 0.0, 1.0);
    const double Collapse = FMath::Clamp((Age - RiseSeconds - HoldSeconds) / CollapseSeconds, 0.0, 1.0);
    return -TravelCentimeters * (1.0 - Rise + Collapse);
}

bool CelestIceLanceV2::IsCrossingSurface(double Age)
{
    return Age < RiseSeconds || Age > RiseSeconds + HoldSeconds;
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

    Shelf = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("IceLanceV2Shelf"));
    SetRootComponent(Shelf);
    Formation = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("IceLanceV2Formation"));
    Formation->SetupAttachment(Shelf);
    for (UStaticMeshComponent* MeshComponent : {Shelf.Get(), Formation.Get()})
    {
        MeshComponent->SetMobility(EComponentMobility::Movable);
        MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        MeshComponent->SetGenerateOverlapEvents(false);
        MeshComponent->SetCanEverAffectNavigation(false);
    }
    static ConstructorHelpers::FObjectFinder<UStaticMesh> ShelfMesh(
        TEXT("/Game/Combat/VFX/IceLanceV2/SM_IceLanceV2_Shelf.SM_IceLanceV2_Shelf"));
    if (ShelfMesh.Succeeded())
        Shelf->SetStaticMesh(ShelfMesh.Object);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(
        TEXT("/Game/Combat/VFX/IceLanceV2/SM_IceLanceV2_Formation.SM_IceLanceV2_Formation"));
    if (Mesh.Succeeded())
        Formation->SetStaticMesh(Mesh.Object);
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> PreviewMaterial(
        TEXT("/Game/Combat/VFX/HealerIce/M_IceLance_Pack.M_IceLance_Pack"));
    PackMaterial = PreviewMaterial.Object;
}

bool ACelestIceLanceV2Visual::HasFormation()
{
    const auto* Visual = GetDefault<ACelestIceLanceV2Visual>();
    return Visual->Formation->GetStaticMesh() && Visual->Shelf->GetStaticMesh();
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
    {
        const bool bUsePack = PackMaterial && CelestHealerIce::HasPack(9, 3);
        ClippedIce = Formation->CreateDynamicMaterialInstance(0, bUsePack ? PackMaterial.Get() : nullptr);
        if (bUsePack)
        {
            CelestHealerIce::ApplyPack(ClippedIce, 9, 3);
            CelestHealerIce::ApplyPack(Shelf->CreateDynamicMaterialInstance(0, PackMaterial), 9, 3);
        }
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
    const double Age = Now - StartedAt;
    const bool bActive = Age < CelestIceLanceV2::Lifetime;
    const bool bCrossingSurface = CelestIceLanceV2::IsCrossingSurface(Age);
    Shelf->SetVisibility(bActive && bCrossingSurface);
    Formation->SetVisibility(bActive);
    Formation->SetRelativeLocation(FVector(0, 0, CelestIceLanceV2::VerticalOffsetAtAge(Age)));
    if (ClippedIce)
    {
        static const FName Parameter(TEXT("EmergenceSurfaceZ"));
        const double CutZ = bCrossingSurface ? GetActorLocation().Z + CelestIceLanceV2::IceSurfaceCentimeters : -1e9;
        ClippedIce->SetScalarParameterValue(Parameter, static_cast<float>(CutZ));
    }
}
