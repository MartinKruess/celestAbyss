#pragma once
#include "CoreMinimal.h"

namespace CelestRogueExecution
{
// Contact poses in the selected 60-fps gameplay copies, including their entry blend.
// #20 crosses the target at frames 71/104; #92 extends the leading dagger at 37.
inline bool HasTimedContacts(int32 Number) { return Number == 20 || Number == 92; }
inline int32 ContactCount(int32 Number) { return Number == 20 ? 2 : 1; }
inline double ContactSeconds(int32 Number, int32 Index = 0)
{
    return (Number == 20 ? (Index == 0 ? 71. : 104.) : 37.) / 60.;
}
}
