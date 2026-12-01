#include "CelestDruidPresentation.h"
#include "CelestArrowProjectile.h"

#include "Components/DynamicMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "UDynamicMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"

namespace
{
constexpr auto Plane = TEXT("Plane");
constexpr auto Sphere = TEXT("Sphere");
constexpr auto Cylinder = TEXT("Cylinder");
constexpr auto Core = TEXT("/Game/Combat/Materials/M_AutoAttackCometCore.M_AutoAttackCometCore");
constexpr auto Glow = TEXT("/Game/Combat/Materials/M_AutoAttackCometGlow.M_AutoAttackCometGlow");
constexpr auto Fog = TEXT("/Game/Combat/Healing/Drafts/M_HealingFog_Draft.M_HealingFog_Draft");
constexpr auto Water = TEXT("M_WaterPower");
constexpr auto Mana = TEXT("M_DruidManaExplosion");
constexpr auto Vacuum = TEXT("M_DruidVacuum");
constexpr auto WindHeight = 1500.;
constexpr auto Judgement = TEXT("/Game/Combat/VFX/LightmageSkills/M_HeavenJudgementPreview.M_HeavenJudgementPreview");
constexpr auto Filament = TEXT("/Game/Combat/Projectiles/Arrow/SkillEffects/M_ArrowFilament.M_ArrowFilament");
constexpr auto CrossAtlas = TEXT("/Game/Combat/VFX/LightmageSkills/M_HolyCrossPreview.M_HolyCrossPreview");
const FVector Up = FVector::UpVector;

double Unit(double T) { return FMath::Clamp(T, 0., 1.); }
double Ease(double Value) { const double T = Unit(Value); return T * T * (3. - 2. * T); }

UMaterialInterface* LoadSurface(const TCHAR* Name)
{
    const FString Path = Name[0] == '/' ? FString(Name) :
        FString::Printf(TEXT("/Game/Combat/VFX/DruidSkills/%s.%s"), Name, Name);
    return LoadObject<UMaterialInterface>(nullptr, *Path, nullptr, LOAD_NoWarn);
}

UStaticMesh* LoadShape(const TCHAR* Name)
{
    const FString Path = Name[0] == '/' ? FString(Name) : FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Name, Name);
    return LoadObject<UStaticMesh>(nullptr, *Path);
}

FVector GroundAt(UWorld& World, FVector Point, const AActor* Ignore = nullptr)
{
    FHitResult Hit;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(DruidVisualFloor), false, Ignore);
    if (World.LineTraceSingleByObjectType(Hit, Point + Up * 45., Point - Up * 280.,
                                         FCollisionObjectQueryParams(ECC_WorldStatic), Query))
        return Hit.ImpactPoint;
    return Point;
}

FVector Socket(const AActor& Actor, FName Bone, FVector Fallback)
{
    const auto* Mesh = Actor.FindComponentByClass<USkeletalMeshComponent>();
    return Mesh && Mesh->DoesSocketExist(Bone) ? Mesh->GetSocketLocation(Bone) : Fallback;
}

FVector Arc(double Angle) { return FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.); }

void Tube(UDynamicMeshComponent& Component, const TArray<FVector>& Path, FVector Guide,
          double Width, double Depth, double U0 = 0., double U1 = 1.)
{
    using namespace UE::Geometry;
    constexpr int32 Sides = 8;
    FDynamicMesh3 Mesh;
    Mesh.EnableAttributes();
    auto* UV = Mesh.Attributes()->PrimaryUV();
    for (int32 Row = 0; Row < Path.Num(); ++Row)
    {
        const double T = double(Row) / (Path.Num() - 1);
        const FVector Tangent = (Path[FMath::Min(Row + 1, Path.Num() - 1)] - Path[FMath::Max(Row - 1, 0)]).GetSafeNormal();
        FVector Binormal = FVector::CrossProduct(Tangent, Guide).GetSafeNormal();
        if (Binormal.IsNearlyZero())
            Binormal = FRotationMatrix::MakeFromX(Tangent).GetUnitAxis(EAxis::Y);
        Guide = FVector::CrossProduct(Binormal, Tangent);
        const double Taper = FMath::Lerp(1., .28, Ease((T - .82) / .18));
        for (int32 Side = 0; Side <= Sides; ++Side)
        {
            const double V = double(Side) / Sides;
            const FVector Offset = Guide * (Width * FMath::Cos(2. * PI * V)) + Binormal * (Depth * FMath::Sin(2. * PI * V));
            const int32 Index = Mesh.AppendVertex(Path[Row] - Component.GetComponentLocation() + Offset * Taper);
            UV->AppendElement(FVector2f(FMath::Lerp(U0, U1, T), V));
            if (Row == 0 || Side == 0)
                continue;
            const int32 Prev = Index - Sides - 1;
            for (const FIndex3i Tri : {FIndex3i(Prev - 1, Prev, Index - 1), FIndex3i(Prev, Index, Index - 1)})
                if (const int32 Id = Mesh.AppendTriangle(Tri); Id >= 0)
                    UV->SetTriangle(Id, Tri);
        }
    }
    Component.GetDynamicMesh()->SetMesh(MoveTemp(Mesh));
}

void Spiral(TArray<FVector>& Path, FVector Center, FVector X, FVector Y, FVector Axis,
            double Phase, double Turns, double Height, int32 Count)
{
    for (int32 Index = 0; Index <= Count; ++Index)
    {
        const double T = double(Index) / Count;
        const double Angle = Phase + 2. * PI * Turns * T;
        Path.Add(Center + X * FMath::Cos(Angle) + Y * FMath::Sin(Angle) + Axis * (Height * T));
    }
}
}

ACelestDruidPresentation::ACelestDruidPresentation()
{
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
    bReplicates = true;
    SetReplicateMovement(false);
    SetNetCullDistanceSquared(FMath::Square(7000.));
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    PrimaryActorTick.TickGroup = TG_PostUpdateWork;
}

ACelestDruidPresentation* ACelestDruidPresentation::Show(UWorld& World, EDruidLook Look, FVector Point,
    double Seconds, AActor* Subject, double Size, double Height)
{
    FDruidVisualStart Visual;
    Visual.Subject = Subject;
    Visual.Duration = Seconds;
    Visual.Size = Size;
    Visual.Height = Height;
    Visual.Look = uint8(Look);
    return SpawnVisual(World, Point, Visual);
}

void ACelestDruidPresentation::ShowAuroraWave(UWorld& World, FVector Point, double Yaw, double Length,
    double Width, double BreakDistance)
{
    if (Length <= 0. || Width <= 0.)
        return;
    FDruidVisualStart Visual;
    Visual.Duration = .70f;
    Visual.Size = Yaw;
    Visual.AuroraGeometry = FVector_NetQuantize10(Length, Width, BreakDistance);
    Visual.Look = uint8(EDruidLook::AuroraWave);
    SpawnVisual(World, Point, Visual);
}

ACelestDruidPresentation* ACelestDruidPresentation::SpawnVisual(UWorld& World, FVector Point, FDruidVisualStart Visual)
{
    FTransform Transform(FRotator::ZeroRotator, Point);
    const auto Look = EDruidLook(Visual.Look);
    const bool bWard = Look == EDruidLook::AuraSuppression || Look == EDruidLook::AuraSuppressionGather ||
                       Look == EDruidLook::SanctifiedBarrier || Look == EDruidLook::SanctifiedBarrierGather;
    auto* Actor = World.SpawnActorDeferred<ACelestDruidPresentation>(
        StaticClass(), Transform, bWard ? Visual.Subject.Get() : nullptr);
    if (!Actor)
        return nullptr;
    Actor->bNetUseOwnerRelevancy = bWard;
    Visual.Started = World.GetTimeSeconds();
    Actor->Start = Visual;
    Actor->FinishSpawning(Transform);
    Actor->SetLifeSpan(Visual.Duration + .22);
    Actor->OnRep_Start();
    return Actor;
}

FVector ACelestDruidPresentation::Ground(const AActor& Actor)
{
    FVector Point = Actor.GetActorLocation() - Up * Actor.GetSimpleCollisionHalfHeight();
    return GroundAt(*Actor.GetWorld(), Point, &Actor);
}

void ACelestDruidPresentation::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME_CONDITION(ACelestDruidPresentation, Start, COND_InitialOnly);
}

void ACelestDruidPresentation::Add(const TCHAR* Mesh, const TCHAR* Material, double Mode)
{
    auto* Piece = NewObject<UStaticMeshComponent>(this);
    Piece->SetupAttachment(GetRootComponent());
    Piece->SetStaticMesh(LoadShape(Mesh));
    Piece->SetMobility(EComponentMobility::Movable);
    Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Piece->SetCastShadow(false);
    Piece->SetVisibility(false);
    Piece->RegisterComponent();
    auto* Surface = LoadSurface(Material);
    auto* Tint = Surface ? Piece->CreateDynamicMaterialInstance(0, Surface) : nullptr;
    if (Tint)
        Tint->SetScalarParameterValue(TEXT("Mode"), Mode);
    Pieces.Add(Piece);
    Tints.Add(Tint);
}

void ACelestDruidPresentation::AddStream(const TCHAR* Material)
{
    auto* Part = NewObject<UDynamicMeshComponent>(this);
    Part->SetupAttachment(GetRootComponent());
    Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Part->SetCastShadow(false);
    Part->RegisterComponent();
    auto* Surface = LoadSurface(Material);
    if (Surface)
        Part->SetMaterial(0, Surface);
    Streams.Add(Part);
    StreamTints.Add(Surface ? Part->CreateDynamicMaterialInstance(0, Surface) : nullptr);
}

void ACelestDruidPresentation::AddParticles(const TCHAR* Material, int32 Count)
{
    auto* Surface = LoadSurface(Material);
    if (!Surface)
        return;
    Particles = NewObject<UInstancedStaticMeshComponent>(this);
    Particles->SetupAttachment(GetRootComponent());
    Particles->SetStaticMesh(LoadShape(Sphere));
    Particles->SetMobility(EComponentMobility::Movable);
    Particles->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Particles->SetCastShadow(false);
    Particles->RegisterComponent();
    ParticleTint = Particles->CreateDynamicMaterialInstance(0, Surface);
    FRandomStream Random(219);
    TArray<FTransform> Empty;
    for (int32 I = 0; I < Count; ++I)
    {
        Seeds.Emplace(Random.FRand(), Random.FRand(), Random.FRand(), Random.FRand());
        Empty.Emplace(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector);
    }
    Particles->AddInstances(Empty, false, false, false);
}

void ACelestDruidPresentation::Place(int32 I, FVector Point, FVector Scale, FRotator Rotation, double Age, double Alpha)
{
    Pieces[I]->SetVisibility(Alpha > .003 && Tints[I] != nullptr);
    if (!Pieces[I]->IsVisible())
        return;
    Pieces[I]->SetWorldTransform(FTransform(Rotation, Point, Scale));
    Tints[I]->SetScalarParameterValue(TEXT("Age"), Age);
    Tints[I]->SetScalarParameterValue(TEXT("Phase"), Age);
    Tints[I]->SetScalarParameterValue(TEXT("Visibility"), Alpha);
    Tints[I]->SetVectorParameterValue(TEXT("HotColor"), FLinearColor(1.9, 1.15, .32) * Alpha);
}

void ACelestDruidPresentation::OnRep_Start()
{
    if (GetNetMode() == NM_DedicatedServer || Start.Duration <= 0.f || IsActorTickEnabled())
        return;
    switch (EDruidLook(Start.Look))
    {
    case EDruidLook::ShacklesGust:
        Add(Plane, TEXT("M_DruidShacklesGust"));
        LastGust = GetActorLocation();
        break;
    case EDruidLook::ShacklesGrip:
        Add(Plane, TEXT("M_DruidShacklesIntake"));
        AddStream(TEXT("M_DruidShacklesFlow"));
        break;
    case EDruidLook::SkyGather:
        Add(Sphere, Core);
        break;
    case EDruidLook::SkyImpact:
        Add(Cylinder, Core); Add(Cylinder, Glow); Add(Sphere, Glow);
        AddParticles(Core, 50);
        break;
    case EDruidLook::ManaGather:
        Add(Plane, Mana, 3.);
        AddParticles(Mana, 140);
        break;
    case EDruidLook::ManaBurst:
        for (int32 I = 0; I < 3; ++I) Add(Plane, Mana, 1.);
        Add(Plane, Mana, 2.);
        break;
    case EDruidLook::Rain:
        AddParticles(Core, FMath::Clamp(FMath::RoundToInt(Start.Height * .28f), 85, 300));
        break;
    case EDruidLook::RainSteam:
        for (int32 I = 0; I < 3; ++I) Add(Plane, Fog);
        break;
    case EDruidLook::Vacuum:
        Add(Sphere, Vacuum); Add(Plane, Vacuum); Add(Plane, Vacuum); Add(Plane, Glow);
        break;
    case EDruidLook::PressureWave:
        Add(Sphere, Vacuum); Add(Sphere, Vacuum); Add(Plane, Vacuum);
        break;
    case EDruidLook::Elements:
        Add(Plane, TEXT("M_DruidElementsGust"));
        for (int32 I = 0; I < 5; ++I)
            Add(TEXT("/Game/Combat/VFX/HealerIce/SM_WaterSphere_Shard0.SM_WaterSphere_Shard0"), TEXT("M_DruidElementsStone"));
        for (int32 I = 0; I < 27; ++I) Add(Sphere, Water);
        for (int32 I = 0; I < 3; ++I) AddStream(TEXT("M_DruidElementsFlow"));
        for (int32 I = 0; I < 2; ++I) AddStream(TEXT("M_DruidElementsFire"));
        break;
    case EDruidLook::PunishingLight:
        Add(Cylinder, Filament);
        ImpactLight = NewObject<UPointLightComponent>(this);
        ImpactLight->SetupAttachment(GetRootComponent());
        ImpactLight->SetRelativeLocation(Up * 52.);
        ImpactLight->SetMobility(EComponentMobility::Movable);
        ImpactLight->SetCastShadows(false);
        ImpactLight->SetAttenuationRadius(230.);
        ImpactLight->SetLightColor(FLinearColor(1., .64, .23));
        ImpactLight->SetIntensity(0.);
        ImpactLight->RegisterComponent();
        break;
    case EDruidLook::HeavenJudgement:
        for (const int32 Mode : {0, 1, 1, 2, 4, 3}) Add(Plane, Judgement, Mode);
        for (int32 I = 0; I < 18; ++I) Add(Plane, Judgement, 3);
        break;
    case EDruidLook::HolyDestruction:
        for (int32 I = 0; I < 3; ++I)
        {
            Add(TEXT("Cone"), Filament);
            Add(TEXT("Cone"), Filament);
        }
        break;
    case EDruidLook::FaithWings:
        for (int32 I = 0; I < 2; ++I)
        {
            Add(TEXT("/Game/Combat/VFX/LightmageSkills/SM_FaithWingsPreview.SM_FaithWingsPreview"),
                TEXT("/Game/Combat/VFX/LightmageSkills/M_FaithWingsPreview.M_FaithWingsPreview"));
            if (Tints[I])
                Tints[I]->SetScalarParameterValue(TEXT("WingHalf"), I);
        }
        break;
    case EDruidLook::HolyCrossGather: case EDruidLook::HolyCrossFlight:
        Add(TEXT("/Game/Combat/VFX/LightmageSkills/SM_HolyCrossLightBody.SM_HolyCrossLightBody"),
            TEXT("/Game/Combat/VFX/LightmageSkills/M_HolyCrossLightBody.M_HolyCrossLightBody"));
        Add(Plane, CrossAtlas);
        SetAtlasTile(1, 8, 8, 640, 720);
        break;
    case EDruidLook::HolyCrossImpact:
        EffectGround = GroundAt(*GetWorld(), GetActorLocation());
        Add(Plane, CrossAtlas);
        SetAtlasTile(0, 672, 8, 336, 292);
        Add(Plane, CrossAtlas);
        SetAtlasTile(1, 672, 326, 216, 228);
        break;
    case EDruidLook::NovaGather:
        Add(Sphere, Core);
        break;
    case EDruidLook::DivineNova:
        EffectGround = GroundAt(*GetWorld(), GetActorLocation());
        Add(Sphere, Glow);
        Add(Sphere, Glow);
        Add(Plane, CrossAtlas);
        SetAtlasTile(2, 672, 326, 216, 228);
        break;
    case EDruidLook::AuraSuppression: case EDruidLook::AuraSuppressionGather:
        // The character mesh may arrive after the initial visual payload.
        break;
    case EDruidLook::SanctifiedBarrier: case EDruidLook::SanctifiedBarrierGather:
        Add(TEXT("/Game/Combat/VFX/LightmageSkills/SM_SanctifiedBarrierPreview.SM_SanctifiedBarrierPreview"),
            TEXT("/Game/Combat/VFX/LightmageSkills/M_SanctifiedBarrierPreview.M_SanctifiedBarrierPreview"));
        break;
    case EDruidLook::AuroraGather:
        for (int32 I = 0; I < 3; ++I) Add(Sphere, Glow);
        EffectGround = GroundAt(*GetWorld(), GetActorLocation());
        break;
    case EDruidLook::AuroraWave:
        Add(TEXT("/Game/Combat/VFX/LightmageSkills/SM_AuroraWavesPreview.SM_AuroraWavesPreview"),
            TEXT("/Game/Combat/VFX/LightmageSkills/M_AuroraWavesPreview.M_AuroraWavesPreview"));
        EffectGround = GroundAt(*GetWorld(), GetActorLocation());
        break;
    }
    SetActorTickEnabled(true);
}

void ACelestDruidPresentation::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const auto* State = GetWorld()->GetGameState();
    const double Now = State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
    const double Age = FMath::Max(0., Now - Start.Started);
    if (Age >= Start.Duration)
    {
        SetActorTickEnabled(false);
        for (UStaticMeshComponent* Piece : Pieces) Piece->SetVisibility(false);
        for (UDynamicMeshComponent* Stream : Streams) Stream->SetVisibility(false);
        for (USkeletalMeshComponent* Mesh : AuraMeshes) Mesh->SetVisibility(false);
        if (Particles) Particles->SetVisibility(false);
        if (ImpactLight) ImpactLight->SetVisibility(false);
        return;
    }
    switch (EDruidLook(Start.Look))
    {
    case EDruidLook::ShacklesGust: case EDruidLook::ShacklesGrip: RenderShackles(Age); break;
    case EDruidLook::SkyGather: case EDruidLook::SkyImpact: RenderSky(Age); break;
    case EDruidLook::ManaGather: case EDruidLook::ManaBurst: RenderMana(Age); break;
    case EDruidLook::Rain: case EDruidLook::RainSteam: RenderRain(Age); break;
    case EDruidLook::Vacuum: case EDruidLook::PressureWave: RenderVacuum(Age); break;
    case EDruidLook::Elements: RenderElements(Age); break;
    case EDruidLook::PunishingLight: RenderPunishingLight(Age); break;
    case EDruidLook::HeavenJudgement: RenderHeavenJudgement(Age); break;
    case EDruidLook::HolyDestruction: RenderHolyDestruction(Age); break;
    case EDruidLook::FaithWings: RenderFaithWings(Age); break;
    case EDruidLook::HolyCrossGather: case EDruidLook::HolyCrossFlight: case EDruidLook::HolyCrossImpact:
        RenderHolyCross(Age); break;
    case EDruidLook::NovaGather: case EDruidLook::DivineNova: RenderDivineNova(Age); break;
    case EDruidLook::AuraSuppression: case EDruidLook::AuraSuppressionGather: RenderAuraSuppression(Age); break;
    case EDruidLook::SanctifiedBarrier: case EDruidLook::SanctifiedBarrierGather: RenderSanctifiedBarrier(Age); break;
    case EDruidLook::AuroraGather: RenderAuroraGather(Age); break;
    case EDruidLook::AuroraWave: RenderAuroraWave(Age); break;
    }
}

void ACelestDruidPresentation::SetAtlasTile(int32 Index, int32 X, int32 Y, int32 Width, int32 Height)
{
    if (Tints[Index])
        Tints[Index]->SetVectorParameterValue(TEXT("AtlasTile"),
            FLinearColor((Width - 2) / 1024.f, (Height - 2) / 1024.f, (X + 1) / 1024.f, (Y + 1) / 1024.f));
}

void ACelestDruidPresentation::RenderFaithWings(double Age)
{
    const AActor* Subject = Start.Subject.Get();
    if (!IsValid(Subject))
    {
        for (UStaticMeshComponent* Piece : Pieces) Piece->SetVisibility(false);
        return;
    }
    const FVector Forward = Subject->GetActorForwardVector().GetSafeNormal2D();
    const FVector Right = FVector::CrossProduct(Up, Forward);
    const double Angle = FMath::DegreesToRadians(67. - 59. * Ease((Age - .13) / .46));
    const double Brightness = .82 * Ease(Age / .12) * (1. - Ease((Age - .76) / .79));
    const FVector Base = Subject->GetActorLocation() - Forward * 30. + Up * 65.;
    for (int32 I = 0; I < 2; ++I)
    {
        const double Side = I ? 1. : -1.;
        const FVector Horizontal = Right * FMath::Cos(Angle) - Forward * (Side * FMath::Sin(Angle));
        Place(I, Base + Side * (Right * 8. + Horizontal * 54.24), FVector(1.13, 1.10, 1.),
              FRotationMatrix::MakeFromXY(Horizontal, -Up).Rotator(), Age, Brightness);
        if (Tints[I])
            Tints[I]->SetScalarParameterValue(TEXT("Brightness"), Brightness);
    }
}

void ACelestDruidPresentation::RenderHolyCross(double Age)
{
    const auto Card = [&](int32 I, FVector At, FVector Scale, FRotator Rot, double Brightness)
    {
        Place(I, At, Scale, Rot, Age, Brightness);
        if (Tints[I])
            Tints[I]->SetScalarParameterValue(TEXT("Brightness"), Brightness);
    };
    if (EDruidLook(Start.Look) == EDruidLook::HolyCrossImpact)
    {
        const FVector At = GetActorLocation();
        const auto* Viewer = GetWorld()->GetFirstPlayerController();
        FVector Camera = At + FVector(100., 0., 40.);
        FRotator View;
        if (Viewer)
            Viewer->GetPlayerViewPoint(Camera, View);
        const double T = Unit(Age / Start.Duration);
        const double Expand = 1. - FMath::Pow(1. - T, 3.);
        Card(0, At, FVector(.65 + 1.55 * Expand, .58 + 1.36 * Expand, 1.),
             FRotationMatrix::MakeFromZ(Camera - At).Rotator(), 2.15 * FMath::Pow(1. - T, 5.));
        const double Diameter = .52 + 2. * Expand;
        Card(1, EffectGround + Up * 3., FVector(Diameter, Diameter, 1.),
             FRotator::ZeroRotator, 1.2 * FMath::Square(1. - T));
        return;
    }
    const AActor* Subject = Start.Subject.Get();
    if (!IsValid(Subject) || Subject->IsActorBeingDestroyed())
    {
        for (UStaticMeshComponent* Piece : Pieces) Piece->SetVisibility(false);
        return;
    }
    const bool bGather = EDruidLook(Start.Look) == EDruidLook::HolyCrossGather;
    const FVector Forward = Subject->GetActorForwardVector();
    const FVector Right = FVector::CrossProduct(Up, Forward).GetSafeNormal();
    const FRotator Face = FRotationMatrix::MakeFromZX(-Forward, Right).Rotator();
    const double Charge = bGather ? Unit(Age / Start.Duration) : 1.;
    const double Width = .20 + 1.28 * Charge + (bGather ? 0. : .08 * Unit(Age / Start.Duration));
    const double Brightness = 1.45 * FMath::Pow(Charge, .7);
    const double Depth = .15 + .85 * Charge;
    const FVector Center = Subject->GetActorLocation() + (bGather ? Forward * 78. + Up * 8. : FVector::ZeroVector);
    Card(0, Center, FVector(Width, Width, Depth), Face, Brightness);
    Card(1, Center - Forward * (6. * Depth + .1), FVector(Width, Width * 1.125, 1.), Face, Brightness);
}

void ACelestDruidPresentation::RenderDivineNova(double Age)
{
    const auto Light = [&](int32 I, FVector At, FVector Scale, double Intensity)
    {
        Place(I, At, Scale, FRotator::ZeroRotator, Age, Intensity);
        if (Tints[I])
        {
            Tints[I]->SetVectorParameterValue(TEXT("EnergyColor"), FLinearColor(.79f, .43f, .085f));
            Tints[I]->SetVectorParameterValue(TEXT("HotColor"), FLinearColor(1.f, .72f, .28f) * Intensity);
        }
    };
    if (EDruidLook(Start.Look) == EDruidLook::NovaGather)
    {
        if (auto* Caster = Start.Subject.Get(); IsValid(Caster))
        {
            const double T = Ease(Age / Start.Duration);
            const FVector At = Socket(*Caster, TEXT("hand_r"), Caster->GetActorLocation());
            Light(0, At, FVector(.025 + .16 * T), T);
        }
        else
            Pieces[0]->SetVisibility(false);
        return;
    }
    const FVector Center = GetActorLocation();
    const double Contraction = Ease((Age - Start.Size + .46) / .46);
    const double T = Unit((Age - Start.Size) / .50);
    const double Radius = FMath::Lerp(25., double(Start.Height), Ease(T / .82));
    const double Diameter = Radius / 50.;
    const bool bBurst = Age >= Start.Size;
    Light(0, Center, FVector(FMath::Lerp(2., .50, Contraction)),
          bBurst ? 0. : Ease(Age / .22) * (.65 + 1.45 * Contraction));
    Light(1, Center, FVector(Diameter, Diameter, Diameter * .54),
          bBurst ? 2.50 * FMath::Pow(1. - T, 3.) : 0.);
    const double Ring = bBurst ? 1.7 * (1. - T) : 0.;
    Place(2, EffectGround + Up * 3., FVector(Diameter, Diameter, 1.),
          FRotator::ZeroRotator, Age, Ring);
    if (Tints[2])
        Tints[2]->SetScalarParameterValue(TEXT("Brightness"), Ring);
}

void ACelestDruidPresentation::RenderSanctifiedBarrier(double Age)
{
    const auto* Subject = Start.Subject.Get();
    const bool bGather = EDruidLook(Start.Look) == EDruidLook::SanctifiedBarrierGather;
    const double Growth = bGather ? Ease(Age / Start.Duration) : 1.;
    const double Gain = IsValid(Subject) && !Subject->IsHidden()
        ? Growth * (bGather ? 1. : Ease((Start.Duration - Age) / .40)) : 0.;
    if (Gain <= .001 || !Tints[0] || !Pieces[0]->GetStaticMesh())
    {
        Pieces[0]->SetVisibility(false);
        return;
    }

    const FVector Feet = Subject->GetActorLocation() - Up * (Subject->GetSimpleCollisionHalfHeight() - 3.);
    const double RadiusScale = .19 + .81 * Growth;
    Pieces[0]->SetWorldTransform(FTransform(FQuat::Identity, Feet, FVector(RadiusScale, RadiusScale, 1.)));
    Pieces[0]->SetVisibility(true);
    Tints[0]->SetScalarParameterValue(TEXT("Phase"), Age);
    Tints[0]->SetScalarParameterValue(TEXT("Gain"), Gain);
    Tints[0]->SetScalarParameterValue(TEXT("Front"), .024 + 1.056 * Growth);
}

void ACelestDruidPresentation::RenderAuraSuppression(double Age)
{
    const auto* Subject = Start.Subject.Get();
    auto* Body = IsValid(Subject) ? Subject->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
    if (!Body || !Body->GetSkeletalMeshAsset() || !Body->IsVisible() || Subject->IsHidden())
    {
        for (USkeletalMeshComponent* Mesh : AuraMeshes) Mesh->SetVisibility(false);
        return;
    }

    const bool bGather = EDruidLook(Start.Look) == EDruidLook::AuraSuppressionGather;
    // Size is a presentation flag for a fresh activation. Restored buffs show only the contour.
    const double Descend = !bGather && Start.Size > .5f ? Ease(Age / .56) : 1.;
    const double Front = bGather ? .73 : .73 - .80 * Descend;
    const double Covered = bGather ? -1. : Start.Size > .5f ? .73 + .42 * Ease(Age / .30) : 1.15;
    const double Pulse = bGather ? Ease(Age / Start.Duration) : 1. - Descend;
    const double Gain = bGather ? Pulse : Ease((Start.Duration - Age) / .48);
    SetActorTransform(Body->GetComponentTransform());

    for (int32 Index = 0; Index < 2; ++Index)
    {
        const bool bMist = Index == 1;
        const bool bVisible = Gain > .001 && (!bMist || (!bGather && Pulse > .001));
        if (!bVisible)
        {
            if (AuraMeshes.IsValidIndex(Index)) AuraMeshes[Index]->SetVisibility(false);
            continue;
        }
        if (!AuraMeshes.IsValidIndex(Index))
        {
            auto* Surface = LoadSurface(TEXT("/Game/Combat/VFX/LightmageSkills/M_AuraSuppressionPreview.M_AuraSuppressionPreview"));
            if (!Surface)
                return;
            auto* Mesh = NewObject<USkeletalMeshComponent>(this);
            Mesh->SetupAttachment(GetRootComponent());
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCastShadow(false);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->RegisterComponent();
            AuraMeshes.Add(Mesh);
            auto* Tint = UMaterialInstanceDynamic::Create(Surface, Mesh);
            Tint->SetScalarParameterValue(TEXT("Outer"), bMist ? 1.f : 0.f);
            AuraTints.Add(Tint);
        }
        auto* Mesh = AuraMeshes[Index].Get();
        auto* Tint = AuraTints[Index].Get();
        if (Mesh->GetSkeletalMeshAsset() != Body->GetSkeletalMeshAsset())
        {
            Mesh->SetSkeletalMeshAsset(Body->GetSkeletalMeshAsset());
            for (int32 Slot = 0; Slot < Mesh->GetNumMaterials(); ++Slot)
                Mesh->SetMaterial(Slot, Tint);
        }
        Mesh->SetLeaderPoseComponent(Body);
        Mesh->SetVisibility(true);
        Tint->SetScalarParameterValue(TEXT("Phase"), Age);
        Tint->SetScalarParameterValue(TEXT("Front"), Front);
        Tint->SetScalarParameterValue(TEXT("Covered"), Covered);
        Tint->SetScalarParameterValue(TEXT("Pulse"), Pulse);
        Tint->SetScalarParameterValue(TEXT("Gain"), Gain);
    }
}

void ACelestDruidPresentation::RenderAuroraGather(double Age)
{
    const FRotator Heading(0., Start.Size, 0.);
    const FVector Forward = Heading.Vector();
    const FVector Right = FVector::CrossProduct(Up, Forward);
    const double T = Unit(Age / Start.Duration);
    const double Envelope = Ease(T / .55) * Ease((1. - T) / .17);
    for (int32 I = 0; I < 3; ++I)
    {
        const double Lane = I - 1.;
        const FVector Center = EffectGround + Forward * 300. + Right * (Lane * 53.) +
            Up * (720. + 35. * Lane + 30. * FMath::Sin(T * 9. + I));
        const FVector Scale(2. + 4.2 * Ease(T), .60, .38);
        const double Brightness = Envelope * (I == 1 ? 1.70 : .80);
        Place(I, Center, Scale, Heading, Age, Brightness);
        if (Tints[I])
            Tints[I]->SetVectorParameterValue(TEXT("EnergyColor"), FLinearColor(.79f, .43f, .085f));
    }
}

void ACelestDruidPresentation::RenderAuroraWave(double Age)
{
    if (!Tints[0] || !Pieces[0]->GetStaticMesh())
        return;

    constexpr double MeshDepth = 58.;
    constexpr double MeshWidth = 400.;
    const double Length = Start.AuroraGeometry.X;
    if (Length <= 0.)
        return;
    const double BreakDistance = FMath::Clamp(Start.AuroraGeometry.Z, Length * .1, Length);
    const double BreakTime = FMath::Clamp(BreakDistance / Length, .15, .85);
    const double T = Unit(Age / Start.Duration);
    const double Collapse = Ease((T - BreakTime) / (1. - BreakTime));
    const double Travel = T < BreakTime ? BreakDistance * T / BreakTime
        : FMath::Lerp(BreakDistance, Length, (T - BreakTime) / (1. - BreakTime));
    const double Growth = Ease(Travel / BreakDistance);
    const double Depth = (.32 + .68 * Growth) * (1. + .24 * Collapse);
    const double Height = (.23 + .87 * Growth) * (1. - .87 * Collapse);
    const double Gain = 1.65 * Ease(T / .13) * (1. - Collapse);
    const FRotator Heading(0., Start.Size, 0.);
    const FVector Point = GroundAt(*GetWorld(), EffectGround + Heading.Vector() * Travel) + Up * 4.;
    const FVector Scale(FMath::Min(Depth, Travel / MeshDepth), Start.AuroraGeometry.Y / MeshWidth, Height);
    auto* Piece = Pieces[0].Get();
    Piece->SetVisibility(Gain > .003);
    if (!Piece->IsVisible())
        return;
    Piece->SetWorldTransform(FTransform(FRotator(-22. * Collapse, Start.Size, 0.), Point, Scale));
    Tints[0]->SetScalarParameterValue(TEXT("Gain"), Gain);
    Tints[0]->SetScalarParameterValue(TEXT("Phase"), Age * 2.);
    Tints[0]->SetScalarParameterValue(TEXT("Collapse"), Collapse);
}

void ACelestDruidPresentation::RenderPunishingLight(double Age)
{
    const double SinceContact = Age - Start.Size;
    const double Fall = Ease((SinceContact + .16) / .16);
    const double Visible = Unit((SinceContact + .16) / .045) * (1. - Ease(SinceContact / .19));
    Place(0, GetActorLocation() + Up * (77.5 + 280. * (1. - Fall)),
          FVector(.025, .025, 1.55), FRotator::ZeroRotator, Age, Visible);
    if (Tints[0])
        Tints[0]->SetVectorParameterValue(TEXT("Tint"), FLinearColor(3.8, 1.93, .52) * Visible);
    const double Pulse = Ease((SinceContact + .04) / .08) * (1. - Ease((SinceContact - .04) / .23));
    ImpactLight->SetIntensity(9. * Pulse);
}

void ACelestDruidPresentation::RenderHeavenJudgement(double Age)
{
    const FVector Ground = GetActorLocation();
    const double Cut = Age - Start.Size;
    const double PulseAge = Cut - 2.;
    const double Cross = Cut >= 0. ? Ease((Cut + .018) / .065) : 0.;
    const double Flash = PulseAge >= 0. ? FMath::Pow(1. - Unit(PulseAge / .45), .75) : 0.;
    const double Ring = 2. * Start.Height / 100.;
    const auto Card = [&](int32 I, const FVector& Offset, const FVector& Scale,
                          FRotator Rotation, double Strength, double Phase = 0.)
    {
        Place(I, Ground + Offset, Scale, Rotation, Phase, Strength);
        if (Tints[I])
            Tints[I]->SetScalarParameterValue(TEXT("Strength"), Strength);
    };
    if (Tints[0])
        Tints[0]->SetScalarParameterValue(TEXT("Cross"), Cross);
    Card(0, Up * 2., FVector(Ring, Ring, 1.), FRotator(0, 180, 0),
        Ease(Age / FMath::Max(.01f, Start.Size)) * (1. - Ease((PulseAge - .12) / .6)) *
        (.50 + .32 * Cross + .72 * Flash));
    const double Drop = Unit((Cut + .29) / .29);
    const double Blade = Ease(Drop / .24) * (1. - Ease(Cut / .11));
    const FVector BladeCenter = Up * (22. + 235. * (1. - FMath::Pow(Drop, 1.38)) - 23. * Ease(Cut / .11));
    for (int32 I = 0; I < 2; ++I)
    {
        const FVector Chord(.7071068, I == 0 ? .7071068 : -.7071068, 0.);
        const FVector Side(-Chord.Y, Chord.X, 0.);
        Card(1 + I, BladeCenter, FVector(Ring * .54, .90, 1.),
             FRotationMatrix::MakeFromXY(Chord, Side * -.36 - Up * .93).Rotator(), Blade, Age);
        for (int32 J = 0; J < 9; ++J)
        {
            const int32 Phase = J + I + 1;
            const double Life = Unit(Cut / (.34 + .021 * Phase));
            const FVector Offset = Chord * ((J - 4.) / 4.3 * .54 * Start.Height) +
                Side * (3. * FMath::Sin(J * 4.8)) + Up * (9. + (27. + 3. * Phase) * Life);
            const double Size = (.08 + (Phase % 4) * .022);
            const auto* Viewer = GetWorld()->GetFirstPlayerController();
            FVector Camera = Ground + Up * 300.;
            FRotator View;
            if (Viewer)
                Viewer->GetPlayerViewPoint(Camera, View);
            Card(6 + I * 9 + J, Offset, FVector(Size, Size, 1.),
                 FRotationMatrix::MakeFromZ(Camera - Ground - Offset).Rotator(),
                 Cut >= 0. ? .76 * FMath::Pow(1. - Life, 1.7) : 0.);
        }
    }
    Card(3, Up * 3., FVector(Ring, Ring, 1.), FRotator::ZeroRotator, .81 * Flash, Ease(PulseAge / .45));
    Card(4, Up * 3.7, FVector(Ring, Ring, 1.), FRotator::ZeroRotator,
         Cut >= 0. ? .72 * (1. - Ease(Cut / .36)) : 0.);
    Card(5, Up * 5., FVector(1.25, 1.25, 1.), FRotator::ZeroRotator,
         Cut >= 0. ? 1.7 * (1. - Ease(Cut / .26)) : 0.);
}

FVector ACelestDruidPresentation::HolySpearOrigin(FVector Ground, FVector Target, int32 Index)
{
    constexpr double Heights[] = {244., 215., 227.};
    constexpr double Offsets[] = {0., -58., 58.};
    const FVector Right = FVector::CrossProduct(Up, (Target - Ground).GetSafeNormal2D());
    return Ground + Up * Heights[Index] + Right * Offsets[Index];
}

void ACelestDruidPresentation::RenderHolyDestruction(double Age)
{
    const auto* Target = Start.Subject.Get();
    if (!IsValid(Target))
    {
        for (UStaticMeshComponent* Piece : Pieces) Piece->SetVisibility(false);
        return;
    }
    const FVector Ground = GetActorLocation();
    const double Cast = Start.Size;
    const double Fade = 1. - Unit((Age - Cast - .62) / .12);
    constexpr double Summons[] = {1., 0., 2.};
    for (int32 I = 0; I < 3; ++I)
    {
        const FVector From = HolySpearOrigin(Ground, Target->GetActorLocation(), I);
        const FVector Aim = ACelestArrowProjectile::ChooseAim(Start.Subject.Get(), From, I);
        const FVector Down = (Aim - From).GetSafeNormal();
        const double Show = Unit((Age - Cast * Summons[I] / 3.) / FMath::Max(.01, Cast / 4.));
        const double Flight = Unit((Age - Cast - .175 * I) / .15);
        const FVector Tip = FMath::Lerp(From + Down * (30. * Show), Aim, Flight);
        const FRotator Rotation = FRotationMatrix::MakeFromZ(Down).Rotator();
        Place(I * 2, Tip - Down * (13. * Show), FVector(.033, .033, .26) * Show,
              Rotation, Age, Show * Fade);
        Place(I * 2 + 1, Tip - Down * (43. * Show), FVector(.033, .033, .34) * Show,
              FRotationMatrix::MakeFromZ(-Down).Rotator(), Age, Show * Fade);
        for (const int32 Index : {I * 2, I * 2 + 1})
            if (Tints[Index])
                Tints[Index]->SetVectorParameterValue(TEXT("Tint"), FLinearColor(4.2, 1.75, .36) * (Show * Fade));
    }
}

void ACelestDruidPresentation::RenderSky(double Age)
{
    const FVector P = GetActorLocation();
    const FLinearColor Gold(.72, .31, .028);
    if (EDruidLook(Start.Look) == EDruidLook::SkyGather)
    {
        if (const auto* Target = Start.Subject.Get(); IsValid(Target))
        {
            const double Progress = FMath::Square(Unit(Age / Start.Duration));
            Place(0, Socket(*Target, TEXT("hand_r"), P), FVector(.07 + .25 * Progress), {}, Age, Progress * .85);
            if (Tints[0]) Tints[0]->SetVectorParameterValue(TEXT("EnergyColor"), Gold);
        }
        return;
    }
    const double Pulse = 1. - Unit(Age / .35), Remain = 1. - Unit(Age / .62);
    const double Width = Start.Size > 0. ? .45 : .32;
    Place(0, P + Up * (WindHeight * .5), FVector(Width * .36, Width * .36, WindHeight / 100.), {}, Age, 1.35 * Pulse * Pulse);
    Place(1, P + Up * (WindHeight * .5), FVector(Width * 1.45, Width * 1.45, WindHeight / 100.), {}, Age, .58 * Pulse * Pulse);
    Place(2, P + Up * 15., FVector(.38, .38, .171) * (1. + 2.4 * Remain), {}, Age, Pulse);
    for (UMaterialInstanceDynamic* Tint : Tints)
        if (Tint) Tint->SetVectorParameterValue(TEXT("EnergyColor"), Gold);
    if (!Particles) return;
    const double Radius = 22. + (Start.Size > 0. ? 215. : 157.) * (1. - Remain);
    TArray<FTransform> Batch;
    for (int32 I = 0; I < Seeds.Num(); ++I)
    {
        const bool Ring = I < 32;
        const double Angle = Ring ? 2. * PI * I / 32. : I * 2.399963;
        const double Height = Ring ? 4. : FMath::Max(4., 30. + (155. + 23. * (I % 5)) * Age - 285. * Age * Age);
        const FVector At = P + Arc(Angle) * (Ring ? Radius : 13. + (120. + 11. * (I % 7)) * Age) + Up * Height;
        Batch.Emplace(FRotator(0., FMath::RadiansToDegrees(Angle) + 90., 0.), At,
                      (Ring ? FVector(Radius * .0024, .041, .024) : FVector(.036, .036, .13)) * Remain);
    }
    if (ParticleTint)
    {
        ParticleTint->SetVectorParameterValue(TEXT("EnergyColor"), Gold);
        ParticleTint->SetVectorParameterValue(TEXT("HotColor"), FLinearColor(1.9, 1.15, .32) * Remain * Remain);
    }
    Particles->BatchUpdateInstancesTransforms(0, Batch, true, true, true);
}

void ACelestDruidPresentation::RenderMana(double Age)
{
    FVector Hips = GetActorLocation();
    if (const auto* Target = Start.Subject.Get(); IsValid(Target))
        Hips = Socket(*Target, TEXT("pelvis"), Target->GetActorLocation());
    if (EDruidLook(Start.Look) == EDruidLook::ManaGather)
    {
        const double Progress = Unit(Age / Start.Duration);
        const double Ring = Unit((Progress - .62) / .38);
        Place(0, Hips, FVector((69. + Ring * 11.) / 35.5), FRotator(0., Age * 65., 4.), Age * .65, Ring * .52);
        if (!Particles) return;
        TArray<FTransform> Batch;
        for (int32 I = 0; I < Seeds.Num(); ++I)
        {
            const FVector4& Seed = Seeds[I];
            const double Birth = .85 * Seed.X, Time = Unit((Progress - Birth) / (I < 54 ? .44 : .64));
            const double Offset = I < 54 ? FMath::Lerp(-42., 55., Seed.Z) :
                                  I < 108 ? FMath::Lerp(45., 66., Seed.Z) : FMath::Lerp(-47., -23., Seed.Z);
            const double Radius = FMath::Lerp(19., FMath::Lerp(60., 105., Seed.W), Time);
            const FVector Position = Hips + Arc(2. * PI * Seed.Y + Time) * Radius + Up * FMath::Lerp(Offset, 0., Ease(Time));
            Batch.Emplace(FQuat::Identity, Position, FVector(Progress > Birth ? (1.15 + Seed.W * 1.5) * .02 : 0.));
        }
        ParticleTint->SetScalarParameterValue(TEXT("Phase"), Progress * .42);
        ParticleTint->SetScalarParameterValue(TEXT("Visibility"), 1.);
        Particles->BatchUpdateInstancesTransforms(0, Batch, true, true, true);
        return;
    }
    for (int32 I = 0; I < 3; ++I)
    {
        const double RingAge = Age - I * .041;
        const double T = Unit(RingAge / .62);
        const double Radius = (68. + (Start.Size - 68.) * (1. - FMath::Pow(1. - T, 2.15))) * (1. - I * .14);
        const FRotator Turn(I == 1 ? -6. : 5. + I * 3., -16. + I * 13., -7. + I * 6.5);
        Place(I, Hips + Up * (I - 1) * 8., FVector(Radius / 35.5), Turn, T + I * .79,
              RingAge < 0. ? 0. : (.95 - I * .18) * FMath::Pow(1. - T, 1.53));
    }
    Place(3, Hips, FVector(1.55), {}, Age, .92 * (1. - Unit(Age / .16)));
}

void ACelestDruidPresentation::RenderRain(double Age)
{
    const FVector P = GetActorLocation();
    if (EDruidLook(Start.Look) == EDruidLook::RainSteam)
    {
        const FVector Top = IsValid(Start.Subject) ? Start.Subject->GetActorLocation() + Up * Start.Subject->GetSimpleCollisionHalfHeight() : P;
        const double T = Unit(Age / Start.Duration);
        const auto* PC = GetWorld()->GetFirstPlayerController();
        const FVector Camera = PC ? PC->GetFocalLocation() : P + FVector(0., -300., 160.);
        for (int32 I = 0; I < 3; ++I)
        {
            const FVector At = Top + Arc(I * 2.39 + Age) * (12. + T * 20.) + Up * (3. + T * 42.);
            const double Fade = .37 * Ease(T * 8.) * (1. - T);
            Place(I, At, FVector(.45 + .45 * T, .35 + .25 * T, 1.), FRotationMatrix::MakeFromZ(Camera - At).Rotator(),
                  Age, Fade);
            if (auto* Tint = Tints[I].Get())
            {
                Tint->SetVectorParameterValue(TEXT("Tint"), FLinearColor(.67f, .25f, .91f));
                Tint->SetScalarParameterValue(TEXT("Fade"), Fade);
                Tint->SetScalarParameterValue(TEXT("Opacity"), Fade);
            }
        }
        return;
    }
    if (!Particles) return;
    TArray<FTransform> Batch;
    const FVector Fall(-.08, .03, -1.);
    for (const FVector4& Seed : Seeds)
    {
        const double Z = Start.Height * (1. - FMath::Frac(Seed.Z + Age * FMath::Lerp(570., 980., Seed.W) / Start.Height));
        const FVector Position = P + Arc(2. * PI * Seed.Y) * (Start.Size * .985 * FMath::Sqrt(Seed.X)) - Fall * Z;
        Batch.Emplace(FRotationMatrix::MakeFromZ(Fall).ToQuat(), Position,
                      FVector(.009 + .008 * Seed.W, .009 + .008 * Seed.W, .24 + .30 * Seed.W));
    }
    const double Fade = Ease(Age / .18) * Ease((Start.Duration - Age) / .22);
    ParticleTint->SetVectorParameterValue(TEXT("EnergyColor"), FLinearColor(.08, .71, .62));
    ParticleTint->SetVectorParameterValue(TEXT("HotColor"), FLinearColor(.25, .91, .83) * Fade);
    Particles->BatchUpdateInstancesTransforms(0, Batch, true, true, true);
}

void ACelestDruidPresentation::RenderVacuum(double Age)
{
    const FVector P = GetActorLocation();
    const bool Burst = EDruidLook(Start.Look) == EDruidLook::PressureWave;
    const double T = Unit(Age / Start.Duration);
    auto Shell = [&](int32 I, FVector Center, FVector Scale, FRotator Rot, double Mode, double Energy, double Visibility)
    {
        Place(I, Center, Scale, Rot, Age, Visibility);
        if (!Tints[I]) return;
        Tints[I]->SetScalarParameterValue(TEXT("Burst"), Mode);
        Tints[I]->SetScalarParameterValue(TEXT("FloorZ"), P.Z);
        Tints[I]->SetScalarParameterValue(TEXT("Turn"), Age * 1.4 + T * T * 7. + I * .73);
        Tints[I]->SetScalarParameterValue(TEXT("Energy"), Energy);
    };
    if (Burst)
    {
        const double Width = FMath::Lerp(18., double(Start.Size), 1. - FMath::Pow(1. - T, 2.2));
        const double Opacity = FMath::Pow(1. - T, 1.35);
        Shell(0, P + Up * 22., FVector(Width, Width, Width * .57) / 50., {}, 1., 1., Opacity);
        Shell(1, P + Up * 20., FVector(Width, Width, Width * .59) * (.67 / 50.), {}, 1., 1., Opacity * .66);
        Shell(2, P + Up * 12., FVector(Width / 37.), {}, 2., 0., Opacity * .60);
        return;
    }
    const double Radius = 104. * FMath::Pow(.16, T);
    const double Flash = FMath::Square(Unit(1. - (Start.Duration - Age) / .28));
    const double Reveal = Ease(Age / .63);
    const FVector Center = P + Up * 111.;
    Shell(0, Center, FVector(Radius / 50.), FRotator(0., 90. * T + 145. * T * T, 19.), 0., .13 * T + .87 * Flash, Reveal);
    const auto* PC = GetWorld()->GetFirstPlayerController();
    const FVector View = PC ? PC->GetFocalLocation() : P + FVector(0., -480., 200.);
    Shell(1, Center, FVector((Radius * 1.55 + 44.) / 50.), FRotationMatrix::MakeFromZ(View - Center).Rotator(),
          2., T, Reveal * .66);
    Shell(2, P + Up * 17., FVector(Start.Size / 37.), {}, 2., 0., Reveal * .46 * (1. - .6 * Flash));
    Place(3, Center, FVector(Radius / 42.), FRotationMatrix::MakeFromZ(View - Center).Rotator(), Age, Flash * .74);
    if (Tints[3]) Tints[3]->SetVectorParameterValue(TEXT("EnergyColor"), FLinearColor(.21,.46,.85));
}

void ACelestDruidPresentation::RenderShackles(double Age)
{
    const auto* Target = Start.Subject.Get();
    if (!IsValid(Target))
    {
        for (UStaticMeshComponent* Piece : Pieces) Piece->SetVisibility(false);
        for (UDynamicMeshComponent* Stream : Streams) Stream->SetVisibility(false);
        return;
    }
    if (EDruidLook(Start.Look) == EDruidLook::ShacklesGust)
    {
        const FVector Position = Target->GetActorLocation();
        const FVector Move = (Position - LastGust).GetSafeNormal2D();
        if (!Move.IsNearlyZero()) GustDirection = Move;
        LastGust = Position;
        Place(0, GroundAt(*GetWorld(), Position, Target) + Up * 4., FVector(.95, .75, 1.),
              GustDirection.Rotation(), Age, .98 * Ease((Age + .02) / .08));
        return;
    }
    const FVector Foot = GetActorLocation();
    const double Fade = Ease(Age / .095) * Ease((Start.Duration - Age) / .23);
    Place(0, Foot + Up * 2.75, FVector(1.34, 1.10, 1.), {}, Age, Fade * .34);
    if (!StreamTints[0]) return;
    Streams[0]->SetVisibility(true);
    StreamTints[0]->SetScalarParameterValue(TEXT("Age"), Age);
    StreamTints[0]->SetScalarParameterValue(TEXT("Visibility"), Fade * .55);
    if (Age - LastStreamAge < 1. / 30.) return;
    LastStreamAge = Age;
    FVector Bounds, Extent;
    Target->GetActorBounds(false, Bounds, Extent);
    const FVector Fwd = Target->GetActorForwardVector().GetSafeNormal2D();
    const FVector Side = FVector::CrossProduct(Up, Fwd);
    const FVector Pelvis = Socket(*Target, TEXT("pelvis"), Bounds);
    const FVector Spine = Socket(*Target, TEXT("spine_04"), Pelvis);
    const FVector Center = FMath::Lerp(Pelvis, Spine, .61);
    const bool HorizontalBody = Spine.Equals(Pelvis, 1.) && FMath::Max(Extent.X, Extent.Y) > Extent.Z * 1.28;
    const bool Slime = HorizontalBody && Target->FindComponentByClass<USkeletalMeshComponent>() == nullptr;
    const FVector Normal = HorizontalBody && !Slime ? Fwd : Up;
    const FVector Across = -Side;
    const FVector Vertical = FVector::CrossProduct(Normal, Across);
    const double Extra = (1. - Ease(Age / .52)) * 42.;
    const double Width = (Slime ? FMath::Max(Extent.X, Extent.Y) * .92 :
        HorizontalBody ? FMath::Clamp(FMath::Min(Extent.X, Extent.Y), 15., 68.) : 23.) + Extra;
    const double Depth = (HorizontalBody && !Slime ? FMath::Clamp(Extent.Z * .58, 19., 65.) : Width * .82) + Extra * .35;
    const FVector Grip = Center - (Slime ? Up * Extent.Z * .23 : FVector::ZeroVector);
    const FVector Join = Grip + Across * Width;
    const FVector Bend = Foot + Across * (Width + 30.) + (Join - Foot) * .43;
    TArray<FVector> Path;
    for (int32 I = 0; I < 13; ++I)
        Path.Add(FMath::CubicInterp(Foot + Up * 4., Across * 40., Bend, Up * 25., I / 12.));
    for (int32 I = 1; I <= 12; ++I)
        Path.Add(FMath::CubicInterp(Bend, Up * 25., Join, Vertical * 34., I / 12.));
    for (int32 I = 1; I <= 38; ++I)
    {
        const double T = I / 38., Angle = 2. * PI * 1.18 * T;
        Path.Add(Grip + Across * (Width * FMath::Cos(Angle)) + Vertical * (Depth * FMath::Sin(Angle)) + Normal * (13. * T));
    }
    Tube(*Streams[0], Path, Up, 10., 4.);
}

void ACelestDruidPresentation::RenderElements(double Age)
{
    const auto* Target = Start.Subject.Get();
    if (!IsValid(Target)) return;
    const FVector Feet = Target->GetActorLocation() - Up * Target->GetSimpleCollisionHalfHeight();
    const FVector Head = Socket(*Target, TEXT("head"), Feet + Up * 151.);
    const FVector Pelvis = Socket(*Target, TEXT("spine_03"), Feet + Up * 106.);
    const FVector Fwd = Target->GetActorForwardVector().GetSafeNormal2D();
    const FVector Side = FVector::CrossProduct(Up, Fwd);
    Place(0, Feet + Up * 10., FVector(1.45, .91, 1.), FRotator(0., Fwd.Rotation().Yaw, 0.),
          Age / .47, Unit(Age / .08) * Unit((.47 - Age) / .14));
    const double Earth = Unit((Age - .45) / .21) * Unit((1.77 - Age) / .56);
    for (int32 I = 0; I < 5; ++I)
    {
        const double Angle = 2. * PI * I / 5. + Age * 2.3;
        const FVector At = Pelvis + Arc(Angle) * (24. + 15. * Earth) + Up * (-36. + 42. * Unit((Age - .45) / .66) + 12. * FMath::Sin(Angle));
        Place(I + 1, At, FVector(.3, .26, .23) * (1. + .18 * (I % 3)) * Earth,
              FRotator(31. * Angle, 52. * Angle, 23. * I), Age, Earth);
    }
    for (int32 I = 0; I < 9; ++I)
    {
        const double Orbit = (Age - .85 - .016 * (I % 3)) / .54;
        const double Angle = 2. * PI * (Unit(Orbit) + I / 9.);
        const FVector Radial = Arc(Angle), Tangent = Up.Cross(Radial);
        const FVector At = Head + Radial * (23. + 3. * (I % 3)) + Up * (8. + 6. * FMath::Sin(Angle + .7));
        const double Size = .028 + .007 * (I % 3);
        const double Opacity = Unit(Orbit * 10.) * Unit((1. - Orbit) * 25.);
        const int32 Index = 6 + I * 3;
        Place(Index, At, FVector(Size, Size, Size * 1.40), FRotationMatrix::MakeFromZ(Tangent).Rotator(), Age, Opacity);
        if (Tints[Index]) Tints[Index]->SetScalarParameterValue(TEXT("DropOpacity"), Opacity);
        for (int32 J = 1; J <= 2; ++J)
        {
            const double Burst = (Orbit - 1.) * 3., Fade = Unit(Burst * 15.) * Unit((1. - Burst) * 2.8);
            const FVector Drift = Radial * 13. + Tangent * (J == 1 ? -12. : 12.);
            Place(Index + J, At + (Drift + Up * (3. - 12. * Burst)) * Burst, FVector(Size * .43),
                  FRotationMatrix::MakeFromZ(Drift).Rotator(), Age, Fade);
            if (Tints[Index + J]) Tints[Index + J]->SetScalarParameterValue(TEXT("DropOpacity"), Fade);
        }
    }
    const double FireAge = (Age - 1.41) / .42;
    const double Fire = Unit(FireAge * 5.) * Unit((1. - FireAge) * 2.3);
    const double Flow = Age / 1.65;
    for (int32 I = 0; I < Streams.Num(); ++I)
    {
        const bool IsFire = I >= 3;
        const double Alpha = IsFire ? .63 * Fire : Flow < 1.32 ? .15 : 0.;
        Streams[I]->SetVisibility(Alpha > 0. && StreamTints[I] != nullptr);
        if (!Streams[I]->IsVisible()) continue;
        StreamTints[I]->SetScalarParameterValue(TEXT("Age"), IsFire ? FireAge : Flow);
        StreamTints[I]->SetScalarParameterValue(TEXT("Visibility"), Alpha);
        if (Age - LastStreamAge < 1. / 30.) continue;
        TArray<FVector> Path;
        if (I == 0)
        {
            for (int32 J = 0; J <= 66; ++J)
            {
                const double T = J / 66., Angle = 2. * PI * (2.45 * T + .55 * FMath::Pow(T, 5.));
                const FVector Center = FMath::Lerp(Feet + Up * 6., Head + Up * 12., T);
                Path.Add(Center + Side * (FMath::Lerp(45., 21., T) * FMath::Sin(Angle)) +
                                  Fwd * (FMath::Lerp(26., 22., T) * FMath::Cos(Angle)));
            }
            Tube(*Streams[I], Path, Side, 4.3, 2.5, 0., .65);
            continue;
        }
        const bool Left = I == 1 || I == 3;
        const FVector Hand = Socket(*Target, Left ? TEXT("hand_l") : TEXT("hand_r"), Pelvis + Side * (Left ? -38. : 38.));
        const FVector Elbow = Socket(*Target, Left ? TEXT("lowerarm_l") : TEXT("lowerarm_r"), Hand + Up * 24.);
        const FVector Fingers = Socket(*Target, Left ? TEXT("middle_03_l") : TEXT("middle_03_r"), Hand - Up * 13.);
        if (IsFire)
        {
            Path = {Elbow, FMath::Lerp(Elbow, Hand, .33), FMath::Lerp(Elbow, Hand, .67), Hand, FMath::Lerp(Hand, Fingers, .5), Fingers};
            Tube(*Streams[I], Path, Fwd, 7.6, 6.6);
        }
        else
        {
            const FVector Shoulder = Socket(*Target, Left ? TEXT("upperarm_l") : TEXT("upperarm_r"), Elbow + Up * 24.);
            const FVector Arm = (Fingers - Shoulder).GetSafeNormal();
            const FMatrix Basis = FRotationMatrix::MakeFromZX(Arm, Fwd);
            const FVector X = Basis.GetUnitAxis(EAxis::X) * 9., Y = Basis.GetUnitAxis(EAxis::Y) * 9.;
            Path.Add(Head + Up * 12. + Fwd * 22.);
            Spiral(Path, Shoulder, X, Y, Arm, Left ? PI : 0., 1.9, (Fingers - Shoulder).Length(), 38);
            Tube(*Streams[I], Path, Fwd, 3.2, 2., .65, 1.);
        }
    }
    if (Age - LastStreamAge >= 1. / 30.) LastStreamAge = Age;
}
