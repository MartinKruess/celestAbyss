#include "CelestWaterSphereVisual.h"

#include "CelestCharacter.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/PackageName.h"
#include "Net/UnrealNetwork.h"

namespace
{
constexpr double BreakSeconds = .075;
constexpr double ImpactLifetime = .54;
constexpr double ShardLengths[] = {19,16,14,11,9,8,7,6,5,5,4,4,3,3,2,2,7,6,6,5,5,4.5,4.5,4,4,3.5,3.5,3,3,2.5,2.5,2};
constexpr int32 ShardMeshCount = 4;
const FVector Drops[] = {{-49,-14,28}, {-10,16,56}, {37,-12,45}, {58,14,4}, {31,-14,-35}, {-39,18,-37}};
constexpr double DropRadii[] = {3., 2.4, 2.7, 3.3, 2.2, 2.6};
constexpr double DropDelays[] = {0., .012, .023, .008, .030, .017};

FString PackPath(int32 Variant, const TCHAR* Channel)
{
    return FString::Printf(TEXT("/Game/sAh_Ice_Materials_2/Materials/Textures/t_texture_%d_%s"), Variant, Channel);
}

UTexture2D* PackTexture(int32 Variant, const TCHAR* Channel)
{
    const FString Package = PackPath(Variant, Channel);
    const FString ObjectPath = Package + TEXT(".") + FPackageName::GetShortName(Package);
    return LoadObject<UTexture2D>(nullptr, *ObjectPath, nullptr, LOAD_NoWarn);
}

void ConfigurePart(UStaticMeshComponent& Part, USceneComponent* Root)
{
    Part.SetupAttachment(Root);
    Part.SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part.SetGenerateOverlapEvents(false);
    Part.SetCanEverAffectNavigation(false);
    Part.SetCastShadow(false);
    Part.SetAffectDistanceFieldLighting(false);
    Part.SetVisibility(false);
}
}

bool CelestHealerIce::HasPack(int32 Body, int32 Frost)
{
    return FPackageName::DoesPackageExist(PackPath(Body, TEXT("BaseColor"))) &&
           FPackageName::DoesPackageExist(PackPath(Frost, TEXT("BaseColor"))) &&
           FPackageName::DoesPackageExist(PackPath(Frost, TEXT("Normal")));
}

void CelestHealerIce::ApplyPack(UMaterialInstanceDynamic* Material, int32 Body, int32 Frost)
{
    if (!Material || !HasPack(Body, Frost))
        return;
    UTexture2D* BodyColor = PackTexture(Body, TEXT("BaseColor"));
    UTexture2D* FrostColor = PackTexture(Frost, TEXT("BaseColor"));
    UTexture2D* Normal = PackTexture(Frost, TEXT("Normal"));
    if (BodyColor && FrostColor && Normal)
    {
        Material->SetTextureParameterValue(TEXT("IceBody"), BodyColor);
        Material->SetTextureParameterValue(TEXT("IceFrost"), FrostColor);
        Material->SetTextureParameterValue(TEXT("IceNormal"), Normal);
        Material->SetScalarParameterValue(TEXT("IcePackBlend"), 1.0f);
    }
}

double CelestHealerIce::CrystalFront(const UStaticMeshComponent& Component)
{
    if (const UStaticMesh* Mesh = Component.GetStaticMesh())
    {
        const auto Bounds = Mesh->GetBounds();
        return Bounds.Origin.X + Bounds.BoxExtent.X;
    }
    return Radius;
}

ACelestWaterSphereVisual::ACelestWaterSphereVisual()
{
    bReplicates = true;
    SetReplicateMovement(false);
    SetCanBeDamaged(false);
    SetNetCullDistanceSquared(FMath::Square(5000.0));
    InitialLifeSpan = ImpactLifetime;
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bAllowTickOnDedicatedServer = false;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));

    Crystal = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Crystal"));
    ConfigurePart(*Crystal, GetRootComponent());
    ConfigureCrystal(*Crystal);
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Water(
        TEXT("/Game/Combat/VFX/HealerIce/M_WaterSphere_Liquid.M_WaterSphere_Liquid"));
    const auto MakeWater = [this, Mesh = Sphere.Object, Material = Water.Object](FName Name)
    {
        auto* Part = CreateDefaultSubobject<UStaticMeshComponent>(Name);
        ConfigurePart(*Part, GetRootComponent());
        Part->SetStaticMesh(Mesh);
        Part->SetMaterial(0, Material);
        return Part;
    };
    Liquid = MakeWater(TEXT("Liquid"));
    for (int32 Index = 0; Index < UE_ARRAY_COUNT(Drops); ++Index)
        Droplets.Add(MakeWater(*FString::Printf(TEXT("Drop%d"), Index)));

    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shard0(TEXT("/Game/Combat/VFX/HealerIce/SM_WaterSphere_Shard0.SM_WaterSphere_Shard0"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shard1(TEXT("/Game/Combat/VFX/HealerIce/SM_WaterSphere_Shard1.SM_WaterSphere_Shard1"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shard2(TEXT("/Game/Combat/VFX/HealerIce/SM_WaterSphere_Shard2.SM_WaterSphere_Shard2"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Shard3(TEXT("/Game/Combat/VFX/HealerIce/SM_WaterSphere_Shard3.SM_WaterSphere_Shard3"));
    UStaticMesh* Meshes[] = {Shard0.Object, Shard1.Object, Shard2.Object, Shard3.Object};
    for (int32 Index = 0; Index < ShardMeshCount; ++Index)
    {
        auto* Group = CreateDefaultSubobject<UInstancedStaticMeshComponent>(*FString::Printf(TEXT("Shards%d"), Index));
        ConfigurePart(*Group, GetRootComponent());
        Group->SetStaticMesh(Meshes[Index]);
        Fragments.Add(Group);
    }
}

void ACelestWaterSphereVisual::ConfigureCrystal(UStaticMeshComponent& Component)
{
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(
        TEXT("/Game/Combat/VFX/HealerIce/SM_WaterSphere_Crystal.SM_WaterSphere_Crystal"));
    Component.SetStaticMesh(Mesh.Object);
}

FVector ACelestWaterSphereVisual::HandOrigin(const ACelestCharacter& Caster)
{
    static const FName Hand(TEXT("hand_r"));
    const auto* Mesh = Caster.GetMesh();
    return Mesh && Mesh->DoesSocketExist(Hand) ? Mesh->GetSocketLocation(Hand)
        : Caster.GetActorLocation() + FVector(0, 0, 30);
}

ACelestWaterSphereVisual* ACelestWaterSphereVisual::Gather(ACelestCharacter& Caster, float Duration)
{
    if (Duration <= 0 || Caster.GetNetMode() == NM_DedicatedServer)
        return nullptr;
    const FTransform Transform(Caster.GetActorRotation(), HandOrigin(Caster));
    auto* Visual = Caster.GetWorld()->SpawnActorDeferred<ACelestWaterSphereVisual>(StaticClass(), Transform,
        &Caster, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (Visual)
    {
        Visual->SetReplicates(false);
        Visual->CastDuration = Duration;
        Visual->CastOwner = &Caster;
        Visual->StartedAt = Caster.GetWorld()->GetTimeSeconds();
        Visual->InitialLifeSpan = Duration;
        Visual->FinishSpawning(Transform);
    }
    return Visual;
}

void ACelestWaterSphereVisual::Shatter(UWorld& World, const FVector& Contact, const FVector& Direction)
{
    const FTransform Transform(Direction.Rotation(), Contact);
    auto* Visual = World.SpawnActorDeferred<ACelestWaterSphereVisual>(StaticClass(), Transform,
        nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (Visual)
    {
        Visual->StartedAt = World.GetTimeSeconds();
        Visual->FinishSpawning(Transform);
    }
}

void ACelestWaterSphereVisual::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(ACelestWaterSphereVisual, StartedAt, COND_InitialOnly);
}

void ACelestWaterSphereVisual::BeginPlay()
{
    Super::BeginPlay();
    if (GetNetMode() == NM_DedicatedServer)
        return;
    Integrity = Crystal->CreateDynamicMaterialInstance(0);
    CelestHealerIce::ApplyPack(Integrity, 3, 7);
    if (CastDuration <= 0)
    {
        auto* ShardMaterial = Fragments[0]->CreateDynamicMaterialInstance(0);
        CelestHealerIce::ApplyPack(ShardMaterial, 7, 3);
        for (UInstancedStaticMeshComponent* Group : Fragments)
        {
            Group->SetMaterial(0, ShardMaterial);
            Group->SetVisibility(true);
        }
        FRandomStream Random(168);
        for (int32 Index = 0; Index < UE_ARRAY_COUNT(ShardLengths); ++Index)
        {
            const double Angle = Index * 2.399963 + Random.FRandRange(-.24, .24);
            const FVector Lateral(0, FMath::Cos(Angle), FMath::Sin(Angle));
            const FVector Velocity = FVector(Index < 5 ? Random.FRandRange(-205., -45.) : Random.FRandRange(-230., 46.), 0, 10)
                + Lateral * Random.FRandRange(96., 192.);
            const FVector Offset = FVector(-Random.FRandRange(0., 8.), 0, 0) + Lateral * Random.FRandRange(1., 7.);
            const FRotator Spin(Random.FRandRange(-370., 370.), Random.FRandRange(-290., 290.), Random.FRandRange(-540., 540.));
            Shards.Add({Offset, Velocity, Velocity.Rotation(), Spin, ShardLengths[Index] / 10., Random.FRandRange(.28, .51)});
            Fragments[Index % ShardMeshCount]->AddInstance(FTransform::Identity);
        }
    }
    Tick(0.0f);
}

void ACelestWaterSphereVisual::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (CastDuration > 0)
    {
        UpdateCast(GetWorld()->GetTimeSeconds() - StartedAt);
        return;
    }
    const auto* GameState = GetWorld()->GetGameState();
    const double Now = GameState ? GameState->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
    UpdateShatter(FMath::Max(0.0, Now - StartedAt));
}

void ACelestWaterSphereVisual::UpdateCast(double Age)
{
    const auto* Caster = CastOwner.Get();
    if (!Caster)
    {
        Destroy();
        return;
    }
    SetActorLocation(HandOrigin(*Caster));
    const double Phase = FMath::Clamp(Age / CastDuration, 0., 1.);
    constexpr double Freeze = .72;
    const bool bGathering = Phase < Freeze;
    Liquid->SetVisibility(Phase > .05 && bGathering);
    Crystal->SetVisibility(!bGathering);
    const double WaterScale = CelestHealerIce::Radius / 50. * .90 * FMath::Pow(Phase / Freeze, .65);
    Liquid->SetRelativeScale3D(FVector(WaterScale, WaterScale, WaterScale * .95));
    Crystal->SetRelativeScale3D(FVector(.90 + .10 * FMath::Clamp((Phase - Freeze) / (1. - Freeze), 0., 1.)));
    for (int32 Index = 0; Index < Droplets.Num(); ++Index)
    {
        const double Delay = DropDelays[Index] / .50;
        const double Progress = FMath::Clamp((Phase - Delay) / (Freeze - Delay), 0., 1.);
        auto* Drop = Droplets[Index].Get();
        Drop->SetVisibility(Progress > 0 && Progress < 1);
        Drop->SetRelativeLocation(Drops[Index] * (1. - FMath::Pow(Progress, 1.45)));
        const double Scale = DropRadii[Index] / 50. * FMath::Min3(1., Progress / .18, (1. - Progress) / .28);
        Drop->SetRelativeScale3D(FVector(Scale, Scale, Scale * 1.13));
    }
}

void ACelestWaterSphereVisual::UpdateShatter(double Age)
{
    Crystal->SetVisibility(Age < BreakSeconds);
    if (Age < BreakSeconds)
    {
        const double Compression = Age / BreakSeconds;
        const double Stretch = CelestHealerIce::FlightStretch * (1. - .81 * Compression);
        const double Front = CelestHealerIce::CrystalFront(*Crystal);
        Crystal->SetRelativeLocation(FVector(-Front * Stretch, 0., 0.));
        Crystal->SetRelativeScale3D(FVector(Stretch, 1. - .55 * Compression, 1. - .55 * Compression));
        if (Integrity)
            Integrity->SetScalarParameterValue(TEXT("IceIntegrity"), 1. - FMath::Pow(Compression, 1.3));
    }
    for (int32 Index = 0; Index < Shards.Num(); ++Index)
    {
        const FShard& Shard = Shards[Index];
        const double Scale = Shard.Size * FMath::Clamp((Shard.Life - Age) / .14, 0., 1.);
        const FVector Position = Shard.Offset + Shard.Velocity * Age + FVector(0, 0, -240 * Age * Age);
        const FRotator Rotation = Shard.Facing + Shard.Spin * Age;
        Fragments[Index % ShardMeshCount]->UpdateInstanceTransform(Index / ShardMeshCount,
            FTransform(Rotation, Position, FVector(Scale)), false, Index >= Shards.Num() - ShardMeshCount, true);
    }
}
