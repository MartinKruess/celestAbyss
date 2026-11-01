#pragma once
#include "CoreMinimal.h"

namespace CelestArrowFacing
{
    // Frame-rate independent ease-out, always taking the shortest yaw arc.
    inline double Step(double Current,double Target,double Seconds)
    {
        if(!FMath::IsFinite(Current)||!FMath::IsFinite(Target)||!FMath::IsFinite(Seconds)||Seconds<=0)return Current;
        const double Delta=FMath::FindDeltaAngleDegrees(Current,Target);
        if(FMath::Abs(Delta)<.1)return FRotator::NormalizeAxis(Target);
        return FRotator::NormalizeAxis(Current+Delta*(1.-FMath::Exp(-12.*Seconds)));
    }
}
