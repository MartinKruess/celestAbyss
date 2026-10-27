#pragma once
#include "CelestCharacterStats.h"

namespace CelestCombat
{
    // Keep the approved player curve in sync with services/combatDefense.js.
    // Defense at level * divisor gives 50% reduction; this is not a flat subtraction.
    inline bool CalculatePlayerDamage(double Raw, double Defense, int32 AttackerLevel,
        ECelestDamageType Type, double& OutDamage, double& OutReduction)
    {
        OutDamage=0; OutReduction=0;
        if(!FMath::IsFinite(Raw) || Raw<0 || Raw>1e12 || !FMath::IsFinite(Defense) || Defense<0 || AttackerLevel<1
            || (Type!=ECelestDamageType::Physical && Type!=ECelestDamageType::Magical)) return false;
        const double Divisor=Type==ECelestDamageType::Physical?3.268:3.248;
        OutReduction=Defense>0?FMath::Clamp(1.-.5*AttackerLevel*Divisor/Defense,0.,1.):0.;
        OutDamage=Raw*(1.-OutReduction);
        return true;
    }
}
