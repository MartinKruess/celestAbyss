#pragma once
#include "CoreMinimal.h"

namespace CelestLightSword
{
constexpr double RevealHeight = 1500.;
constexpr double HoverDepth = 382.;
constexpr double Emerged = .28;
constexpr double AimStart = .12;
constexpr double Launch = .50;
constexpr double Flight = .95 / 1.42;
constexpr double Contact = Launch + Flight;
constexpr double Plant = Contact + .14;
constexpr double TipAtHit = 114.;
constexpr double BuriedTip = -29.;
constexpr double MaxAimShift = 1500.;
constexpr double LegacyPlant = .52;

inline FVector HoverTip(FVector InitialImpact, FVector InitialDown)
{
    return InitialImpact + InitialDown * ((RevealHeight - HoverDepth - TipAtHit) / InitialDown.Z);
}
}
