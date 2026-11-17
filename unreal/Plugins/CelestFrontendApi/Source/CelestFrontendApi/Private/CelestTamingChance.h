#pragma once

#include "Math/UnrealMathUtility.h"

namespace CelestTaming
{
    inline double Chance(double MaximumBaseChance, double HealthFraction, int32 Rank)
    {
        const double HealthScale = 1. - .5 * FMath::Clamp((HealthFraction - .1) / .9, 0., 1.);
        return FMath::Clamp(MaximumBaseChance * HealthScale * (1. + .1 * (Rank - 1)), 0., 1.);
    }
}
