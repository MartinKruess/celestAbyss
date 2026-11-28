#include "CelestCreature.h"
#include "CelestCharacter.h"
#include "CelestSpatialTargets.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

bool ACelestCreature::ApplyKnockback(FVector Origin, double Distance)
{
    if (!HasAuthority() || bDead || Health <= 0 || bBoss || Origin.ContainsNaN() || !FMath::IsFinite(Distance) ||
        Distance <= 0 || Distance > 5000)
        return false;
    const FVector Direction = (GetActorLocation() - Origin).GetSafeNormal2D();
    if (Direction.IsNearlyZero())
        return false;
    CancelKnockback();
    KnockbackStart = GetActorLocation();
    KnockbackGoal = KnockbackStart + Direction * Distance;
    KnockbackStartedAt = GetWorld()->GetTimeSeconds();
    KnockbackUntil = KnockbackStartedAt + .2;
    GetWorldTimerManager().SetTimer(KnockbackTimer, this, &ACelestCreature::ProcessKnockback, .02f, true);
    return true;
}
void ACelestCreature::CancelKnockback()
{
    KnockbackUntil = 0;
    GetWorldTimerManager().ClearTimer(KnockbackTimer);
}
void ACelestCreature::ProcessKnockback()
{
    if (!HasAuthority() || bDead || Health <= 0 || bBoss || KnockbackUntil <= 0)
    {
        CancelKnockback();
        return;
    }
    const double Fraction = FMath::Clamp((GetWorld()->GetTimeSeconds() - KnockbackStartedAt) / .2, 0., 1.);
    FVector Next = FMath::Lerp(KnockbackStart, KnockbackGoal, Fraction);
    const auto *Body = Cast<UPrimitiveComponent>(GetRootComponent());
    if (!Body)
    {
        CancelKnockback();
        return;
    }
    FCollisionQueryParams Query(SCENE_QUERY_STAT(CelestKnockbackGround), false);
    Query.AddIgnoredActor(this);
    CelestSpatialTargets::IgnoreCombatants(GetWorld(), Next + FVector(0, 0, 100), Next - FVector(0, 0, 140), FVector(1),
                                           Query);
    FHitResult Ground;
    if (!GetWorld()->LineTraceSingleByChannel(Ground, Next + FVector(0, 0, 100), Next - FVector(0, 0, 140),
                                              ECC_WorldStatic, Query) ||
        Ground.ImpactNormal.Z < .9)
    {
        CancelKnockback();
        return;
    }
    const double GroundedZ =
        Ground.ImpactPoint.Z + Body->Bounds.BoxExtent.Z - (Body->Bounds.Origin.Z - GetActorLocation().Z) + 2;
    if (FMath::Abs(GroundedZ - GetActorLocation().Z) > 45)
    {
        CancelKnockback();
        return;
    }
    Next.Z = GroundedZ;
    FHitResult Hit;
    SetActorLocation(Next, true, &Hit);
    ForceNetUpdate();
    if (Hit.bBlockingHit || Fraction >= 1)
        CancelKnockback();
}

bool ACelestCreature::ApplyPullStep(FVector Center, double Distance)
{
    if (!HasAuthority() || bDead || bBoss || IsBeingKnockedBack() || !FMath::IsFinite(Distance) || Distance <= 0 ||
        Center.ContainsNaN())
        return false;
    const auto *Body = Cast<UPrimitiveComponent>(GetRootComponent());
    if (!Body)
        return false;

    constexpr double MaximumHeight = 400.;
    constexpr double GroundClearance = 2.;
    constexpr double GroundedTolerance = 5.;
    constexpr double MaximumGroundStep = 45.;
    const FVector Start = GetActorLocation();
    const double FootZ = Body->Bounds.Origin.Z - Body->Bounds.BoxExtent.Z;
    const FVector Feet(Start.X, Start.Y, FootZ);
    const auto TraceGround = [this](const FVector& From, const FVector& To, FHitResult& Ground)
    {
        FCollisionQueryParams Query(SCENE_QUERY_STAT(CelestPullGround), false);
        Query.AddIgnoredActor(this);
        CelestSpatialTargets::IgnoreCombatants(GetWorld(), From, To, FVector(1), Query);
        return GetWorld()->LineTraceSingleByChannel(Ground, From, To, ECC_WorldStatic, Query);
    };

    FHitResult LocalGround;
    if (!TraceGround(Feet + FVector(0, 0, GroundedTolerance), Feet - FVector(0, 0, MaximumHeight + GroundedTolerance),
                     LocalGround))
        return false;
    const double Height = FootZ - LocalGround.ImpactPoint.Z;
    if (Height > MaximumHeight + UE_KINDA_SMALL_NUMBER)
        return false;

    const FVector Inward(Center.X - Start.X, Center.Y - Start.Y, 0);
    FVector Offset;
    if (Height > GroundedTolerance)
    {
        const FVector PullDirection(Inward.X, Inward.Y, GroundClearance - Height);
        Offset = PullDirection.GetClampedToMaxSize(Distance);
    }
    else
    {
        Offset = Inward.GetClampedToMaxSize(Distance);
        if (Offset.IsNearlyZero())
            return false;
        const FVector NextFeet = Feet + Offset;
        FHitResult NextGround;
        if (!TraceGround(NextFeet + FVector(0, 0, MaximumGroundStep + 1.),
                         NextFeet - FVector(0, 0, MaximumGroundStep + 1.), NextGround) ||
            NextGround.ImpactNormal.Z < .9)
            return false;
        Offset.Z = NextGround.ImpactPoint.Z + GroundClearance - FootZ;
        if (FMath::Abs(Offset.Z) > MaximumGroundStep)
            return false;
    }

    FHitResult Hit;
    SetActorLocation(Start + Offset, true, &Hit);
    ForceNetUpdate();
    return !Hit.bBlockingHit;
}
