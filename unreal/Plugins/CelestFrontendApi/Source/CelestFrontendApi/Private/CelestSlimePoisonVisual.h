#pragma once
#include "CoreMinimal.h"

namespace CelestSlimePoison
{
    // One existing replicated appearance byte; no care/save counters on viewers.
    constexpr uint8 FirstAppearance=32,LastAppearance=51;
    inline uint8 Appearance(int32 MatchingFeeds)
    { return MatchingFeeds>=25?3:uint8(FirstAppearance+FMath::Clamp(MatchingFeeds,5,24)-5); }
    inline int32 Feedings(uint8 Appearance)
    {
        return Appearance==3?25:Appearance==4?5:
            Appearance>=FirstAppearance&&Appearance<=LastAppearance?Appearance-FirstAppearance+5:0;
    }
    inline float Progress(uint8 Appearance)
    { const int32 Feeds=Feedings(Appearance);return Feeds? .15f+.85f*(Feeds-5)/20.f:0.f; }
    inline int32 PigmentCount(uint8 Appearance)
    { return Feedings(Appearance)?FMath::Max(1,FMath::RoundToInt(8.f*Progress(Appearance))):0; }
    inline int32 AirCount(uint8 Appearance)
    { return Feedings(Appearance)?FMath::RoundToInt(5.f+25.f*Progress(Appearance)):0; }
    constexpr double EvolutionSeconds=1.7;
    inline float FormAlpha(double Age)
    {
        if(Age<0.||Age>=EvolutionSeconds)return 1.f;
        const double Q=FMath::Clamp((Age-.3)/1.4,0.,1.);
        return float(Q*Q*(3.-2.*Q));
    }
    inline FVector EvolutionScale(double Age)
    {
        if(Age<0.||Age>=EvolutionSeconds)return FVector(1.);
        const double Crouch=Age<.3?FMath::Square(FMath::Sin(PI*.5*Age/.3)):1.-FormAlpha(Age);
        const double Z=1.-.12*Crouch;
        return FVector(1./FMath::Sqrt(Z),1./FMath::Sqrt(Z),Z);
    }
}
