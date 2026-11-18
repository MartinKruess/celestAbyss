#pragma once
#include "CoreMinimal.h"

namespace CelestCompanions
{
    constexpr double GrowthSeconds=2.;
    inline FVector GrowthScale(double Age,double From,double To)
    {
        if(Age<0.||Age>=GrowthSeconds||To<=0.)return FVector(1.);
        const double Q=FMath::Clamp((Age-.25)/1.75,0.,1.);
        const double Ease=Q*Q*(3.-2.*Q);
        const double Crouch=Age<.25?FMath::Square(FMath::Sin(PI*.5*Age/.25)):1.-Ease;
        const double Z=1.-.08*Crouch;
        const double Size=FMath::Lerp(From,To,Ease)/To;
        return FVector(Size/FMath::Sqrt(Z),Size/FMath::Sqrt(Z),Size*Z);
    }
    constexpr double FeedingReactionSeconds=1.16;
    struct FFeedingPose { double Height=0.,Glow=0.; FVector Scale=FVector(1.); };
    inline FFeedingPose FeedingPose(double Age)
    {
        FFeedingPose Pose;
        if(Age<0.||Age>=FeedingReactionSeconds)return Pose;
        double Z=1.;
        if(Age<.16)Z-=.12*FMath::Sin(PI*.5*Age/.16);
        else if(Age<.86)
        {
            const double Q=(Age-.16)/.7;
            Pose.Height=52.*FMath::Square(FMath::Sin(PI*Q));
            // Release the crouch continuously before stretching in flight.
            Z=1.-.12*(1.-Q)+.15*FMath::Sin(PI*Q);
        }
        else Z-=.10*FMath::Sin(PI*(Age-.86)/.3);
        Pose.Scale=FVector(1./FMath::Sqrt(Z),1./FMath::Sqrt(Z),Z);
        Pose.Glow=FMath::Square(FMath::Sin(PI*Age/FeedingReactionSeconds));
        return Pose;
    }
}
