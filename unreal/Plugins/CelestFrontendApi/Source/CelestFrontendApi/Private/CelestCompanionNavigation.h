#pragma once

#include "CoreMinimal.h"

class UWorld;
struct FCollisionQueryParams;

namespace CelestCompanions
{
    bool PlaceOnGround(UWorld& World,FVector& Point,double GroundOffset,const FCollisionQueryParams& Query);
    bool WalkStep(UWorld& World,const FVector& From,FVector& To,double GroundOffset,const FCollisionQueryParams& Query);

    bool FindWalkingPath(UWorld& World,const FVector& Start,const FVector& Goal,double GroundOffset,
        const FCollisionQueryParams& Query,TFunctionRef<bool(const FVector&)> CanStop,TArray<FVector>& Route);
}
