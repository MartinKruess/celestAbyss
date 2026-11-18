#pragma once
#include "CoreMinimal.h"

namespace CelestCompanions
{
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
