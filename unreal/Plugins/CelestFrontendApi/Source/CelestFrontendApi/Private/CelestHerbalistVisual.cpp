#include "CelestHerbalistVisual.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

namespace
{
constexpr TCHAR Folder[] = TEXT("/Game/Combat/VFX/HerbalistSkills/");
constexpr double CloudHeight = 1245., CloudHalf = 1340.;

UMaterialInterface* Material(const TCHAR* Name)
{
    const FString Path = FString::Printf(TEXT("%s%s.%s"), Folder, Name, Name);
    return LoadObject<UMaterialInterface>(nullptr, *Path, nullptr, LOAD_NoWarn);
}

FTransform Segment(FVector From, FVector To, double Width)
{
    const FVector Offset = To - From;
    return FTransform(FRotationMatrix::MakeFromZ(Offset).ToQuat(), (From + To) * .5,
                      FVector(Width / 50., Width / 50., Offset.Size() / 100.));
}

void SetSegments(UInstancedStaticMeshComponent& Mesh, const TArray<FTransform>& Sections)
{
    if (Mesh.GetInstanceCount() != Sections.Num())
    {
        Mesh.ClearInstances();
        Mesh.AddInstances(Sections, false, true, false);
    }
    else if (!Sections.IsEmpty())
        Mesh.BatchUpdateInstancesTransforms(0, Sections, true, true, true);
}

FLinearColor VectorParameter(FVector Value)
{
    return FLinearColor(Value.X, Value.Y, Value.Z, 0.f);
}
}

double CelestHerbalist::ChargeSize(double Progress)
{
    return .28 + .32 * FMath::SmoothStep(.24, .43, Progress) + .40 * FMath::SmoothStep(.62, .88, Progress);
}

FVector CelestHerbalist::Hand(const AActor& Character)
{
    if (auto* Mesh = Character.FindComponentByClass<USkeletalMeshComponent>())
        if (Mesh->DoesSocketExist(TEXT("hand_r")))
        {
            const FVector Wrist = Mesh->GetSocketLocation(TEXT("hand_r"));
            return Mesh->DoesSocketExist(TEXT("index_01_r"))
                ? FMath::Lerp(Wrist, Mesh->GetSocketLocation(TEXT("index_01_r")), .85) : Wrist;
        }
    return Character.GetActorLocation() + Character.GetActorForwardVector() * 35. + FVector(0., 0., 35.);
}

FVector CelestHerbalist::Torso(const AActor& Target)
{
    if (auto* Mesh = Target.FindComponentByClass<USkeletalMeshComponent>())
        if (Mesh->DoesSocketExist(TEXT("spine_04")))
            return Mesh->GetSocketLocation(TEXT("spine_04"));
    return Target.GetComponentsBoundingBox(true).GetCenter();
}

ACelestHerbalistVisual::ACelestHerbalistVisual()
{
    PrimaryActorTick.bCanEverTick = true;
    bReplicates = true;
    NetUpdateFrequency = 30.;
    NetCullDistanceSquared = FMath::Square(6500.);
    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
}

ACelestHerbalistVisual* ACelestHerbalistVisual::Show(UWorld& World, EHerbalistLook Look, FVector From,
                                                   double Duration, AActor* Subject, FVector End, bool bNetworked)
{
    if (!bNetworked && World.GetNetMode() == NM_DedicatedServer)
        return nullptr;
    const FTransform Transform(From);
    auto* Visual = World.SpawnActorDeferred<ACelestHerbalistVisual>(StaticClass(), Transform);
    if (!Visual)
        return nullptr;
    Visual->SetReplicates(bNetworked);
    Visual->Start.From = From;
    Visual->Start.End = End;
    Visual->Start.Look = uint8(Look);
    Visual->Start.Subject = Subject;
    Visual->bFollowsProjectile = !bNetworked && (Look == EHerbalistLook::TargetedBolt || Look == EHerbalistLook::BallFlight);
    Visual->Start.Duration = FMath::Max(.01, Duration);
    const auto* State = World.GetGameState();
    Visual->Start.Began = State ? State->GetServerWorldTimeSeconds() : World.GetTimeSeconds();
    Visual->LastTip = From;
    Visual->FinishSpawning(Transform);
    Visual->SetLifeSpan(Duration + .25);
    Visual->InitializeVisual();
    return Visual;
}

void ACelestHerbalistVisual::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(ACelestHerbalistVisual, Start);
    DOREPLIFETIME(ACelestHerbalistVisual, FlashAt);
}

double ACelestHerbalistVisual::Age() const
{
    const auto* State = GetWorld()->GetGameState();
    return FMath::Max(0., (State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds()) - Start.Began);
}

void ACelestHerbalistVisual::Resolve(FVector End, bool bGroundMiss)
{
    Start.Subject = nullptr;
    Start.End = End;
    ForceNetUpdate();
    if (bGroundMiss)
    {
        FTimerHandle Impact;
        GetWorldTimerManager().SetTimer(Impact, FTimerDelegate::CreateWeakLambda(this, [this, End]()
        {
            Show(*GetWorld(), EHerbalistLook::Spark, End + FVector(0., 0., 6.), .18);
        }), FMath::Max(.001, CelestHerbalist::Descent - Age()), false);
    }
}

void ACelestHerbalistVisual::FlashCloud()
{
    FlashAt = Age();
    ForceNetUpdate();
}

FVector ACelestHerbalistVisual::GroundMiss(FVector Ground) const
{
    const FVector Tip = LastTip;
    FHitResult Hit;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(StormGroundMiss), false, this);
    if (Start.Subject)
        Query.AddIgnoredActor(Start.Subject);
    const FVector Below(Tip.X, Tip.Y, Ground.Z - 4000.);
    FCollisionObjectQueryParams Terrain(ECC_WorldStatic);
    Terrain.AddObjectTypesToQuery(ECC_WorldDynamic);
    if (GetWorld()->LineTraceSingleByObjectType(Hit, Tip, Below, Terrain, Query))
        return Hit.ImpactPoint;
    return FVector(Tip.X, Tip.Y, Ground.Z);
}

void ACelestHerbalistVisual::InitializeVisual()
{
    if (GetNetMode() == NM_DedicatedServer || Start.Duration <= 0.f || Body || Wires)
        return;
    const auto Look = EHerbalistLook(Start.Look);
    const bool bCloud = Look == EHerbalistLook::Cloud;
    const bool bOrb = Look == EHerbalistLook::BallCast || Look == EHerbalistLook::BallFlight ||
                      Look == EHerbalistLook::BallImpact || Look == EHerbalistLook::Spark ||
                      Look == EHerbalistLook::TargetedCast;
    const auto Configure = [this](UStaticMeshComponent& Mesh, const TCHAR* MeshPath)
    {
        Mesh.SetupAttachment(RootComponent);
        Mesh.SetStaticMesh(LoadObject<UStaticMesh>(nullptr, MeshPath));
        Mesh.SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh.SetCanEverAffectNavigation(false);
        Mesh.SetCastShadow(false);
        Mesh.SetAffectDistanceFieldLighting(false);
        Mesh.RegisterComponent();
    };
    if (bCloud || bOrb)
    {
        Body = NewObject<UStaticMeshComponent>(this);
        Configure(*Body, bCloud ? TEXT("/Engine/BasicShapes/Cube.Cube") : TEXT("/Engine/BasicShapes/Sphere.Sphere"));
        Surface = Body->CreateDynamicMaterialInstance(0,
            Material(bCloud ? TEXT("M_RagingStormCloudPreview") : TEXT("M_BallLightningPreview")));
    }
    if (bOrb)
    {
        Light = NewObject<UPointLightComponent>(this);
        Light->SetupAttachment(RootComponent);
        Light->SetCastShadows(false);
        Light->SetLightColor(FLinearColor(.10f, .43f, 1.f));
        Light->SetAttenuationRadius(Look == EHerbalistLook::TargetedCast ? 100.f : 165.f);
        Light->SetIntensity(0.f);
        Light->RegisterComponent();
    }
    if (bCloud)
        if (auto* Shade = Material(TEXT("M_RagingStormGroundShade")))
        {
            GroundShade = NewObject<UDecalComponent>(this);
            GroundShade->SetupAttachment(RootComponent);
            GroundShade->SetRelativeRotation(FRotator(-90., 0., 0.));
            GroundShade->DecalSize = FVector(180., 864., 864.);
            GroundShade->SetDecalMaterial(Shade);
            GroundShade->RegisterComponent();
            GroundShadeSurface = GroundShade->CreateDynamicMaterialInstance();
        }
    if (!bCloud)
    {
        const auto CreateWires = [&]()
        {
            auto* Mesh = NewObject<UInstancedStaticMeshComponent>(this);
            Configure(*Mesh, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
            return Mesh;
        };
        Wires = CreateWires();
        WireSurface = Wires->CreateDynamicMaterialInstance(0, Material(TEXT("M_RagingStormLightningPreview")));
        if (bOrb && Look != EHerbalistLook::Spark && Look != EHerbalistLook::TargetedCast)
        {
            VioletWires = CreateWires();
            VioletSurface = VioletWires->CreateDynamicMaterialInstance(0, Material(TEXT("M_RagingStormLightningPreview")));
        }
    }
}

void ACelestHerbalistVisual::RenderOrb(double Elapsed, EHerbalistLook Look)
{
    const double Progress = FMath::Clamp(Elapsed / Start.Duration, 0., 1.);
    FVector Center = Start.From;
    double Radius = CelestHerbalist::BallRadius, Gain = 1.;
    if (Look == EHerbalistLook::BallCast || Look == EHerbalistLook::TargetedCast)
    {
        if (!IsValid(Start.Subject))
            return;
        const bool bBall = Look == EHerbalistLook::BallCast;
        Radius = bBall ? Radius * CelestHerbalist::ChargeSize(Progress) : 3. + Progress * 5.;
        Center = CelestHerbalist::Hand(*Start.Subject) + Start.Subject->GetActorForwardVector() * (bBall ? 14. * Progress : 2.);
        Gain = FMath::SmoothStep(0., .09, Progress) * (.44 + .56 * Radius / CelestHerbalist::BallRadius);
    }
    else if (Look == EHerbalistLook::BallFlight)
    {
        if (!IsValid(Start.Subject))
        {
            Destroy();
            return;
        }
        Center = Start.Subject->GetActorLocation();
    }
    else
    {
        const bool bSpark = Look == EHerbalistLook::Spark;
        Radius *= bSpark ? .15 + Progress * .32 : 1. + Progress * 1.06;
        Gain = 1.45 * FMath::Square(1. - Progress);
    }
    Body->SetWorldLocation(Center);
    Body->SetWorldScale3D(FVector(Radius / 50.));
    Light->SetWorldLocation(Center);
    Light->SetIntensity((Look == EHerbalistLook::Spark ? 95.f : 19.f) * Gain);
    if (Surface)
    {
        Surface->SetScalarParameterValue(TEXT("OrbRadius"), Radius);
        Surface->SetScalarParameterValue(TEXT("Age"), Elapsed);
        Surface->SetScalarParameterValue(TEXT("Gain"), Gain);
    }
    TArray<FTransform> Blue, Violet;
    if (Gain > .005 && Look == EHerbalistLook::Spark)
    {
        FRandomStream Random(57);
        for (int32 Index = 0; Index < 12; ++Index)
        {
            const FVector Velocity = Random.VRand() * Random.FRandRange(120.f, 320.f);
            const FVector Head = Center + Velocity * (Elapsed + .02);
            Blue.Add(Segment(Head - Velocity * (.02 + Gain * .02), Head, .50 + .45 * Gain));
        }
    }
    if (Gain > .005 && VioletWires)
    {
        FRandomStream Random(69);
        for (int32 Arc = 0; Arc != 5; ++Arc)
        {
            const FRotator Rotation(32. + Arc * 36., Arc * 40., Arc * 57.);
            FVector Previous;
            for (int32 Step = 0; Step != 13; ++Step)
            {
                const double Angle = Step * (.21 + .019 * Arc) + Elapsed * (2.9 + .55 * Arc) + Arc * 1.9;
                const double Jag = Random.FRandRange(-.13, .13);
                const double Radial = Random.FRandRange(.91, 1.13);
                const FVector Point = Center + Rotation.RotateVector(FVector(FMath::Cos(Angle), FMath::Sin(Angle), Jag)) * (Radius * Radial);
                if (Step)
                {
                    const double Taper = .5 + .5 * FMath::Sin(PI * (Step - .5) / 12.);
                    (Arc < 2 ? Blue : Violet).Add(Segment(Previous, Point, Radius * .014 * Taper));
                }
                Previous = Point;
            }
        }
    }
    SetSegments(*Wires, Blue);
    if (VioletWires)
        SetSegments(*VioletWires, Violet);
    if (WireSurface)
        WireSurface->SetVectorParameterValue(TEXT("LightningColor"), FLinearColor(.29f, 1.68f, 5.f) * (.55 * Gain));
    if (VioletSurface)
        VioletSurface->SetVectorParameterValue(TEXT("LightningColor"), FLinearColor(1.02f, .31f, 4.8f) * (.55 * Gain));
}

void ACelestHerbalistVisual::RenderBolt(double Elapsed, EHerbalistLook Look)
{
    constexpr int32 Steps = 18;
    const bool bStorm = Look == EHerbalistLook::StormBolt;
    const bool bProjectile = Look == EHerbalistLook::TargetedBolt && IsValid(Start.Subject);
    const FVector End = IsValid(Start.Subject)
        ? (bStorm ? CelestHerbalist::Torso(*Start.Subject) : Start.Subject->GetActorLocation()) : FVector(Start.End);
    const double Reveal = bStorm ? FMath::Clamp(Elapsed / CelestHerbalist::Descent, 0., 1.) : 1.;
    const FVector From = Start.From;
    const FVector Along = (End - From).GetSafeNormal();
    const FVector Side = FVector::CrossProduct(Along, bStorm ? FVector::ForwardVector : FVector::UpVector).GetSafeNormal();
    const FVector Up = FVector::CrossProduct(Side, Along);
    FRandomStream Random(GetTypeHash(From));
    TArray<FTransform> Shapes;
    FVector Previous = From;
    for (int32 Index = 1; Index <= Steps; ++Index)
    {
        const double Step = double(Index) / Steps;
        const double Jag = Index == Steps ? 0. : (bStorm ? 55. : 28.);
        const double Across = Random.FRandRange(-Jag, Jag);
        const double Height = Random.FRandRange(-Jag, Jag);
        if (Reveal <= double(Index - 1) / Steps)
            break;
        const FVector Ideal = FMath::Lerp(From, End, Step) + Side * Across + Up * Height;
        if (bStorm && Reveal >= Step && BoltPath.Num() < Index)
            BoltPath.Add(Ideal);
        const FVector Point = bStorm && BoltPath.IsValidIndex(Index - 1) && Index < Steps
            ? BoltPath[Index - 1] : FMath::Lerp(Previous, Ideal, FMath::Min(1., Reveal * Steps - Index + 1.));
        if (!Point.Equals(Previous, .1))
            Shapes.Add(Segment(Previous, Point, (bStorm ? 3.2 : 2.45) - Index * .065));
        if (Index == 4 || Index == 9 || Index == 13)
        {
            const FVector Fork = Point + Along * 45. + Side * (Index == 9 ? -62. : 56.) + Up * 32.;
            const FVector ForkEnd = Fork + Along * 26. + Side * (Index == 9 ? -40. : 28.);
            Shapes.Add(Segment(Point, Fork, 1.0));
            Shapes.Add(Segment(Fork, ForkEnd, .65));
        }
        Previous = Point;
    }
    SetSegments(*Wires, Shapes);
    if (WireSurface)
    {
        const double Gain = bStorm ? (.35 + .65 * Reveal) * (1. - .67 * FMath::SmoothStep(CelestHerbalist::Descent, double(Start.Duration), Elapsed))
                                   : bProjectile ? .8 : 1. - FMath::SmoothStep(.015, double(Start.Duration), Elapsed);
        WireSurface->SetVectorParameterValue(TEXT("LightningColor"), FLinearColor(3.2f, 6.6f, 16.f) * Gain);
    }
}

void ACelestHerbalistVisual::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (Start.Duration <= 0.f)
        return;
    const EHerbalistLook Look = EHerbalistLook(Start.Look);
    const double Elapsed = Age();
    if (bFollowsProjectile && (!IsValid(Start.Subject) || Start.Subject->IsActorBeingDestroyed()))
    {
        Destroy();
        return;
    }
    if (Look == EHerbalistLook::StormBolt && IsValid(Start.Subject))
        LastTip = FMath::Lerp(FVector(Start.From), CelestHerbalist::Torso(*Start.Subject),
                             FMath::Clamp(Elapsed / CelestHerbalist::Descent, 0., 1.));
    if (GetNetMode() == NM_DedicatedServer)
        return;
    if (Elapsed >= Start.Duration && Look != EHerbalistLook::BallFlight)
    {
        SetActorHiddenInGame(true);
        return;
    }
    if (Look == EHerbalistLook::Cloud && Surface)
    {
        const double Growth = FMath::SmoothStep(0., .94, Elapsed);
        const FVector Half(CloudHalf * (.22 + .78 * Growth), CloudHalf * (.40 + .60 * Growth),
                           280. * (.64 + .36 * Growth));
        Body->SetWorldLocation(FVector(Start.From) + FVector(0., 0., CloudHeight - 105. * (1. - Growth)));
        Body->SetWorldScale3D(Half / 50.);
        Surface->SetVectorParameterValue(TEXT("Extents"), VectorParameter(Half));
        Surface->SetScalarParameterValue(TEXT("Age"), Elapsed);
        const double Openness = FMath::Min(1., Growth * 3.) *
            (1. - FMath::SmoothStep(double(Start.Duration) - .55, double(Start.Duration), Elapsed));
        Surface->SetScalarParameterValue(TEXT("Openness"), Openness);
        Surface->SetScalarParameterValue(TEXT("Flash"), FMath::Clamp(1. - (Elapsed - FlashAt) / .22, 0., 1.) *
            (Elapsed >= FlashAt ? 1. : 0.));
        if (GroundShadeSurface)
        {
            GroundShadeSurface->SetVectorParameterValue(TEXT("Growth"),
                FLinearColor(.22 + .78 * Growth, .40 + .60 * Growth, 0., 0.));
            GroundShadeSurface->SetScalarParameterValue(TEXT("Age"), Elapsed);
            GroundShadeSurface->SetScalarParameterValue(TEXT("Openness"), Openness);
        }
    }
    else if (Body && Wires)
        RenderOrb(Elapsed, Look);
    else if (Wires)
        RenderBolt(Elapsed, Look);
}
