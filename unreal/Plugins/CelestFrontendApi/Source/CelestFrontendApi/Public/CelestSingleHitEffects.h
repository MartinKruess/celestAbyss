#pragma once
#include "CoreMinimal.h"
#include "CelestSingleHitEffects.generated.h"

// Authenticated backend rank data, copied to the server-owned hit snapshot.
USTRUCT()
struct FCelestSingleHitEffects
{
    GENERATED_BODY()
    UPROPERTY() bool bGuaranteedHit=false;
    UPROPERTY() bool bGuaranteedCritical=false;
    UPROPERTY() double PenetrationBonus=0;
    UPROPERTY() double ReplayChance=0;
    UPROPERTY() double ReplaySeconds=0;
    UPROPERTY() double ReplayFraction=0;
    UPROPERTY() double ArmorIgnoreFraction=0;
    UPROPERTY() double CritRatingBonus=0;
    UPROPERTY() double HealFlat=0;
    UPROPERTY() double HealDamageFraction=0;
    UPROPERTY() double CreatureBonusBase=0;
    UPROPERTY() double CreatureBonusFraction=0;
    UPROPERTY() TArray<FName> CreatureTypes;
    UPROPERTY() FName DamageSchool;
    bool IsValid() const
    {
        for(double V:{PenetrationBonus,ReplayChance,ReplaySeconds,ReplayFraction,ArmorIgnoreFraction,CritRatingBonus,HealFlat,HealDamageFraction,CreatureBonusBase,CreatureBonusFraction})
            if(!FMath::IsFinite(V)||V<0||V>1e9)return false;
        if(ReplayChance>1||ReplayFraction>1||ArmorIgnoreFraction>1||ReplaySeconds>86400||HealDamageFraction>1||CreatureBonusFraction>1||CreatureTypes.Num()>2||(!DamageSchool.IsNone()&&DamageSchool!=TEXT("light")&&DamageSchool!=TEXT("poison")&&DamageSchool!=TEXT("darkness")&&DamageSchool!=TEXT("ice")&&DamageSchool!=TEXT("fire")&&DamageSchool!=TEXT("electric")&&DamageSchool!=TEXT("soul")))return false;
        for(FName T:CreatureTypes)if(T!=TEXT("dark")&&T!=TEXT("demon"))return false;
        return true;
    }
};
