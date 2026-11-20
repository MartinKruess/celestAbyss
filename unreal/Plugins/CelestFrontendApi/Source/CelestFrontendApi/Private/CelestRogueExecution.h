#pragma once
#include "CoreMinimal.h"

namespace CelestRogueExecution
{
// Contact poses in the selected 60-fps gameplay copies, including their entry blend.
// #20 crosses the target at frames 71/104; #92 extends the leading dagger at 37.
inline bool HasTimedContacts(int32 Number) { return Number == 20 || Number == 92; }
inline int32 ContactCount(int32 Number) { return Number == 20 ? 2 : 1; }
inline double SourceContactSeconds(int32 Number, int32 Index = 0)
{
    return (Number == 20 ? (Index == 0 ? 71. : 104.) : 37.) / 60.;
}
// Only the authored entry/preparation is fitted to cast time. Execution and
// recovery retain their selected source speed; zero cast skips this entry.
inline double PreparationSeconds(int32 Number) { return HasTimedContacts(Number) ? 18. / 60. : 0.; }
inline double ContactSeconds(int32 Number, int32 Index = 0, double CastSeconds = 0.)
{
    return FMath::Max(0., CastSeconds) + SourceContactSeconds(Number, Index) - PreparationSeconds(Number);
}
}
