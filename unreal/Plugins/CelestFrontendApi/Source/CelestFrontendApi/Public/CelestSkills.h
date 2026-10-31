#pragma once
#include "CoreMinimal.h"
#include "CelestCharacterStats.h"
#include "CelestDebuffs.h"
#include "CelestSkills.generated.h"
USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestLearnedSkill
{
    GENERATED_BODY()
    UPROPERTY() int32 Number = 0;
    UPROPERTY() int32 Level = 0;
};
USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestSkillValueColumn
{
    GENERATED_BODY()
    UPROPERTY() FString Key;
    UPROPERTY() FString Label;
    UPROPERTY() TArray<FString> Values;
};
USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestPassiveStatColumn
{
    GENERATED_BODY()
    UPROPERTY() FName Key;
    UPROPERTY() bool bFraction=false;
    UPROPERTY() FName SourceAttribute;
    UPROPERTY() TArray<double> Values;
};
USTRUCT()
struct FCelestArrowEffects
{
    GENERATED_BODY()
    UPROPERTY() bool bGuaranteedCritical=false;
    UPROPERTY() double Heal=0;
    UPROPERTY() double StunChance=0;
    UPROPERTY() double StunSeconds=0;
    UPROPERTY() double AttackSlowFraction=0;
    UPROPERTY() double MovementSlowFraction=0;
    UPROPERTY() double SlowSeconds=0;
    UPROPERTY() double AreaRadiusCentimeters=0;
    UPROPERTY() double PoisonDamage=0;
    UPROPERTY() double PoisonChance=0;
    UPROPERTY() double PoisonSeconds=0;
    UPROPERTY() double AncestorDamage=0;
    UPROPERTY() int32 AncestorCount=0;
    bool IsValid() const
    {
        for(double V:{Heal,StunChance,StunSeconds,AttackSlowFraction,MovementSlowFraction,SlowSeconds,AreaRadiusCentimeters,PoisonDamage,PoisonChance,PoisonSeconds,AncestorDamage})
            if(!FMath::IsFinite(V)||V<0||V>1e9)return false;
        return StunChance<=1&&PoisonChance<=1&&AttackSlowFraction<=1&&MovementSlowFraction<=1&&AreaRadiusCentimeters<=400
            &&StunSeconds<=86400&&SlowSeconds<=86400&&PoisonSeconds<=86400&&AncestorCount>=0&&AncestorCount<=2;
    }
};
USTRUCT()
struct FCelestProjectileRank
{
    GENERATED_BODY()
    UPROPERTY() double BaseDamage=0;
    UPROPERTY() double Mana=0;
    UPROPERTY() double CastSeconds=0;
    UPROPERTY() double CooldownSeconds=0;
    UPROPERTY() TArray<int32> ArrowWaves;
    UPROPERTY() bool bPhysicalDirect=false;
    UPROPERTY() bool bCharge=false;
    UPROPERTY() double RangeCentimeters=1000;
    UPROPERTY() FCelestArrowEffects ArrowEffects;
    // Execution payload stays authoritative. Clients receive active target effects
    // and tooltip rows, not every effect definition for every learnable rank.
    UPROPERTY(NotReplicated) TArray<FCelestDebuffSpec> Debuffs;
};
USTRUCT()
struct FCelestHealPulse
{
    GENERATED_BODY()
    UPROPERTY() double Delay=0;
    UPROPERTY() double Flat=0;
    UPROPERTY() double Fraction=0;
};
USTRUCT()
struct FCelestHealingRank
{
    GENERATED_BODY()
    UPROPERTY() double Mana=0;
    UPROPERTY() double CastSeconds=0;
    UPROPERTY() double CooldownSeconds=0;
    UPROPERTY() bool bAura=false;
    UPROPERTY(NotReplicated) TArray<FCelestHealPulse> Pulses;
};
USTRUCT()
struct FCelestBuffDamageBonus
{
    GENERATED_BODY()
    UPROPERTY() double Amount=0;
    UPROPERTY() bool bPhysical=false;
    UPROPERTY() bool bMagical=false;
    UPROPERTY() TArray<int32> SkillNumbers;
};
USTRUCT()
struct FCelestMovementBuffRank
{
    GENERATED_BODY()
    UPROPERTY() double MovementPoints=0;
    UPROPERTY() double MovementFraction=0;
    UPROPERTY() double Mana=0;
    UPROPERTY() double CastSeconds=0;
    UPROPERTY() double CooldownSeconds=0;
    UPROPERTY() double DurationSeconds=0;
    UPROPERTY() TArray<FCelestStatBonus> Bonuses;
    UPROPERTY() TArray<FCelestBuffDamageBonus> DamageBonuses;
    UPROPERTY() FCelestArrowEffects ArrowEffects;
};
USTRUCT()
struct FCelestActiveBuff
{
    GENERATED_BODY()
    UPROPERTY() int32 Number=0;
    UPROPERTY() int32 Level=0;
    UPROPERTY() double RemainingSeconds=0;
    UPROPERTY() double Until=0; // Runtime server clock; only RemainingSeconds is saved.
};
USTRUCT()
struct FCelestSkillCooldown
{
    GENERATED_BODY()
    UPROPERTY() int32 Number=0;
    UPROPERTY() double Until=0;
    UPROPERTY() double Duration=0;
};
USTRUCT(BlueprintType)
struct CELESTFRONTENDAPI_API FCelestSkillSummary
{
    GENERATED_BODY()
    UPROPERTY(BlueprintReadOnly, Category="Celest|Skills") int32 Number = 0;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Skills") FString Name;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Skills") FString Type;
    UPROPERTY() bool bMagicalAction=false;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Skills") FString Description;
    UPROPERTY() FString TooltipCategory;
    UPROPERTY() TArray<FCelestSkillValueColumn> TooltipRows;
    UPROPERTY() TArray<FCelestPassiveStatColumn> PassiveStats;
    UPROPERTY() TArray<FCelestProjectileRank> ProjectileRanks;
    UPROPERTY() TArray<FCelestMovementBuffRank> MovementBuffRanks;
    UPROPERTY() TArray<FCelestHealingRank> HealingRanks;
    UPROPERTY() FString BuffUnavailableReason;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Skills") int32 MaximumLevel = 1;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Skills") int32 MinimumCharacterLevel = -1;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Skills") int32 FirstPointCost = -1;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Skills") int32 LearnedLevel = 0;
    UPROPERTY(BlueprintReadOnly, Category="Celest|Skills") bool bLearnedLevelKnown = false;
    UPROPERTY() TArray<int32> RankCosts;
    UPROPERTY() bool bFurtherLevelsDefined = false;
    UPROPERTY() bool bRaceCore = false;
    UPROPERTY() TArray<FCelestLearnedSkill> Requirements;
    UPROPERTY() FString TreeBranch;
    UPROPERTY() int32 DefinedLearningRanks=1;
    UPROPERTY() int32 FurtherPrerequisiteLevel=0;
    int32 RequiredRank(const FCelestLearnedSkill& R) const { return LearnedLevel>0?FMath::Max(R.Level,FurtherPrerequisiteLevel):R.Level; }
    bool PrerequisitesMet(const TArray<FCelestSkillSummary>& Catalog) const
    {
        for (const auto& R:Requirements)
        {
            const auto* S=Catalog.FindByPredicate([&R](const auto& V){return V.Number==R.Number;});
            if (!S || !S->bLearnedLevelKnown || S->LearnedLevel<RequiredRank(R)) return false;
        }
        return true;
    }
    UPROPERTY() int32 DiscoveryLevel=1;
    int32 NextCost() const { return RankCosts.IsValidIndex(LearnedLevel) ? RankCosts[LearnedLevel] : -1; }
    bool CanLearn(int32 CharacterLevel, int32 Points) const
    { return bLearnedLevelKnown && LearnedLevel < MaximumLevel && MinimumCharacterLevel >= 1
        && CharacterLevel >= MinimumCharacterLevel && (LearnedLevel < DefinedLearningRanks || bFurtherLevelsDefined)
        && NextCost() >= 0 && Points >= NextCost(); }
};
