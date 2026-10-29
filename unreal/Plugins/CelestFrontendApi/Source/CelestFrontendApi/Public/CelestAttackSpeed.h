#pragma once
#include "CoreMinimal.h"

// Same raw-rating curve as services/attackSpeed.js. One raw fraction is 100 points.
namespace CelestAttackSpeed
{
    inline double Interval(double RawFraction,double BaseActionsPerSecond)
    {
        const double Rating=FMath::Max(0.,RawFraction)*100.;double Effective=Rating;
        if(Rating>=350.)Effective=100.*2./1.3;
        else if(Rating>110.)
        {
            static const double Tail=[](){double Low=0,High=1;for(int32 I=0;I<100;++I){const double K=(Low+High)/2.;const double Gain=.9*FMath::Loge(1.+K*240.)/K;if(Gain>100.*2./1.3-109.5)Low=K;else High=K;}return(Low+High)/2.;}();
            Effective=109.5+.9*FMath::Loge(1.+Tail*(Rating-110.))/Tail;
        }
        else if(Rating>100.){const double Bonus=Rating-100.;Effective=100.+Bonus-.005*Bonus*Bonus;}
        return FMath::Max(.5,1./(BaseActionsPerSecond*FMath::Max(.01,Effective/100.)));
    }
}
