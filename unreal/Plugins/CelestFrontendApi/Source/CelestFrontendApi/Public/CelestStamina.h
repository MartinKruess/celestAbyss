#pragma once
#include "CoreMinimal.h"

// Normalized storage: .01 is one displayed stamina point.
struct FCelestStaminaPool
{
    double Current=1, Maximum=1, RecoveryDelay=0;
    bool Jump()
    {
        if(Current+1e-9<.05) return false;
        Current=FMath::Max(0.,Current-.05); RecoveryDelay=2; return true;
    }
    void Advance(double Seconds,bool Running,bool Airborne)
    {
        if(!FMath::IsFinite(Seconds) || Seconds<=0) return;
        if(Running) { Current=FMath::Max(0.,Current-.01*Seconds); RecoveryDelay=2; return; }
        if(Airborne) { RecoveryDelay=2; return; }
        const double RecoverySeconds=FMath::Max(0.,Seconds-RecoveryDelay);
        RecoveryDelay=FMath::Max(0.,RecoveryDelay-Seconds);
        Current=FMath::Clamp(Current+.03*Maximum*RecoverySeconds,0.,Maximum);
    }
};
