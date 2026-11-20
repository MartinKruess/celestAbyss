#include "CelestWeaponTransitionZone.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "Components/BoxComponent.h"
#include "Components/ArrowComponent.h"
#include "EngineUtils.h"

ACelestWeaponTransitionZone::ACelestWeaponTransitionZone()
{
    PrimaryActorTick.bCanEverTick = true;
    TransitionArea = CreateDefaultSubobject<UBoxComponent>(TEXT("TransitionArea"));
    SetRootComponent(TransitionArea);
    TransitionArea->InitBoxExtent(FVector(100, 250, 180));
    TransitionArea->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    TransitionArea->SetCanEverAffectNavigation(false);
    TransitionArea->ShapeColor = FColor::Orange;
    CombatDirection = CreateDefaultSubobject<UArrowComponent>(TEXT("CombatDirection"));
    CombatDirection->SetupAttachment(TransitionArea);
    CombatDirection->ArrowColor = FColor::Red;
    CombatDirection->ArrowLength = 130;
}

TOptional<bool> ACelestWeaponTransitionZone::Crossing(const FVector& A, const FVector& B, const FVector& E)
{
    if (A.ContainsNaN() || B.ContainsNaN() || E.ContainsNaN() || E.GetMin() <= 0) return {};
    const FVector D = B - A;
    TOptional<bool> Result;
    double Last = -1;
    // Process side faces first so an exact corner takes the unambiguous X face.
    for (int32 Axis : {1, 0}) for (double Sign : {-1., 1.})
    {
        if (FMath::Abs(D[Axis]) < 1.e-8) continue;
        const double Plane = Sign * E[Axis];
        // Include arrival and departure at the plane. Repeated requests are
        // idempotent, but turning back exactly on the plane must still work.
        if (!((A[Axis] <= Plane && B[Axis] >= Plane) || (A[Axis] >= Plane && B[Axis] <= Plane))) continue;
        const double T = (Plane - A[Axis]) / D[Axis];
        const FVector P = A + T * D;
        if (FMath::Abs(P[1 - Axis]) > E[1 - Axis] + 1.e-5 || FMath::Abs(P.Z) > E.Z) continue;
        if (T + 1.e-8 < Last) continue;
        // Side entry uses its safe/combat half, never the camera or a turn inside.
        if (Axis == 1 && FMath::Abs(P.X) < 1.e-5) continue;
        Result = Axis == 0 ? D.X > 0 : P.X > 0;
        Last = T;
    }
    return Result;
}

void ACelestWeaponTransitionZone::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if (!HasAuthority()) return;
    const FTransform Transform = TransitionArea->GetComponentTransform();
    const FVector Extent = TransitionArea->GetUnscaledBoxExtent();
    for (TActorIterator<ACelestCharacter> It(GetWorld()); It; ++It)
    {
        auto* C = *It;
        const auto* S = C->GetPlayerState<ACelestPlayerState>();
        if (!S || !S->bCharacterLoaded) continue;
        const FVector Position = C->GetActorLocation();
        if (const auto* Previous = PreviousPositions.Find(C))
            if (const auto Wanted = Crossing(Transform.InverseTransformPosition(*Previous),
                Transform.InverseTransformPosition(Position), Extent); Wanted.IsSet())
                C->SetFieldWeaponsDrawn(Wanted.GetValue());
        PreviousPositions.Add(C, Position);
    }
    for (auto It = PreviousPositions.CreateIterator(); It; ++It) if (!It.Key().IsValid()) It.RemoveCurrent();
}
