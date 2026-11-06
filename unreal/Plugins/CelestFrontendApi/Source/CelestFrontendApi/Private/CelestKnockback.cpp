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
    const FVector Start = GetActorLocation(), Direction = (Center - Start).GetSafeNormal2D();
    FVector Next = Start + Direction * FMath::Min(Distance, FVector::Dist2D(Center, Start));
    const auto *Body = Cast<UPrimitiveComponent>(GetRootComponent());
    if (!Body)
        return false;
    FCollisionQueryParams Query(SCENE_QUERY_STAT(CelestPullGround), false);
    Query.AddIgnoredActor(this);
    CelestSpatialTargets::IgnoreCombatants(GetWorld(), Next + FVector(0, 0, 100), Next - FVector(0, 0, 140), FVector(1),
                                           Query);
    FHitResult Ground;
    if (!GetWorld()->LineTraceSingleByChannel(Ground, Next + FVector(0, 0, 100), Next - FVector(0, 0, 140),
                                              ECC_WorldStatic, Query) ||
        Ground.ImpactNormal.Z < .9)
        return false;
    const double Z = Ground.ImpactPoint.Z + Body->Bounds.BoxExtent.Z - (Body->Bounds.Origin.Z - Start.Z) + 2;
    if (FMath::Abs(Z - Start.Z) > 45)
        return false;
    Next.Z = Z;
    FHitResult Hit;
    SetActorLocation(Next, true, &Hit);
    ForceNetUpdate();
    return !Hit.bBlockingHit;
}
