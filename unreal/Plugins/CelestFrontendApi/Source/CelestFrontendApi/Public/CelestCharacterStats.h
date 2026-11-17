#pragma once
#include "CoreMinimal.h"
#include "CelestCharacterStats.generated.h"

USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestStatValue
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Celest|Stats") FName Key;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Stats") FString Label;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Stats") double Value = 0;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Stats") bool bKnown = true;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Stats") bool bAttribute = false;
};
USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestStatsSnapshot
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Celest|Stats") TArray<FCelestStatValue> Values;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Stats") TArray<FString> Notices;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Stats") int32 Revision = 0;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Stats") int64 NeededExperience = 0;
    double Get(FName Key) const;
};
USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestVitalState
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Celest|Stats") double Current = 0;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Stats") double Maximum = 0;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Stats") bool bReady = false;
};
USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestStatBonus
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Celest|Stats") FName Key;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Celest|Stats") double Amount = 0;
    UPROPERTY() bool bFraction=false;
    UPROPERTY() FName SourceAttribute;
};
UENUM(BlueprintType)
enum class ECelestDamageType : uint8 { Physical, Magical };
UENUM(BlueprintType)
enum class ECelestBonusSource : uint8 { Weapon, Armor, Jewelry, Soul, Belt, Passive, Skill, Buff, Other };
struct FCelestStatConversion { FName Attribute; FName Target; double Factor = 0; };
struct FCelestStatProfile
{
    TMap<int32,int64> ExperienceToNext;
    TMap<int32,int32> SkillPointsOnReach;
    TArray<FCelestStatValue> Base;
    TArray<FCelestStatConversion> Conversions;
    TMap<FName, double> Growth;
    TArray<FString> Notices;
    int32 BaseLevel = 1;
    int32 MaximumLevel = 1;
    int64 NeededExperience = 0;
    double RegenerationIntervalSeconds=0;
};
namespace CelestStats
{
    CELESTFRONTENDAPI_API bool Parse(const TSharedPtr<class FJsonObject>& Json, FCelestStatProfile& Out);
    CELESTFRONTENDAPI_API bool Calculate(const FCelestStatProfile& Profile, int32 Level, const TMap<FName, TArray<FCelestStatBonus>>& Sources, FCelestStatsSnapshot& Out);
    CELESTFRONTENDAPI_API bool AddExperience(const FCelestStatProfile& Profile,int64 Amount,int32& Level,int64& Experience);
    CELESTFRONTENDAPI_API FCelestVitalState ClampVital(double Current, double Maximum);
}
