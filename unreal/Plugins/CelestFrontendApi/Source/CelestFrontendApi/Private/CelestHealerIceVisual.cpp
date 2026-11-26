#include "CelestHealerIceVisual.h"
#include "CelestCreature.h"

#include "Components/CapsuleComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
constexpr double Radius = 500.;
constexpr double Height = 400.;
constexpr double FlakeLife = .54;
struct FActivationFlake { double Delay, Side, Front, Height, Drift; };
constexpr FActivationFlake Activation[] = {
    {0., -17, 35, 209, -11}, {.05, 10, 47, 215, 9}, {.10, -7, 26, 222, 4},
    {.13, 25, 36, 208, 11}, {.17, -30, 46, 206, -8}, {.22, 1, 55, 202, -3}
};

UStaticMesh* IcePlane()
{
    return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
}

void Configure(UStaticMeshComponent* Component)
{
    Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Component->SetGenerateOverlapEvents(false);
    Component->SetCastShadow(false);
    Component->SetMobility(EComponentMobility::Movable);
}
}

ACelestHealerIceVisual::ACelestHealerIceVisual()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    PrimaryActorTick.TickInterval = 1.f / 30.f;
    SetReplicates(false);
    Ground = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Rime"));
    RootComponent = Ground;
    Configure(Ground);
    Flakes = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Snow"));
    Gusts = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("GroundGusts"));
    for (auto* Component : {Flakes.Get(), Gusts.Get()})
    {
        Component->SetupAttachment(Ground);
        Configure(Component);
    }
}

void ACelestHealerIceVisual::StartFrostShower(AActor* Field)
{
    auto* Plane = IcePlane();
    auto* Rime = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Combat/VFX/HealerIce/M_FrostShowerRime.M_FrostShowerRime"), nullptr, LOAD_NoWarn);
    auto* Snow = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Combat/VFX/HealerIce/M_FrostShowerSnow.M_FrostShowerSnow"), nullptr, LOAD_NoWarn);
    if (!IsValid(Field) || !Plane || !Rime || !Snow)
    {
        Destroy();
        return;
    }
    Anchor = Field;
    StartedAt = GetWorld()->GetTimeSeconds();
    GroundPosition = Field->GetActorLocation();
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(CelestFrostShowerFloor), false, Field);
    FCollisionObjectQueryParams FloorTypes(ECC_WorldStatic);
    FloorTypes.AddObjectTypesToQuery(ECC_WorldDynamic);
    const FVector TraceStart = GroundPosition + FVector(0,0,100);
    const FVector TraceEnd = GroundPosition - FVector(0,0,500);
    while (GetWorld()->LineTraceSingleByObjectType(Hit, TraceStart, TraceEnd,
        FloorTypes, Query))
    {
        // Training cubes are creatures with WorldStatic collision, so they can intercept the floor probe.
        if (auto* Creature = Cast<ACelestCreature>(Hit.GetActor()))
        {
            Query.AddIgnoredActor(Creature);
            continue;
        }
        if (auto* Component = Hit.GetComponent(); Component && Component->GetCollisionResponseToChannel(ECC_Pawn) != ECR_Block)
        {
            Query.AddIgnoredComponent(Component);
            continue;
        }
        GroundPosition = Hit.ImpactPoint;
        break;
    }
    Ground->SetStaticMesh(Plane);
    Ground->SetMaterial(0, Rime);
    Ground->SetWorldLocationAndRotation(GroundPosition + FVector(0,0,.7), FRotator::ZeroRotator);
    Ground->SetWorldScale3D(FVector(11.2, 11.2, 1.));

    FRandomStream Random(239);
    auto Setup = [&](UInstancedStaticMeshComponent* Layer, TArray<FParticle>& Particles, int32 Count, float Opacity)
    {
        Layer->SetStaticMesh(Plane);
        Layer->CreateDynamicMaterialInstance(0, Snow)->SetScalarParameterValue(TEXT("SnowOpacity"), Opacity);
        Particles.Reserve(Count);
        for (int32 I = 0; I < Count; ++I)
        {
            const float Lane = Random.FRandRange(-.985f, .985f);
            const float Across = Random.FRand(), Fall = Random.FRand();
            const float Speed = Random.FRandRange(.72f, 1.32f), Size = .55f + .82f * FMath::Square(Random.FRand());
            Particles.Add({Lane, Across, Fall, Speed, Size});
            Layer->AddInstance(FTransform::Identity);
        }
    };
    Setup(Flakes, StormParticles, 470, .64f);
    Setup(Gusts, GustParticles, 24, .075f);
    SetActorTickEnabled(true);
    Tick(0);
}

void ACelestHealerIceVisual::StartPermafrost(ACharacter* Character)
{
    auto* Plane = IcePlane();
    auto* Snowflake = LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Combat/VFX/HealerIce/M_PermafrostActivationSnowflake.M_PermafrostActivationSnowflake"),
        nullptr, LOAD_NoWarn);
    if (!IsValid(Character) || !Plane || !Snowflake)
    {
        Destroy();
        return;
    }
    Anchor = Character;
    StartedAt = GetWorld()->GetTimeSeconds();
    for (const auto& Entry : Activation)
    {
        auto* Mesh = NewObject<UStaticMeshComponent>(this);
        Mesh->SetupAttachment(Ground);
        Configure(Mesh);
        Mesh->SetStaticMesh(Plane);
        Mesh->RegisterComponent();
        Mesh->SetVisibility(false);
        ActivationMaterials.Add(Mesh->CreateDynamicMaterialInstance(0, Snowflake));
        ActivationFlakes.Add(Mesh);
    }
    SetLifeSpan(Activation[UE_ARRAY_COUNT(Activation)-1].Delay + FlakeLife);
    SetActorTickEnabled(true);
    Tick(0);
}

void ACelestHealerIceVisual::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!Anchor.IsValid())
    {
        Destroy();
        return;
    }
    auto* Viewer = GetWorld()->GetFirstPlayerController();
    if (!Viewer)
        return;
    FVector Camera;
    FRotator View;
    Viewer->GetPlayerViewPoint(Camera, View);
    const double Age = GetWorld()->GetTimeSeconds() - StartedAt;
    if (ActivationFlakes.IsEmpty())
        RenderStorm(Age, Camera);
    else
        RenderActivation(Age, Camera);
}

void ACelestHealerIceVisual::RenderStorm(double Age, const FVector& Camera)
{
    auto RenderLayer = [&](UInstancedStaticMeshComponent* Layer, const TArray<FParticle>& Particles, bool bGust)
    {
        TArray<FTransform> Transforms;
        Transforms.Reserve(Particles.Num());
        for (const auto& Particle : Particles)
        {
            const double Y = Particle.Lane * Radius * .97 + 12 * FMath::Sin(Age * 2.6 + Particle.Across * 15);
            const double Span = FMath::Sqrt(Radius * Radius - Y * Y);
            const double Across = FMath::Frac(Particle.Across + Age * Particle.Speed * 425 / (2 * Span));
            const double Falling = FMath::Frac(Particle.Fall + Age * Particle.Speed * .33);
            const double Border = FMath::Min3(Across * 12, (1 - Across) * 12, 1.);
            const double Fade = bGust ? Border : FMath::Min3(Border, Falling * 14, (1 - Falling) * 14);
            const double Z = bGust ? 22 + 45 * Particle.Fall + 7 * FMath::Sin(Age * 1.8 + Particle.Fall * 20)
                                   : Height * (1 - Falling);
            const FVector Position = GroundPosition + FVector((2 * Across - 1) * Span, Y, Z);
            const FVector Direction = bGust ? FVector(1,.14,.012)
                : FVector(1,.13 * FMath::Sin(Particle.Across * 21 + Age * 2),-.31 - .28 * Particle.Fall);
            const double Scale = Particle.Size * Fade / 100.;
            const FVector Dimensions(bGust ? 135. : 9 + 10 * FMath::Square(Particle.Fall),
                                    bGust ? 23. : 4.4 - 1.2 * Particle.Fall, 1.);
            Transforms.Emplace(FRotationMatrix::MakeFromZX(Camera - Position, Direction).ToQuat(),
                Position, FVector(Dimensions.X * Scale, Dimensions.Y * Scale, 1.));
        }
        Layer->BatchUpdateInstancesTransforms(0, Transforms, true, true, true);
    };
    RenderLayer(Flakes, StormParticles, false);
    RenderLayer(Gusts, GustParticles, true);
}

void ACelestHealerIceVisual::RenderActivation(double Age, const FVector& Camera)
{
    const auto* Character = CastChecked<ACharacter>(Anchor.Get());
    const auto* Capsule = Character->GetCapsuleComponent();
    const FVector Feet = Character->GetActorLocation() - FVector(0, 0, Capsule->GetScaledCapsuleHalfHeight());
    const FVector Front = Character->GetActorForwardVector().GetSafeNormal2D();
    const FVector Side = Character->GetActorRightVector().GetSafeNormal2D();
    for (int32 I = 0; I < ActivationFlakes.Num(); ++I)
    {
        const auto& Flake = Activation[I];
        const double Fall = Age - Flake.Delay;
        const bool bVisible = Fall >= 0 && Fall < FlakeLife;
        ActivationFlakes[I]->SetVisibility(bVisible);
        if (!bVisible)
            continue;
        const double Z = Flake.Height - 9 * Fall - 245 * Fall * Fall;
        const FVector Position = Feet + Side * (Flake.Side + Flake.Drift * Fall) + Front * Flake.Front + FVector(0,0,Z);
        const FVector ViewNormal = (Camera - Position).GetSafeNormal();
        const FVector Across = Side.RotateAngleAxis(Flake.Drift * (4 + Fall * 3), ViewNormal);
        ActivationFlakes[I]->SetWorldTransform(FTransform(FRotationMatrix::MakeFromZX(ViewNormal, Across).ToQuat(),
            Position, FVector(.06, .06, 1.)));
        const double Fade = FMath::Max(0., (Fall - .29) / (FlakeLife - .29));
        ActivationMaterials[I]->SetScalarParameterValue(TEXT("ActivationAge"), .36 + .19 * Fade);
    }
}
