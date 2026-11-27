#include "CelestDruidSkillVisual.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

namespace
{
constexpr double WindCastReference = .2;
constexpr double WindGroundEnd = .32;
constexpr double FlightSpeed = 800.;
constexpr double WaterCrest = 1.12;
constexpr float WaterEnd = 1.60f;
constexpr double WindTail = .34;

double Unit(double Value) { return FMath::Clamp(Value, 0., 1.); }

UMaterialInterface* WindMaterial()
{
    return LoadObject<UMaterialInterface>(nullptr,
        TEXT("/Game/Combat/VFX/DruidSkills/M_WindSlasher.M_WindSlasher"), nullptr, LOAD_NoWarn);
}

UStaticMesh* Plane() { return LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane")); }

FVector FeetOf(const AActor& Actor)
{
    if (const ACharacter* Character = Cast<ACharacter>(&Actor))
        return Actor.GetActorLocation() - FVector::UpVector * Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
    return Actor.GetActorLocation();
}

FVector CastPath(double Progress)
{
    if (Progress <= WindGroundEnd)
    {
        const double Angle = .34 - 2. * PI * .93 * (1. - FMath::Max(0., Progress) / WindGroundEnd);
        return FVector(45. * FMath::Cos(Angle), 45. * FMath::Sin(Angle), 5.);
    }
    static const FVector Points[] = {{43,15,5},{44,9,48},{-39,-17,86},{-51,-9,132},{-49,0,144}};
    const double Along = Unit((Progress - WindGroundEnd) / (1. - WindGroundEnd)) * 4.;
    const int32 Index = FMath::Min(int32(Along), 3);
    const FVector& A = Points[Index];
    const FVector& B = Points[Index + 1];
    const FVector Start = Index ? (B - Points[Index - 1]) * .5 : FVector(0., 13., 15.);
    const FVector End = (Points[FMath::Min(Index + 2, 4)] - A) * .5;
    return FMath::CubicInterp(A, Start, B, End, Along - Index);
}

FVector WaterPath(double Time, FVector& Radial)
{
    const double Ground = Unit(Time / .34);
    const double Rise = Unit((Time - .34) / .66);
    const double Angle = 2. * PI * (.29 + .91 * Ground + 1.77 * Rise);
    Radial = FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.);
    const double Radius = 49. + 10. * FMath::Sin(PI * Rise) - 15. * FMath::Pow(Rise, 4.);
    const double Lift = Rise * Rise * (3. - 2. * Rise);
    return Radial * Radius + FVector::UpVector * (5. + 193. * Lift + .9 * FMath::Sin(Angle * 3.));
}
}

ACelestDruidSkillVisual::ACelestDruidSkillVisual()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    bReplicates = true;
    SetReplicateMovement(false);
}

ACelestDruidSkillVisual* ACelestDruidSkillVisual::Local(UWorld& World, const FVector& At)
{
    if (World.GetNetMode() == NM_DedicatedServer)
        return nullptr;
    const FTransform Transform(FRotator::ZeroRotator, At);
    auto* Visual = World.SpawnActorDeferred<ACelestDruidSkillVisual>(StaticClass(), Transform);
    if (Visual)
    {
        Visual->SetReplicates(false);
        Visual->FinishSpawning(Transform);
    }
    return Visual;
}

bool ACelestDruidSkillVisual::HasWindMaterial() { return WindMaterial() != nullptr; }

FVector ACelestDruidSkillVisual::WindReleaseOrigin(const ACharacter& Caster, const FVector& Aim)
{
    const FVector Direction = Aim.GetSafeNormal2D(UE_DOUBLE_SMALL_NUMBER, Caster.GetActorForwardVector());
    const FVector End = CastPath(1.);
    const double Reach = FMath::Min(-End.X, Aim.Size2D() * .5);
    return FeetOf(Caster) + Direction * Reach + FVector::UpVector * End.Z;
}

void ACelestDruidSkillVisual::AddPart(UStaticMesh& Mesh, UMaterialInterface& Material, int32 Mode, int32 Sort)
{
    auto* Part = NewObject<UStaticMeshComponent>(this);
    Part->SetupAttachment(GetRootComponent());
    Part->SetMobility(EComponentMobility::Movable);
    Part->SetStaticMesh(&Mesh);
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCastShadow(false);
    Part->SetAffectDistanceFieldLighting(false);
    Part->SetVisibility(false);
    Part->SetTranslucentSortPriority(Sort);
    Part->RegisterComponent();
    auto* MID = Part->CreateDynamicMaterialInstance(0, &Material);
    MID->SetScalarParameterValue(TEXT("Mode"), Mode);
    Parts.Add(Part);
    Materials.Add(MID);
}

void ACelestDruidSkillVisual::WaterOn(ACharacter& Recipient)
{
    auto& World = *Recipient.GetWorld();
    if (World.GetNetMode() == NM_DedicatedServer)
        return;
    auto* Mesh = LoadObject<UStaticMesh>(nullptr,
        TEXT("/Game/Combat/VFX/DruidSkills/SM_WaterPower.SM_WaterPower"), nullptr, LOAD_NoWarn);
    if (!Mesh || !Mesh->GetMaterial(0))
        return;
    auto* Visual = Local(World, FeetOf(Recipient));
    if (!Visual)
        return;
    Visual->Effect = EEffect::Water;
    Visual->Subject = &Recipient;
    UMaterialInterface& Material = *Mesh->GetMaterial(0);
    Visual->AddPart(*Mesh, Material);
    Visual->Parts[0]->SetVisibility(true);
    if (auto* Sphere = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")))
    {
        FRandomStream Random(193);
        for (int32 Index = 0; Index != 16; ++Index)
        {
            const double Start = .43 + Index * .031 + Random.FRandRange(-.016f, .014f);
            const double Size = Index % 3 ? Random.FRandRange(1.f, 2.f) : Random.FRandRange(1.9f, 2.8f);
            Visual->Drops.Add({Start, Random.FRandRange(.26f,.44f), Size, Random.FRandRange(.055f,.105f),
                               Random.FRandRange(15.f,42.f), Random.FRandRange(12.f,32.f)});
            Visual->AddPart(*Sphere, Material, 0, 1);
        }
    }
    Visual->SetLifeSpan(WaterEnd);
    Visual->SetActorTickEnabled(true);
}

ACelestDruidSkillVisual* ACelestDruidSkillVisual::WindCast(ACharacter& Caster, double Seconds, const FVector& Aim)
{
    if (Caster.GetNetMode() == NM_DedicatedServer || Seconds <= 0.)
        return nullptr;
    auto* Material = WindMaterial();
    auto* Mesh = Plane();
    if (!Material || !Mesh)
        return nullptr;
    auto* Visual = Local(*Caster.GetWorld(), FeetOf(Caster));
    if (!Visual)
        return nullptr;
    Visual->Effect = EEffect::Cast;
    Visual->Subject = &Caster;
    Visual->Duration = Seconds;
    Visual->Direction = Aim.GetSafeNormal2D(UE_DOUBLE_SMALL_NUMBER, Caster.GetActorForwardVector());
    Visual->AddPart(*Mesh, *Material, 5);
    for (int32 Index = 0; Index != 6; ++Index)
        Visual->AddPart(*Mesh, *Material, 1);
    for (int32 Index = 0; Index != 3; ++Index)
        Visual->AddPart(*Mesh, *Material, 2, 1);
    Visual->AddPart(*Mesh, *Material, 0, 3);
    Visual->SetLifeSpan(Seconds + .08);
    Visual->SetActorTickEnabled(true);
    return Visual;
}

void ACelestDruidSkillVisual::StopCast()
{
    if (Effect == EEffect::Cast)
        Destroy();
}

ACelestDruidSkillVisual* ACelestDruidSkillVisual::WindFlight(AActor& Projectile, const FVector& Aim, double Age)
{
    if (Projectile.GetNetMode() == NM_DedicatedServer)
        return nullptr;
    auto* Mesh = Plane();
    auto* Material = WindMaterial();
    if (!Mesh || !Material)
        return nullptr;
    const FVector At = Projectile.GetActorLocation();
    auto* Visual = Local(*Projectile.GetWorld(), At);
    if (!Visual)
        return nullptr;
    Visual->Effect = EEffect::Flight;
    Visual->Subject = &Projectile;
    Visual->Direction = Aim.GetSafeNormal(UE_DOUBLE_SMALL_NUMBER, Projectile.GetActorForwardVector());
    Visual->Clock = Age;
    Visual->LastPosition = At;
    Visual->AddPart(*Mesh, *Material, 0, 3);
    Visual->AddPart(*Mesh, *Material, 4);
    for (int32 Index = 0; Index != 3; ++Index)
        Visual->AddPart(*Mesh, *Material, 2, 1);
    Visual->SetActorTickEnabled(true);
    return Visual;
}

void ACelestDruidSkillVisual::WindImpact(UWorld& World, const FVector& Point, const FVector& Aim)
{
    const FTransform Transform(Aim.Rotation(), Point);
    auto* Visual = World.SpawnActorDeferred<ACelestDruidSkillVisual>(StaticClass(), Transform, nullptr, nullptr,
        ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
    if (!Visual)
        return;
    Visual->ImpactStartedAt = World.GetTimeSeconds();
    Visual->FinishSpawning(Transform);
    Visual->SetLifeSpan(.25);
    Visual->ForceNetUpdate();
}

void ACelestDruidSkillVisual::BeginPlay()
{
    Super::BeginPlay();
    if (!GetIsReplicated() || GetNetMode() == NM_DedicatedServer)
        return;
    auto* Mesh = Plane();
    auto* Material = WindMaterial();
    if (!Mesh || !Material)
        return;
    Direction = GetActorForwardVector();
    AddPart(*Mesh, *Material, 3, 4);
    SetActorTickEnabled(true);
}

void ACelestDruidSkillVisual::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(ACelestDruidSkillVisual, ImpactStartedAt, COND_InitialOnly);
}

void ACelestDruidSkillVisual::PlaceCard(int32 Index, const FVector& At, double Width, double Height, double Alpha,
                                      double Phase, FVector Axis, const FVector& Camera, bool bGround)
{
    auto* Part = Parts[Index].Get();
    Part->SetVisibility(Alpha > .005);
    if (Alpha <= .005)
        return;
    const FVector Normal = bGround ? FVector::UpVector : (Camera - At).GetSafeNormal();
    if (Axis.IsNearlyZero())
        Axis = Direction;
    Part->SetWorldLocationAndRotation(At, FRotationMatrix::MakeFromZX(Normal, Axis).ToQuat());
    Part->SetWorldScale3D(FVector(Width / 100., Height / 100., 1.));
    Materials[Index]->SetScalarParameterValue(TEXT("Phase"), Phase);
    Materials[Index]->SetScalarParameterValue(TEXT("Visibility"), Alpha);
}

void ACelestDruidSkillVisual::UpdateWater()
{
    const AActor* Recipient = Subject.Get();
    if (!Recipient)
    {
        Destroy();
        return;
    }
    const FVector Feet = FeetOf(*Recipient);
    SetActorLocation(Feet);
    Materials[0]->SetScalarParameterValue(TEXT("Age"), Clock / WaterCrest);
    for (int32 Index = 0; Index < Drops.Num(); ++Index)
    {
        const FDrop& Drop = Drops[Index];
        const double Time = (Clock - WaterCrest * (Drop.Start + .026)) / Drop.Lifetime;
        auto* Part = Parts[Index + 1].Get();
        Part->SetVisibility(Time > 0. && Time < 1.);
        if (!Part->IsVisible())
            continue;
        FVector Radial;
        const FVector Center = WaterPath(FMath::Min(.995, Drop.Start + Drop.Carry * Time), Radial);
        const double Height = Drop.Lift * Time - (.7 * Drop.Lift + 9.) * Time * Time;
        const FVector Position = Feet + Center + Radial * (3. + Drop.Drift * Time) + FVector::UpVector * Height;
        const FVector Axis(-Radial.Y, Radial.X, .45);
        Part->SetWorldLocationAndRotation(Position, FRotationMatrix::MakeFromZ(Axis + Radial * Time).ToQuat());
        Part->SetWorldScale3D(FVector(1., 1., 1.45 - .38 * Time) * (Drop.Size * .02));
        Materials[Index + 1]->SetScalarParameterValue(TEXT("DropOpacity"), Unit(7. * Time) * Unit((1. - Time) * 4.5));
    }
}

void ACelestDruidSkillVisual::UpdateCast(const FVector& Feet, const FVector& Camera)
{
    const double Progress = Unit(Clock / Duration);
    const double Age = Progress * WindCastReference;
    const FVector Right = FVector::CrossProduct(FVector::UpVector, Direction);
    auto WorldOffset = [&](const FVector& Point)
    {
        return -Direction * Point.X + Right * Point.Y + FVector::UpVector * Point.Z;
    };
    const double Sweep = Unit(Progress / WindGroundEnd);
    const double GroundAlpha = Unit(Sweep * 4.) * (1. - Unit((Progress - WindGroundEnd) / .29));
    PlaceCard(0, Feet + FVector::UpVector * 4., 123., 123., GroundAlpha, Sweep * .93, -Direction, Camera, true);
    const double Linger = 1. - Unit((Clock - Duration) / .08);
    for (int32 Index = 0; Index != 6; ++Index)
    {
        const double Along = Progress - Index * .053;
        const FVector Axis = WorldOffset(CastPath(Along + .025) - CastPath(Along - .025));
        PlaceCard(Index + 1, Feet + WorldOffset(CastPath(Along)), 40. - 2. * Index, 13. - Index * .6,
                  .88 * Linger * Unit((Along - WindGroundEnd + .022) / .095), Age + Index * .09, Axis, Camera);
    }
    static constexpr double Pickup[] = {.10,.21,.66};
    for (int32 Index = 0; Index != 3; ++Index)
    {
        const double Turn = 10. * Age + 2.1 * Index;
        const double Lag = FMath::Min(.09, Pickup[Index] * .45) * (1. - FMath::Pow(Progress, 4.));
        const FVector Offset(5. * FMath::Cos(Turn), (Index - 1.) * 12., 5. + 9. * Index);
        const FVector Position = CastPath(FMath::Max(Pickup[Index], Progress - Lag)) +
                                 Offset * Unit((Progress - Pickup[Index]) * 18.);
        PlaceCard(Index + 7, Feet + WorldOffset(Position), 8. + Index * .42, 14. + Index * .54,
                  Clock < Duration ? Unit((Progress - Pickup[Index] + .012) * 22.) : 0., Age,
                  WorldOffset(FVector(FMath::Cos(Turn), FMath::Sin(Turn), .46)), Camera);
    }
    const double Forming = Unit((Progress - .90) / .10);
    PlaceCard(10, Feet + WorldOffset(CastPath(1.)), 44. * (.65 + .35 * Forming),
              74. * (.53 + .27 * Forming), Clock < Duration ? .38 * Forming : 0., Age, Direction, Camera);
}

void ACelestDruidSkillVisual::UpdateFlight(const FVector& Camera)
{
    const AActor* Projectile = Subject.Get();
    if (Projectile && !Projectile->IsActorBeingDestroyed())
    {
        const FVector Position = Projectile->GetActorLocation();
        if (!Position.Equals(LastPosition, .02))
            Direction = (Position - LastPosition).GetSafeNormal();
        LastPosition = Position;
    }
    else if (FlightTail >= WindTail)
    {
        Destroy();
        return;
    }
    const bool bInFlight = IsValid(Projectile) && !Projectile->IsActorBeingDestroyed();
    const double Tail = 1. - Unit(FlightTail / WindTail);
    const double FadeIn = Unit(Clock / .07);
    const FVector Front = LastPosition;
    PlaceCard(0, Front, 44., 74. * (.8 + .2 * FadeIn), bInFlight ? Unit(.38 + FadeIn) : 0.,
              Clock, Direction, Camera);
    Materials[1]->SetScalarParameterValue(TEXT("Wrap"), 1. - Unit(FlightTail / .12));
    PlaceCard(1, Front + Direction * (FlightTail * FlightSpeed - 56.), 146., 100., .85 * Tail * FadeIn,
              Clock, Direction, Camera);
    const FVector Side = FVector::CrossProduct(FVector::UpVector, Direction).GetSafeNormal();
    for (int32 Index = 0; Index != 3; ++Index)
    {
        const double Turn = 10. * Clock + 2.1 * Index;
        const FVector Drift = Side * (FMath::Sin(Turn) * 22. + (Index - 1.) * 24.) +
                              FVector::UpVector * (FMath::Cos(Turn) * 24. + (Index - 1.) * 18.);
        const FVector Position = Front + Direction * ((FlightTail - .018 - Index * .033) * FlightSpeed) +
                                 Drift * Unit(Clock / .085);
        const FVector Axis = Direction * FMath::Cos(Turn) + Side * FMath::Sin(Turn) + FVector::UpVector * .46;
        PlaceCard(Index + 2, Position, 8. + Index * .42, 14. + Index * .54, Tail, Clock, Axis, Camera);
    }
}

void ACelestDruidSkillVisual::UpdateImpact(const FVector& Camera)
{
    const auto* State = GetWorld()->GetGameState();
    const double Now = State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
    const double Age = FMath::Max(0., Now - ImpactStartedAt);
    PlaceCard(0, GetActorLocation(), 42., 76., 1. - Unit(Age / .12), Age, Direction, Camera);
}

void ACelestDruidSkillVisual::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    Clock += DeltaSeconds;
    if (Effect == EEffect::Water)
    {
        UpdateWater();
        return;
    }
    const APlayerController* Player = GetWorld()->GetFirstPlayerController();
    const FVector Camera = Player && Player->PlayerCameraManager ? Player->PlayerCameraManager->GetCameraLocation() :
                           GetActorLocation() + FVector(0., -720., 230.);
    if (Effect == EEffect::Cast)
    {
        if (const auto* Caster = Subject.Get())
            UpdateCast(FeetOf(*Caster), Camera);
        else
            Destroy();
    }
    else if (Effect == EEffect::Flight)
    {
        if (!Subject.IsValid() || Subject->IsActorBeingDestroyed())
            FlightTail += DeltaSeconds;
        UpdateFlight(Camera);
    }
    else
        UpdateImpact(Camera);
}
