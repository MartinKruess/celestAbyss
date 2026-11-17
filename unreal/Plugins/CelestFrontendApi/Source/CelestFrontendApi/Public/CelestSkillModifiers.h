#pragma once
#include "CoreMinimal.h"
#include "CelestSkillModifiers.generated.h"
USTRUCT()
struct FCelestTargetedModifier
{
    GENERATED_BODY()
    UPROPERTY() int32 SkillNumber=0;
    UPROPERTY() FName Kind;
    UPROPERTY() bool bPhysical=true;
    UPROPERTY() bool bMagical=true;
    UPROPERTY() double Value=0;
    UPROPERTY() FString ReplacementName;
};
USTRUCT()
struct FCelestTargetedModifierRank
{
    GENERATED_BODY()
    UPROPERTY() TArray<FCelestTargetedModifier> Effects;
};
struct FCelestSkillSummary;
struct FCelestSkillModifiers
{
    double PhysicalMultiplier=1,MagicalMultiplier=1,ManaMultiplier=1;
    double FlatPhysical=0,FlatMagical=0,CooldownSeconds=0,CastSeconds=0;
};

namespace CelestSkillModifiers
{CELESTFRONTENDAPI_API FCelestSkillModifiers Calculate(int32 Number,const TArray<FCelestSkillSummary>& Skills);}
