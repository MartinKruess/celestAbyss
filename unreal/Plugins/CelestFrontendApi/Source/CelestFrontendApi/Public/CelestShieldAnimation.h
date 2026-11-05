#pragma once
#include "CoreMinimal.h"

namespace CelestShieldAnimation
{
    // Contact markers in the unmodified 60 fps source clips; visual tuning remains reviewable.
    inline double Rate(int32 Skill) { return Skill==19||Skill==55?1.3:1.; }
    // Three authored contacts, in source frames. Shares divide one skill attack.
    inline double BreakerContact(int32 Index) { return (Index==0?42.:Index==1?90.:144.)/60./Rate(19); }
    inline double BreakerShare(int32 Index) { return Index==0?.3:Index==1?.2:.5; }
    inline double ContactSeconds(int32 Skill)
    { return Skill==19?BreakerContact(0):Skill==55?(57./60.)/Rate(Skill):6./30.; }
    inline uint8 Phase(int32 Skill) { return Skill==19?5:Skill==55?6:0; }
}
