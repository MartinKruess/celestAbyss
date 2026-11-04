#pragma once
#include "CoreMinimal.h"

namespace CelestShieldAnimation
{
    // Contact markers in the unmodified 60 fps source clips; visual tuning remains reviewable.
    inline double Rate(int32 Skill) { return Skill==19?1.3:1.; }
    inline double ContactSeconds(int32 Skill)
    { return Skill==19?(144./60.)/Rate(Skill):Skill==55?57./60.:6./30.; }
    inline uint8 Phase(int32 Skill) { return Skill==19?5:Skill==55?6:0; }
}
