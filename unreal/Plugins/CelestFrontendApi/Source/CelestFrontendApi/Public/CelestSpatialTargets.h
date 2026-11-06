#pragma once
#include "CoreMinimal.h"
class ACelestCreature;
class UWorld;
struct FCollisionQueryParams;
namespace CelestSpatialTargets
{
    // Broad phase only. Callers retain exact shape, surface, visibility and hit-limit rules.
    CELESTFRONTENDAPI_API TArray<ACelestCreature*> Gather(UWorld* World,FVector Center,double Radius,double HalfHeight=-1);
    // Ignore only combatants whose collision overlaps this trace/sweep's bounding box.
    void IgnoreCombatants(UWorld* World, FVector From, FVector To, FVector Padding,
                          FCollisionQueryParams& Query, bool IncludePlayers=true);
}
