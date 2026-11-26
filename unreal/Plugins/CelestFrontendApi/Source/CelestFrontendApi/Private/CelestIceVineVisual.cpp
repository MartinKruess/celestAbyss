#include "CelestIceVineVisual.h"

#include "CelestCharacter.h"
#include "CelestCreature.h"
#include "CelestDebuffs.h"
#include "CelestPlayerState.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "DynamicMesh/MeshNormals.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "ProfilingDebugging/CpuProfilerTrace.h"
#include "UObject/StrongObjectPtr.h"

using namespace UE::Geometry;

namespace
{
constexpr int32 RingCount = 48;
constexpr int32 SideCount = 10;
constexpr double Reach = 300;
constexpr double Rise = .46;
constexpr double Release = .18;
constexpr double StemRadius = 4.2;
constexpr double Turn = 2.15 * UE_DOUBLE_PI;
constexpr TCHAR MaterialPath[] = TEXT("/Game/Combat/VFX/IceVines/M_IceVines_FrostedCrystal.M_IceVines_FrostedCrystal");

UMaterialInterface* IceMaterial()
{
    static TStrongObjectPtr<UMaterialInterface> Material;
    if (!Material.IsValid())
        Material.Reset(LoadObject<UMaterialInterface>(nullptr, MaterialPath, nullptr, LOAD_NoWarn));
    return Material.Get();
}

struct FZone
{
    const TCHAR* Start;
    const TCHAR* End;
    double Radius, Length;
    double Forward, Right;
    double StartFraction = .24;
};

constexpr FZone Humanoid[] = {
    {TEXT("foot_l"), TEXT("calf_l"), 7.8, 24, 0, -1}, {TEXT("foot_r"), TEXT("calf_r"), 7.8, 24, 0, 1},
    {TEXT("hand_l"), TEXT("lowerarm_l"), 6.2, 19, 0, -1}, {TEXT("hand_r"), TEXT("lowerarm_r"), 6.2, 19, 0, 1},
    {TEXT("pelvis"), TEXT("spine_04"), 19.3, 35, 1, 0},
};
constexpr FZone Golem[] = {
    {TEXT("foot_l"), TEXT("calf_l"), 12, 34, 1, 0}, {TEXT("foot_r"), TEXT("calf_r"), 12, 34, -1, 0},
    {TEXT("hand_l"), TEXT("lowerarm_l"), 11, 23, 1, 0}, {TEXT("hand_r"), TEXT("lowerarm_r"), 11, 23, -1, 0},
    {TEXT("spine_01"), TEXT("spine_05"), 28, 32, 0, 1, .35},
};
constexpr FZone Wolf[] = {
    {TEXT("leg_front_left_ankle"), TEXT("leg_front_left_bot0"), 4.5, 15, 1, 0},
    {TEXT("leg_front_right_ankle"), TEXT("leg_front_right_bot0"), 4.5, 15, -1, 0},
    {TEXT("leg_hind_left_ankle"), TEXT("leg_hind_left_bot0"), 5, 15, 1, 0},
    {TEXT("leg_hind_right_ankle"), TEXT("leg_hind_right_bot0"), 5, 15, -1, 0},
    {TEXT("tail2"), TEXT("tail0"), 4, 17, 0, -1},
};

struct FThorn { double Position, Height, Root; };
constexpr FThorn Thorns[] = {{19,8,7}, {42,10,9}, {69,8,8}, {97,7,7}, {127,6,6},
                             {156,7,7}, {187,5,6}, {217,6,6}, {247,4,5}, {273,4,5}};

FVector Across(const FVector& Direction, const FVector& Axis)
{
    const FVector Projected = FVector::VectorPlaneProject(Direction, Axis).GetSafeNormal();
    if (!Projected.IsNearlyZero())
        return Projected;
    FVector First, Second;
    Axis.FindBestAxisVectors(First, Second);
    return First;
}

// Allocate the mesh and its overlay topology once. Growth and pose tracking only move vertices.
FDynamicMesh3 MakeVineMesh()
{
    FDynamicMesh3 Mesh;
    Mesh.EnableAttributes();
    Mesh.Attributes()->SetNumUVLayers(2);
    auto* RingUV = Mesh.Attributes()->GetUVLayer(0);
    auto* SurfaceUV = Mesh.Attributes()->GetUVLayer(1);
    for (int32 Index = 0; Index <= RingCount * SideCount; ++Index)
    {
        const double Angle = 2 * UE_DOUBLE_PI * (Index % SideCount) / SideCount;
        const FVector2f UV = Index == RingCount * SideCount ? FVector2f(.5f, .5f) :
            FVector2f(.5 + .5 * FMath::Cos(Angle), .5 + .5 * FMath::Sin(Angle));
        Mesh.AppendVertex(FVector::ZeroVector);
        RingUV->AppendElement(UV);
        SurfaceUV->AppendElement(FVector2f::ZeroVector);
    }
    const auto Triangle = [&](int32 A, int32 B, int32 C)
    {
        const FIndex3i Indices(A, B, C);
        const int32 ID = Mesh.AppendTriangle(Indices);
        RingUV->SetTriangle(ID, Indices);
        SurfaceUV->SetTriangle(ID, Indices);
    };
    for (int32 Side = 1; Side < SideCount - 1; ++Side)
        Triangle(0, Side, Side + 1);
    for (int32 Ring = 0; Ring < RingCount; ++Ring)
    {
        for (int32 Side = 0; Side < SideCount; ++Side)
        {
            const int32 A = Ring * SideCount + Side;
            const int32 B = Ring * SideCount + (Side + 1) % SideCount;
            if (Ring == RingCount - 1)
                Triangle(A, RingCount * SideCount, B);
            else
            {
                Triangle(A, A + SideCount, B);
                Triangle(B, A + SideCount, B + SideCount);
            }
        }
    }
    FMeshNormals::InitializeOverlayToPerVertexNormals(Mesh.Attributes()->PrimaryNormals(), false);
    return Mesh;
}
}

UCelestIceVineVisual::UCelestIceVineVisual()
{
    PrimaryComponentTick.bCanEverTick = true;
    PrimaryComponentTick.TickGroup = TG_PostUpdateWork;
}

void UCelestIceVineVisual::Preload(const AActor* Viewer)
{
    if (Viewer->GetNetMode() != NM_DedicatedServer)
        IceMaterial();
}

void UCelestIceVineVisual::Sync(AActor* Target, const TArray<FCelestCreatureDebuff>& Debuffs, bool bDead)
{
    if (!IsValid(Target) || !Target->HasActorBegunPlay() || Target->GetNetMode() == NM_DedicatedServer)
        return;

    const double Now = CelestDebuffs::Now(Target);
    double End = 0;
    bool bThorned = false;
    if (!bDead)
        for (const FCelestCreatureDebuff& Effect : Debuffs)
            if (Effect.Number == 30 && Effect.Kind == TEXT("root") && Effect.Until > Now)
            {
                End = FMath::Max(End, Effect.Until);
                bThorned |= Effect.bThornedIceVines;
            }

    if (auto* Existing = Target->FindComponentByClass<UCelestIceVineVisual>())
    {
        if (bDead)
            Existing->DestroyComponent();
        else
        {
            Existing->Until = End;
            if (End > 0)
            {
                Existing->ReleaseAt = 0;
                if (Existing->bThorned != bThorned)
                {
                    Existing->bThorned = bThorned;
                    for (FBinding& Vine : Existing->Vines)
                        Vine.LastGrowth = -1;
                    Existing->SetComponentTickIntervalAndCooldown(0);
                }
            }
        }
    }
    else if (End > 0)
    {
        auto* Visual = NewObject<UCelestIceVineVisual>(Target);
        Visual->Started = Target->GetWorld()->GetTimeSeconds();
        Visual->Until = End;
        Visual->bThorned = bThorned;
        if (Visual->Start())
            Visual->RegisterComponent();
        else
            Visual->DestroyComponent();
    }
}

void UCelestIceVineVisual::ResolveFrame(const FBinding& Vine, FVector& Base, FVector& Axis) const
{
    Base = GetOwner()->GetActorTransform().TransformPosition(Vine.LocalBase);
    Axis = FVector::UpVector;
    const auto* Skeletal = Body.Get();
    if (Skeletal && !Vine.StartBone.IsNone())
    {
        const FVector Start = Skeletal->GetSocketLocation(Vine.StartBone);
        const FVector Span = Skeletal->GetSocketLocation(Vine.EndBone) - Start;
        Base = Start + Span * Vine.StartFraction;
        Axis = Span.GetSafeNormal(UE_DOUBLE_SMALL_NUMBER, FVector::UpVector);
    }
}

bool UCelestIceVineVisual::Start()
{
    auto* Ice = IceMaterial();
    AActor* Target = GetOwner();
    if (!Ice || !Target->GetRootComponent())
        return false;
    const auto* Character = Cast<ACharacter>(Target);
    Body = Character ? Character->GetMesh() : Target->FindComponentByClass<USkeletalMeshComponent>();
    FRandomStream Random(GetTypeHash(Target->GetFName()) ^ GetTypeHash(Started));
    TArray<FBinding, TInlineAllocator<5>> Candidates;
    if (const auto* Skeletal = Body.Get(); Skeletal && Skeletal->GetSkeletalMeshAsset())
    {
        const FName MeshName = Skeletal->GetSkeletalMeshAsset()->GetFName();
        const bool bWolf = Skeletal->DoesSocketExist(TEXT("leg_front_left_ankle"));
        const TConstArrayView<FZone> Profile = bWolf ? MakeArrayView(Wolf) :
            MeshName == TEXT("SKM_StoneGolem") ? MakeArrayView(Golem) : MakeArrayView(Humanoid);
        double Scale = Skeletal->GetComponentScale().GetAbsMax();
        if (bWolf)
        {
            const FVector Extent = Skeletal->GetSkeletalMeshAsset()->GetBounds().BoxExtent;
            Scale *= FMath::Max(Extent.X, Extent.Y) / 61;
        }
        for (const FZone& Zone : Profile)
        {
            const FName StartBone(Zone.Start), EndBone(Zone.End);
            if (!Skeletal->DoesSocketExist(StartBone) || !Skeletal->DoesSocketExist(EndBone))
                continue;
            FBinding& Vine = Candidates.AddDefaulted_GetRef();
            Vine.StartBone = StartBone;
            Vine.EndBone = EndBone;
            Vine.Radius = Zone.Radius * Scale;
            Vine.Length = Zone.Length * Scale;
            Vine.StartFraction = Zone.StartFraction;
            Vine.Outward = (Target->GetActorForwardVector() * Zone.Forward +
                            Target->GetActorRightVector() * Zone.Right).GetSafeNormal2D();
        }
    }
    if (Candidates.IsEmpty())
    {
        FVector Origin, Extent;
        Target->GetActorBounds(true, Origin, Extent);
        const double Radius = FMath::Max(8., FMath::Max(Extent.X, Extent.Y));
        for (int32 I = 0; I < 3; ++I)
        {
            FBinding& Vine = Candidates.AddDefaulted_GetRef();
            Vine.Radius = Radius;
            Vine.Length = FMath::Clamp(Extent.Z * .24, 13., 27.);
            Vine.LocalBase = Target->GetActorTransform().InverseTransformPosition(
                FVector(Origin.X, Origin.Y, Origin.Z - Extent.Z * (.72 - .22 * I)));
            Vine.Outward = FRotator(0, Target->GetActorRotation().Yaw + I * 120, 0).Vector();
        }
    }

    FCollisionQueryParams Query(SCENE_QUERY_STAT(CelestIceVineGround), true, Target);
    for (int32 Index = Candidates.Num() - 1; Index > 0; --Index)
        Candidates.Swap(Index, Random.RandRange(0, Index));
    for (FBinding& Candidate : Candidates)
    {
        FVector Base, Axis;
        ResolveFrame(Candidate, Base, Axis);
        const FVector Edge = Base + Candidate.Outward * (Candidate.Radius + 44);
        const FVector Side = FVector::CrossProduct(FVector::UpVector, Candidate.Outward);
        for (double Shift : {0., -30., 30., -60., 60.})
        {
            const FVector Point = Edge + Side * Shift;
            FHitResult Hit;
            if (!GetWorld()->LineTraceSingleByChannel(Hit, Point + FVector(0, 0, 18), Point - FVector(0, 0, Reach),
                                                     ECC_Visibility, Query) || Hit.bStartPenetrating || Hit.ImpactNormal.Z < .72)
                continue;
            const double Radius = Candidate.Radius + StemRadius + 1.5;
            const double Approach = FVector::Dist(Hit.ImpactPoint, Base + Across(Candidate.Outward, Axis) * Radius);
            const double Available = FMath::Max(0., Reach - Approach - 15);
            const double SupportedAngle = FMath::Sqrt(FMath::Max(0., FMath::Square(Available) - FMath::Square(Candidate.Length))) / Radius;
            // Rigs use the same coil as the gallery. Large unmapped bodies can use a shorter wrap.
            Candidate.Angle = Candidate.StartBone.IsNone() ? FMath::Min(Turn, SupportedAngle) : Turn;
            if (Candidate.Angle > SupportedAngle || Candidate.Angle < UE_DOUBLE_PI * .65 ||
                Vines.ContainsByPredicate([&](const FBinding& V) { return FVector::DistSquared(V.Anchor, Hit.ImpactPoint) < 33 * 33; }))
                continue;
            Candidate.Anchor = Hit.ImpactPoint;
            Candidate.Mesh = NewObject<UDynamicMeshComponent>(Target);
            auto* Mesh = Candidate.Mesh;
            Mesh->SetupAttachment(Target->GetRootComponent());
            Mesh->SetAbsolute(true, true, true);
            Mesh->SetWorldLocation(Candidate.Anchor);
            Mesh->SetMobility(EComponentMobility::Movable);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetGenerateOverlapEvents(false);
            Mesh->SetCastShadow(false);
            Mesh->SetVisibility(false);
            Mesh->SetMaterial(0, Ice);
            static const FDynamicMesh3 Template = MakeVineMesh();
            Mesh->SetMesh(FDynamicMesh3(Template));
            Mesh->RegisterComponent();
            Vines.Add(Candidate);
            break;
        }
        if (Vines.Num() == 3)
            break;
    }
    return !Vines.IsEmpty();
}

void UCelestIceVineVisual::Deform(FBinding& Vine, double Growth)
{
    Vine.Mesh->SetVisibility(Growth > .002);
    if (Growth <= .002)
        return;

    FVector Base, Axis;
    ResolveFrame(Vine, Base, Axis);
    if (Vine.LastGrowth == Growth && Base.Equals(Vine.LastBase, .35) && Axis.Equals(Vine.LastAxis, .012))
        return;
    Vine.LastBase = Base;
    Vine.LastAxis = Axis;
    Vine.LastGrowth = Growth;
    TRACE_CPUPROFILER_EVENT_SCOPE(CelestIceVineDeform);

    const FVector Out = Across(Vine.Outward, Axis);
    const FVector Around = FVector::CrossProduct(Axis, Out);
    const double Radius = Vine.Radius + StemRadius + 1.5;
    const FVector Entry = Base + Out * Radius - Vine.Anchor;
    const FVector Root(0, 0, 5);
    const double Span = FVector::Dist(Root, Entry);
    const FVector StartControl = Root + FVector::UpVector * FMath::Clamp(Span * .38, 12., 61.);
    const FVector CoilTangent = (Around * (Radius * Vine.Angle) + Axis * Vine.Length).GetSafeNormal();
    const FVector EndControl = Entry - CoilTangent * FMath::Clamp(Span * .22, 9., Radius * 1.65);

    constexpr int32 BendSamples = 14;
    constexpr int32 CoilSamples = 26;
    TArray<FVector, TInlineAllocator<2 + BendSamples + CoilSamples>> Path;
    TArray<double, TInlineAllocator<2 + BendSamples + CoilSamples>> Lengths;
    const auto AddPoint = [&](const FVector& P)
    {
        Lengths.Add(Path.IsEmpty() ? 0. : Lengths.Last() + FVector::Dist(Path.Last(), P));
        Path.Add(P);
    };
    AddPoint(FVector::ZeroVector);
    AddPoint(Root);
    for (int32 I = 1; I <= BendSamples; ++I)
    {
        const double T = double(I) / BendSamples, S = 1 - T;
        AddPoint(Root * (S * S * S) + StartControl * (3 * S * S * T) + EndControl * (3 * S * T * T) + Entry * (T * T * T));
    }
    const double CoilStart = Lengths.Last();
    for (int32 I = 1; I <= CoilSamples; ++I)
    {
        const double T = double(I) / CoilSamples;
        AddPoint(Base - Vine.Anchor + Axis * (Vine.Length * T) +
                 (Out * FMath::Cos(Vine.Angle * T) + Around * FMath::Sin(Vine.Angle * T)) * Radius);
    }

    const double Visible = FMath::Min(Reach, Lengths.Last()) * Growth;
    FVector Centers[RingCount + 1];
    int32 Segment = 1;
    for (int32 Ring = 0; Ring <= RingCount; ++Ring)
    {
        const double Distance = Visible * Ring / RingCount;
        while (Segment < Lengths.Num() - 1 && Lengths[Segment] < Distance)
            ++Segment;
        const double Alpha = (Distance - Lengths[Segment - 1]) / (Lengths[Segment] - Lengths[Segment - 1]);
        Centers[Ring] = FMath::Lerp(Path[Segment - 1], Path[Segment], Alpha);
    }

    auto& Mesh = *Vine.Mesh->GetMesh();
    auto* SurfaceUV = Mesh.Attributes()->GetUVLayer(1);
    FVector Normal = Vine.Outward;
    for (int32 Ring = 0; Ring < RingCount; ++Ring)
    {
        const FVector Tangent = (Centers[Ring + 1] - Centers[FMath::Max(0, Ring - 1)]).GetSafeNormal();
        Normal = Across(Normal, Tangent);
        const FVector Binormal = FVector::CrossProduct(Tangent, Normal);
        const double Distance = Visible * Ring / RingCount;
        const double Tip = FMath::Min(1., (Visible - Distance) / 12);
        const double Width = StemRadius * (.68 + .32 * Tip) * (.89 + .11 * FMath::Cos(Distance * .18));
        double Height = 0, Sweep = 0;
        const FVector Radial = Centers[Ring] + Vine.Anchor - Base;
        FVector ThornOut = Distance >= CoilStart ? Across(Radial, Axis) : Vine.Outward;
        for (int32 I = 0; bThorned && I < UE_ARRAY_COUNT(Thorns); ++I)
        {
            const FThorn& Thorn = Thorns[I];
            if (FMath::Abs(Distance - Thorn.Position) >= Thorn.Root)
                continue;
            const double Shape = .5 + .5 * FMath::Cos(UE_DOUBLE_PI * (Distance - Thorn.Position) / Thorn.Root);
            Height = Thorn.Height * Shape * Tip;
            Sweep = Height * (.30 + .18 * Shape);
            if (Distance < CoilStart)
                ThornOut += FVector::CrossProduct(Tangent, ThornOut) * (I % 2 ? .8 : -.8);
            break;
        }
        ThornOut = Across(ThornOut, Tangent);
        for (int32 Side = 0; Side < SideCount; ++Side)
        {
            const double Angle = 2 * UE_DOUBLE_PI * Side / SideCount + Distance * .064;
            const FVector Lateral = Normal * FMath::Cos(Angle);
            const FVector Vertical = Binormal * FMath::Sin(Angle);
            const double Crest = FMath::Square(FMath::Square(FMath::Max(0., FVector::DotProduct(Lateral + Vertical, ThornOut))));
            const int32 ID = Ring * SideCount + Side;
            Mesh.SetVertex(ID, Centers[Ring] + Width * (Lateral + .68 * Vertical) + Crest * (ThornOut * Height + Tangent * Sweep));
            const double Frost = .45 * (1 - Tip) + .55 * FMath::Min(1., Height * Crest / 8);
            SurfaceUV->SetElement(ID, FVector2f(Distance / 82, Frost));
        }
    }
    Mesh.SetVertex(RingCount * SideCount, Centers[RingCount]);
    SurfaceUV->SetElement(RingCount * SideCount, FVector2f(Visible / 82, 1));
    FMeshNormals::QuickRecomputeOverlayNormals(Mesh, false, true, false, false);
    Vine.Mesh->FastNotifyPositionsUpdated(true, false, true);
}

void UCelestIceVineVisual::TickComponent(float Delta, ELevelTick Type, FActorComponentTickFunction* Tick)
{
    Super::TickComponent(Delta, Type, Tick);
    const auto* Creature = Cast<ACelestCreature>(GetOwner());
    const auto* Pawn = Cast<ACelestCharacter>(GetOwner());
    const auto* Player = Pawn ? Pawn->GetPlayerState<ACelestPlayerState>() : nullptr;
    if ((Creature && Creature->bDead) || (Pawn && (!Player || Player->bDead)))
    {
        DestroyComponent();
        return;
    }
    const double Now = GetWorld()->GetTimeSeconds();
    if (ReleaseAt == 0 && CelestDebuffs::Now(GetOwner()) >= Until)
    {
        ReleaseAt = Now;
        SetComponentTickIntervalAndCooldown(0);
    }
    if (ReleaseAt && Now >= ReleaseAt + Release)
    {
        DestroyComponent();
        return;
    }
    const double Remaining = ReleaseAt ? 1 - (Now - ReleaseAt) / Release : 1;
    for (int32 I = 0; I < Vines.Num(); ++I)
    {
        const double Growth = FMath::Clamp((Now - Started - I * .04) / Rise, 0., 1.);
        Deform(Vines[I], Growth * Remaining);
    }
    if (!ReleaseAt && Now - Started >= Rise + .08 && GetComponentTickInterval() == 0)
        SetComponentTickInterval(.05f);
}

void UCelestIceVineVisual::EndPlay(const EEndPlayReason::Type Reason)
{
    if (Reason == EEndPlayReason::Destroyed && GetOwner() && !GetOwner()->IsActorBeingDestroyed())
        for (const FBinding& Vine : Vines)
            if (IsValid(Vine.Mesh))
                Vine.Mesh->DestroyComponent();
    Vines.Reset();
    Super::EndPlay(Reason);
}
