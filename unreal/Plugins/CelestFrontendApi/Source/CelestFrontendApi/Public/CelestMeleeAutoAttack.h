#pragma once
#include "CoreMinimal.h"
#include "CelestAttackSpeed.h"

// Weaponless development execution; real equipment/hand contributions are a separate source.
namespace CelestMeleeAuto
{
    constexpr double Range=200.,BaseCyclesPerSecond=1.3;
    inline bool IsDual(const FString& Key)
    {return Key.Equals(TEXT("gladiator"),ESearchCase::IgnoreCase)||Key.Equals(TEXT("villian"),ESearchCase::IgnoreCase);}
    inline bool IsClass(const FString& Key)
    {
        return IsDual(Key)||Key.Equals(TEXT("butcher"),ESearchCase::IgnoreCase)
            ||Key.Equals(TEXT("adventurer"),ESearchCase::IgnoreCase)||Key.Equals(TEXT("shaman"),ESearchCase::IgnoreCase)
            ||Key.Equals(TEXT("druid"),ESearchCase::IgnoreCase)||Key.Equals(TEXT("knight"),ESearchCase::IgnoreCase);
    }
    inline double Cycle(double RawSpeed,double Slow=1.)
    {return Slow>0?CelestAttackSpeed::Interval(RawSpeed,BaseCyclesPerSecond)/FMath::Min(1.,Slow):0.;}
    inline double Damage(double Attack,bool bOffHand)
    {return FMath::IsFinite(Attack)&&Attack>0?Attack*(bOffHand?.9:1.):0.;}
    constexpr double FirstContactFraction=.25,OffHandSpacingFraction=.5;
}
