#pragma once

#include "CoreMinimal.h"

namespace CelestCompanions
{
    // Centimetres/second. Combat stats never inherit the owner's travelling speed.
    inline double FollowSpeed(double CombatSpeed,double OwnerSpeed,double FormationDistance)
    {
        OwnerSpeed=FMath::Max(0.,OwnerSpeed);
        const double Error=FMath::Max(0.,FormationDistance-50.);
        const double Q=FMath::Clamp(Error/650.,0.,1.);
        const double Catchup=Q*Q*(3.-2.*Q);
        const double Cruise=OwnerSpeed>1.?OwnerSpeed:CombatSpeed;
        return FMath::Min(Cruise+FMath::Max(180.,Cruise*.35)*Catchup,OwnerSpeed+Error*2.4);
    }

    inline double FollowAcceleration(double Current,double Desired,double Seconds)
    {
        return FMath::FInterpConstantTo(Current,Desired,Seconds,Desired>Current?1500.:2200.);
    }

    inline double TravelHopSeconds(double Speed)
    {
        return FMath::Clamp(.8*FMath::Sqrt(300./FMath::Max(300.,Speed)),.42,.8);
    }

    inline double TravelHopHeight(double Phase)
    {
        return Phase>0.&&Phase<1.?30.*FMath::Sin(UE_DOUBLE_PI*Phase):0.;
    }
}
