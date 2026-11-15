#include "CelestEarthbreakerGround.h"
#include "CelestButcherPresentation.h"
#include "CelestCharacter.h"
#include "CelestCreature.h"
#include "CelestSequenceTransforms.h"
#include "CelestSpatialTargets.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "LevelSequence.h"
#include "Materials/MaterialInterface.h"
#include "Net/UnrealNetwork.h"

namespace
{
constexpr int32 PlateCount = 14;
constexpr double Contact = CelestButcher::GroundSlamReleaseSeconds;
constexpr double FinalPose = 90. / 60.;
constexpr float Lifetime = 2.f;
constexpr TCHAR SequencePath[] = TEXT("/Game/Combat/Animations/CrystalGreataxe/Erdbrecher/LS_Erdbrecher.LS_Erdbrecher");

const FMovieSceneBinding* FindTrack(UMovieScene& Scene, int32 Index)
{
    const FString Name = FString::Printf(TEXT("39 Bruchboden Platte_%02d"), Index);
    return AsConst(Scene).GetBindings().FindByPredicate([&](const FMovieSceneBinding& Binding)
    {
        return CelestSequence::BindingName(Scene, Binding.GetObjectGuid()) == Name;
    });
}

bool FindGround(UWorld& World, const FVector& Point, const AActor* Ignore, FHitResult& Hit,
    double SearchAbove = 12., double SearchBelow = 18.)
{
    const FVector Start = Point + FVector(0, 0, SearchAbove);
    const FVector End = Point - FVector(0, 0, SearchBelow);
    FCollisionQueryParams Query(SCENE_QUERY_STAT(EarthbreakerGround), false, Ignore);
    CelestSpatialTargets::IgnoreCombatants(&World, Start, End, FVector(1), Query, true);
    return World.LineTraceSingleByObjectType(Hit, Start, End,
        FCollisionObjectQueryParams(ECC_WorldStatic), Query) && !Hit.bStartPenetrating;
}

void ConfigurePlate(UStaticMeshComponent* Mesh)
{
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCollisionObjectType(ECC_WorldDynamic);
    Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    Mesh->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
    Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetVisibility(false);
}
}

ACelestEarthbreakerGround::ACelestEarthbreakerGround()
{
    bReplicates = true;
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    PrimaryActorTick.TickInterval = 1.f / 60.f;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("GroundOrigin")));
    for (int32 Index = 0; Index < PlateCount; ++Index)
    {
        auto* Plate = CreateDefaultSubobject<UStaticMeshComponent>(*FString::Printf(TEXT("Plate%02d"), Index));
        Plate->SetupAttachment(GetRootComponent());
        ConfigurePlate(Plate);
        Meshes.Add(Plate);
    }
    Depression = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Depression"));
    Depression->SetupAttachment(GetRootComponent());
    ConfigurePlate(Depression);
    Depression->SetCastShadow(false);
}

void ACelestEarthbreakerGround::Spawn(ACelestCharacter* Caster, double ServerTime)
{
    if (!Caster || !Caster->HasAuthority())
        return;
    auto* SequenceAsset = LoadObject<ULevelSequence>(nullptr, SequencePath);
    auto* Scene = SequenceAsset ? SequenceAsset->GetMovieScene() : nullptr;
    if (!Scene)
        return;
    auto& World = *Caster->GetWorld();
    const FTransform CasterMesh = Caster->GetMesh()->GetComponentTransform();
    const FTransform Origin(CasterMesh.GetRotation(), CasterMesh.GetLocation());
    const auto& Floor = Caster->GetCharacterMovement()->CurrentFloor;
    FHitResult Support = Floor.HitResult;
    const bool bStandingOnCreature = Support.GetActor() && Support.GetActor()->IsA<ACelestCreature>();
    if ((!Floor.IsWalkableFloor() || bStandingOnCreature) &&
        !FindGround(World, Origin.GetLocation(), Caster, Support, 18., 65.))
        return;
    if (Support.ImpactNormal.Z < .7)
        return;
    FCelestEarthbreakerGroundState State;
    State.StartedAt = ServerTime;
    const FFrameTime ContactTime = Scene->GetTickResolution().AsFrameTime(Contact);
    for (int32 Index = 0; Index < PlateCount; ++Index)
    {
        const auto* Track = FindTrack(*Scene, Index);
        FTransform Pose;
        FHitResult Hit;
        if (!Track || !CelestSequence::SampleTransform(*Track, ContactTime, Pose))
            continue;
        FVector Point = Origin.TransformPosition(Pose.GetLocation());
        const FVector Delta = Point - Support.ImpactPoint;
        Point.Z = Support.ImpactPoint.Z -
            (Delta.X * Support.ImpactNormal.X + Delta.Y * Support.ImpactNormal.Y) / Support.ImpactNormal.Z;
        if (FindGround(World, Point, Caster, Hit) && Hit.ImpactNormal.Z >= .7)
        {
            auto& Plate = State.Plates.AddDefaulted_GetRef();
            Plate.Index = uint8(Index);
            Plate.Position = Hit.ImpactPoint;
            Plate.Normal = Hit.ImpactNormal;
        }
    }
    if (State.Plates.IsEmpty())
        return;
    auto* Ground = World.SpawnActorDeferred<ACelestEarthbreakerGround>(
        StaticClass(), Origin, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!Ground)
        return;
    Ground->GroundState = MoveTemp(State);
    Ground->FinishSpawning(Origin);
    Ground->OnRep_GroundState();
    Ground->SetLifeSpan(Lifetime);
}

void ACelestEarthbreakerGround::OnRep_GroundState()
{
    Sequence = LoadObject<ULevelSequence>(nullptr, SequencePath);
    auto* Scene = Sequence ? Sequence->GetMovieScene() : nullptr;
    if (!Scene)
        return;
    const bool bRender = GetNetMode() != NM_DedicatedServer;
    auto* Rock = bRender ? LoadObject<UMaterialInterface>(nullptr, TEXT(
        "/Game/Combat/Animations/CrystalGreataxe/Schmetterschlag/M_Bruchkante_Stein.M_Bruchkante_Stein")) : nullptr;
    Tracks.Init(nullptr, PlateCount);
    GroundOffsets.SetNum(PlateCount);
    for (const auto& Plate : GroundState.Plates)
    {
        const int32 Index = Plate.Index;
        if (!Meshes.IsValidIndex(Index))
            continue;
        const auto* Track = FindTrack(*Scene, Index);
        FTransform Rest;
        if (!Track || !CelestSequence::SampleTransform(*Track, Scene->GetTickResolution().AsFrameTime(Contact), Rest))
            continue;
        auto* Mesh = LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT(
            "/Game/Combat/Animations/CrystalGreataxe/Erdbrecher/Boden/SM_Erdbrecher_Platte_%02d.SM_Erdbrecher_Platte_%02d"),
            Index, Index));
        if (!Mesh)
            continue;

        const FQuat Rotation = FRotationMatrix::MakeFromZX(Plate.Normal, GetActorForwardVector()).ToQuat();
        const FTransform Surface(Rotation, Plate.Position);
        GroundOffsets[Index] = Rest.Inverse() * Surface;
        Tracks[Index] = Track;
        Meshes[Index]->SetStaticMesh(Mesh);
        ConfigurePlate(Meshes[Index]);
        Meshes[Index]->SetWorldTransform(Surface);
        if (!bRender)
            continue;
        FHitResult Hit;
        UMaterialInterface* GroundMaterial = nullptr;
        if (FindGround(*GetWorld(), Plate.Position, this, Hit))
            if (auto* GroundMesh = Cast<UStaticMeshComponent>(Hit.GetComponent()))
                GroundMaterial = GroundMesh->GetMaterial(0);
        const int32 SurfaceSlot = Mesh->GetMaterialIndex(TEXT("Surface"));
        if (SurfaceSlot != INDEX_NONE)
            Meshes[Index]->SetMaterial(SurfaceSlot, GroundMaterial ? GroundMaterial : Rock);
        if (Index == 0)
        {
            auto* Earth = LoadObject<UMaterialInterface>(nullptr, TEXT(
                "/Game/Combat/Animations/CrystalGreataxe/Schmetterschlag/M_Bruchkante_Erde.M_Bruchkante_Erde"));
            if (!Earth)
                continue;
            Depression->SetStaticMesh(Mesh);
            for (int32 Slot = 0; Slot < Depression->GetNumMaterials(); ++Slot)
                Depression->SetMaterial(Slot, Earth);
            // This dark surface suggests depth while the existing level floor remains walkable.
            Depression->SetWorldTransform(FTransform(FQuat::Identity, FVector(0, 0, .35), FVector(1, 1, .01)) * Surface);
            Depression->SetVisibility(true);
        }
    }
    SetActorTickEnabled(true);
    Tick(0.f);
}

void ACelestEarthbreakerGround::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const auto* State = GetWorld()->GetGameState();
    const double Now = State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
    const double Age = FMath::Max(0., Now - GroundState.StartedAt);
    const double Seconds = FMath::Min(Contact + Age, FinalPose);
    const auto Time = Sequence->GetMovieScene()->GetTickResolution().AsFrameTime(Seconds);
    for (int32 Index = 0; Index < Tracks.Num(); ++Index)
    {
        FTransform Pose;
        if (!Tracks[Index] || !CelestSequence::SampleTransform(*Tracks[Index], Time, Pose))
            continue;
        auto* Plate = Meshes[Index].Get();
        Plate->SetWorldTransform(Pose * GroundOffsets[Index]);
        if (Age >= 1. / 60. && Plate->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
        {
            Plate->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
            Plate->SetVisibility(GetNetMode() != NM_DedicatedServer);
        }
    }
    if (Seconds >= FinalPose)
        SetActorTickEnabled(false);
}

void ACelestEarthbreakerGround::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(ACelestEarthbreakerGround, GroundState, COND_InitialOnly);
}
