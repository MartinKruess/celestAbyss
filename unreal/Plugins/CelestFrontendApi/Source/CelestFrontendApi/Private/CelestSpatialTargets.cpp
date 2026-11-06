#include "CelestSpatialTargets.h"
#include "CelestCreature.h"
#include "CelestCharacter.h"
#include "Engine/World.h"
#include "Engine/OverlapResult.h"

void CelestSpatialTargets::IgnoreCombatants(UWorld *World, FVector From, FVector To, FVector Padding,
                                            FCollisionQueryParams &Query, bool IncludePlayers)
{
    if (!World || From.ContainsNaN() || To.ContainsNaN() || Padding.ContainsNaN())
        return;
    const FVector Extent = ((To - From).GetAbs() * .5 + Padding.GetAbs()).ComponentMax(FVector(1));
    TArray<FOverlapResult> Hits;
    World->OverlapMultiByObjectType(Hits, (From + To) * .5, FQuat::Identity, FCollisionObjectQueryParams::AllObjects,
                                    FCollisionShape::MakeBox(Extent),
                                    FCollisionQueryParams(SCENE_QUERY_STAT(CelestCombatOccluders), false));
    for (const auto &Hit : Hits)
        if (auto *Actor = Hit.GetActor();
            IsValid(Actor) && (Actor->IsA<ACelestCreature>() || (IncludePlayers && Actor->IsA<ACelestCharacter>())))
            Query.AddIgnoredActor(Actor);
}

TArray<ACelestCreature *> CelestSpatialTargets::Gather(UWorld *World, FVector Center, double Radius, double HalfHeight)
{
    TArray<ACelestCreature *> Result;
    if (!World || Center.ContainsNaN() || !FMath::IsFinite(Radius) || Radius <= 0)
        return Result;
    if (HalfHeight < 0)
        HalfHeight = Radius;
    if (!FMath::IsFinite(HalfHeight) || HalfHeight <= 0)
        return Result;
    TArray<FOverlapResult> Overlaps;
    World->OverlapMultiByObjectType(Overlaps, Center, FQuat::Identity, FCollisionObjectQueryParams::AllObjects,
                                    FCollisionShape::MakeBox(FVector(Radius, Radius, HalfHeight)),
                                    FCollisionQueryParams(SCENE_QUERY_STAT(CelestSpatialTargets), false));
    TSet<ACelestCreature *> Seen;
    for (const auto &Overlap : Overlaps)
        if (auto *Creature = Cast<ACelestCreature>(Overlap.GetActor()); IsValid(Creature) && !Seen.Contains(Creature))
        {
            Seen.Add(Creature);
            Result.Add(Creature);
        }
    // Physics overlap ordering is unspecified. Keep deterministic tie/random input ordering.
    Result.Sort([](const auto &A, const auto &B) { return A.GetUniqueID() < B.GetUniqueID(); });
    return Result;
}
