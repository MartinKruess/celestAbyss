#pragma once
#include "CoreMinimal.h"
#include "CelestCharacterStats.h"
#include "CelestDebuffs.h"
#include "CelestSingleHitEffects.h"
#include "CelestSkillModifiers.h"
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
    UPROPERTY() int32 DanceHitCount=0;
    UPROPERTY() double DanceSeconds=0;
    UPROPERTY() int32 AreaHitSlots=0;
    UPROPERTY() int32 AreaMaxHitsPerTarget=0;
    UPROPERTY() double AreaSequenceSeconds=0;
    UPROPERTY() double AreaSequenceMinSeconds=0;
    UPROPERTY() double AreaSequenceMaxSeconds=0;
    UPROPERTY() bool bAreaSequenceScalesWithAttackSpeed=false;
    UPROPERTY() double AreaRadiusCentimeters=0;
    UPROPERTY() double AreaLengthCentimeters=0;
    UPROPERTY() double AreaNearWidthCentimeters=0;
    UPROPERTY() double AreaFarWidthCentimeters=0;
    UPROPERTY() int32 AreaMaxTargets=0;
    UPROPERTY() TArray<double> AreaRayAngles;
    UPROPERTY() double AreaRayWidthCentimeters=0;
    UPROPERTY() int32 AreaTargetsPerRay=0;
    UPROPERTY() bool bAreaRepeatTargetAcrossRays=false;
    UPROPERTY() double KnockbackCentimeters=0;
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
struct FCelestDashRank
{
    GENERATED_BODY()
    UPROPERTY() double DistanceCentimeters=0;
    UPROPERTY() double DurationSeconds=0;
    UPROPERTY() double CooldownSeconds=0;
    UPROPERTY() double StaminaFraction=0;
};
USTRUCT()
struct FCelestProjectileRank
{
    GENERATED_BODY()
    UPROPERTY(NotReplicated) FCelestSingleHitEffects HitEffects;
    UPROPERTY(NotReplicated) bool bRequiresStealth=false;
    UPROPERTY(NotReplicated) double TemporaryRevealSeconds=0;
    UPROPERTY() int32 DanceHitCount=0;
    UPROPERTY(NotReplicated) double DanceSeconds=0;
    UPROPERTY(NotReplicated) int32 AreaHitSlots=0;
    UPROPERTY(NotReplicated) int32 AreaMaxHitsPerTarget=0;
    UPROPERTY(NotReplicated) double AreaSequenceSeconds=0;
    UPROPERTY(NotReplicated) double AreaSequenceMinSeconds=0;
    UPROPERTY(NotReplicated) double AreaSequenceMaxSeconds=0;
    UPROPERTY(NotReplicated) bool bAreaSequenceScalesWithAttackSpeed=false;
    UPROPERTY() double AreaRadiusCentimeters=0;
    UPROPERTY(NotReplicated) double AreaLengthCentimeters=0;
    UPROPERTY(NotReplicated) double AreaNearWidthCentimeters=0;
    UPROPERTY(NotReplicated) double AreaFarWidthCentimeters=0;
    UPROPERTY(NotReplicated) int32 AreaMaxTargets=0;
    UPROPERTY(NotReplicated) TArray<double> AreaRayAngles;
    UPROPERTY(NotReplicated) double AreaRayWidthCentimeters=0;
    UPROPERTY(NotReplicated) int32 AreaTargetsPerRay=0;
    UPROPERTY(NotReplicated) bool bAreaRepeatTargetAcrossRays=false;
    UPROPERTY(NotReplicated) double KnockbackCentimeters=0;
    UPROPERTY(NotReplicated) double HealthCostFraction=0;
    UPROPERTY(NotReplicated) double BoundAnchorOffset=100;
    UPROPERTY(NotReplicated) double BoundRadius=150;
    UPROPERTY(NotReplicated) double BoundMaxSeconds=3;
    UPROPERTY(NotReplicated) double BoundSmallSlow=.4;
    UPROPERTY(NotReplicated) double BoundMediumSlow=.2;
    UPROPERTY(NotReplicated) double ShadowChargeMinSeconds=0;
    UPROPERTY(NotReplicated) double ShadowChargeMaxSeconds=0;
    UPROPERTY(NotReplicated) double ActivationThreat=0;
    UPROPERTY(NotReplicated) FString AreaExecutionJson;
    UPROPERTY(NotReplicated) double BaseDamage=0;
    UPROPERTY(NotReplicated) int32 ExplosiveShots=0;
    UPROPERTY(NotReplicated) double ExplosionDelay=0;
    UPROPERTY(NotReplicated) double MagicalBaseDamage=0;
    UPROPERTY(NotReplicated) double AdvanceCentimeters=0;
    UPROPERTY(NotReplicated) double AdvanceSeconds=0;
    UPROPERTY() double Mana=0;
    UPROPERTY() double CastSeconds=0;
    UPROPERTY() double CooldownSeconds=0;
    UPROPERTY() TArray<int32> ArrowWaves;
    UPROPERTY() bool bPhysicalDirect=false;
    UPROPERTY() bool bPhysicalProjectile=false;
    UPROPERTY() bool bStatusOnly=false;
    UPROPERTY(NotReplicated) double BurstWindowSeconds=0;
    UPROPERTY(NotReplicated) double BurstIntervalSeconds=0;
    UPROPERTY(NotReplicated) double BurstThreshold=0;
    UPROPERTY(NotReplicated) int32 BurstUses=1;
    UPROPERTY(NotReplicated) double BurstMultiplier=1;
    UPROPERTY(NotReplicated) double BurstArmorIgnore=0;
    UPROPERTY() bool bCharge=false;
    UPROPERTY() double RangeCentimeters=1000;
    UPROPERTY(NotReplicated) FCelestArrowEffects ArrowEffects;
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
    UPROPERTY(NotReplicated) bool bStealth=false;
    UPROPERTY(NotReplicated) double StealthDelaySeconds=0;
    UPROPERTY() double DashStaminaReduction=0;
    UPROPERTY(NotReplicated) double ShieldFraction=0;
    UPROPERTY(NotReplicated) double ShieldManaFraction=0;
    UPROPERTY(NotReplicated) double BasicAttackMultiplier=1;
    UPROPERTY(NotReplicated) double ThreatMultiplier=1;
    UPROPERTY(NotReplicated) double ReprieveHealthFraction=0;
    UPROPERTY(NotReplicated) double SuccessfulBasicMagicDamage=0;
    UPROPERTY(NotReplicated) double SuccessfulBasicManaGain=0;
    UPROPERTY() bool bToggle=false;
    UPROPERTY(NotReplicated) double ManaDrainPerTick=0;
    UPROPERTY() double MinimumIceCooldownSeconds=0;
    UPROPERTY() double IceCooldownReduction=0;
    UPROPERTY(NotReplicated) double FreezeChanceBonus=0;
    UPROPERTY(NotReplicated) double FreezeDurationBonus=0;
    UPROPERTY(NotReplicated) double BasicAttackManaGain=0;
    UPROPERTY(NotReplicated) TArray<int32> RequiredActiveSkills;
    UPROPERTY(NotReplicated) double PoisonResistance=0;
    UPROPERTY(NotReplicated) int32 RandomDamageMinimum=0;
    UPROPERTY(NotReplicated) int32 RandomDamageMaximum=0;
    UPROPERTY(NotReplicated) double VitalityExchangeFraction=0;
    UPROPERTY(NotReplicated) double MovementPoints=0;
    UPROPERTY(NotReplicated) double MovementFraction=0;
    UPROPERTY() double Mana=0;
    UPROPERTY() double CastSeconds=0;
    UPROPERTY() double CooldownSeconds=0;
    UPROPERTY() double DurationSeconds=0;
    UPROPERTY(NotReplicated) TArray<FCelestStatBonus> Bonuses;
    UPROPERTY(NotReplicated) TArray<FCelestBuffDamageBonus> DamageBonuses;
    UPROPERTY(NotReplicated) double IncomingDamageReduction=0;
    UPROPERTY(NotReplicated) FCelestArrowEffects ArrowEffects;
};
USTRUCT()
struct FCelestActiveBuff
{
    GENERATED_BODY()
    UPROPERTY(NotReplicated) bool bLevelBonus=false; // Activation basis, retained across selection changes and saves.
    UPROPERTY() int32 Number=0;
    UPROPERTY() int32 Level=0;
    UPROPERTY() double StealthReadyAt=0;
    UPROPERTY() double StealthRevealUntil=0;
    double StealthDelayRemaining=0,StealthRevealRemaining=0;
    UPROPERTY() double ShieldRemaining=0;
    UPROPERTY() bool bShieldSupport=true;
    UPROPERTY() double RolledDamage=0;
    UPROPERTY() double ExchangedVitality=0;
    UPROPERTY() double RemainingSeconds=0;
    UPROPERTY() double Until=0; // Runtime server clock; only RemainingSeconds is saved.
};
USTRUCT()
struct FCelestSkillCooldown
{
    GENERATED_BODY()
    // Owner-only toolbar cue. Restored cooldowns never resume a Kunai chain.
    UPROPERTY() uint8 FollowupsLeft=0;
    UPROPERTY() double NextFollowupAt=0;
    UPROPERTY() double StartsAt=0;
    UPROPERTY() int32 Number=0;
    UPROPERTY() double Until=0;
    UPROPERTY() double Duration=0;
};
USTRUCT()
struct FCelestPassiveHealthDrainRank
{
    GENERATED_BODY()
    UPROPERTY() double MagicalAttack=0;
    UPROPERTY() double Health=0;
    UPROPERTY() double IntervalSeconds=0;
};
USTRUCT()
struct FCelestAttackTriggerRank
{
    GENERATED_BODY()
    UPROPERTY() double Chance=0;
    UPROPERTY() TArray<double> HealthThresholds;
    UPROPERTY() TArray<double> HealthChances;
};
USTRUCT()
struct FCelestTargetProcRank
{
    GENERATED_BODY()
    UPROPERTY() double Chance=0;
    UPROPERTY() double DurationSeconds=0;
    UPROPERTY() double CooldownSeconds=0;
    UPROPERTY() double SelfIntelligence=0;
    UPROPERTY() double DefenseReduction=0;
    UPROPERTY() int32 EveryAttackActions=1;
    UPROPERTY() double TickDamage=0;
    UPROPERTY() double TickSeconds=0;
    UPROPERTY() double TickDurationSeconds=0;
    UPROPERTY() double IceDamageFraction=0;
};
USTRUCT()
struct FCelestSuccessfulAttackRank
{
    GENERATED_BODY()
    UPROPERTY() double Chance=0;
    UPROPERTY() double ManaBelowFraction=0;
};
USTRUCT()
struct FCelestReactiveCritRank
{
    GENERATED_BODY()
    UPROPERTY() double Chance=0;
    UPROPERTY() double Heal=0;
};
USTRUCT()
struct FCelestProtectionRank
{
    GENERATED_BODY()
    UPROPERTY() double PoisonDamageReduction=0;
    UPROPERTY() double DarknessDamageReduction=0;
    UPROPERTY() double CurseResistance=0;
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
    UPROPERTY(NotReplicated) TArray<FCelestPassiveStatColumn> PassiveStats;
    UPROPERTY(NotReplicated) TArray<double> SacrificeHealthFractions;
    UPROPERTY(NotReplicated) TArray<double> SacrificeDamageFractions;
    UPROPERTY() TArray<double> PassiveCooldownReductions;
    UPROPERTY(NotReplicated) TArray<FCelestPassiveHealthDrainRank> PassiveHealthDrainRanks;
    UPROPERTY(NotReplicated) TArray<FCelestAttackTriggerRank> AttackTriggerRanks;
    UPROPERTY(NotReplicated) TArray<FCelestTargetProcRank> TargetProcRanks;
    UPROPERTY() bool bIceAttack=false;
    UPROPERTY() bool bElectricAttack=false;
    UPROPERTY(NotReplicated) TArray<FCelestSuccessfulAttackRank> SuccessfulAttackRanks;
    UPROPERTY(NotReplicated) TArray<FCelestReactiveCritRank> ReactiveCritRanks;
    UPROPERTY(NotReplicated) TArray<FCelestProtectionRank> ProtectionRanks;
    UPROPERTY(NotReplicated) TArray<FCelestTargetedModifierRank> TargetedModifierRanks;
    // Current learned modifiers needed by input/tooltips, not every passive execution rank.
    UPROPERTY() double DisplayManaMultiplier=1;
    UPROPERTY() double DisplayCooldownReduction=0;
    UPROPERTY() double DisplayCastReduction=0;
    UPROPERTY() bool bCanReceiveLevelBonus=false;
    UPROPERTY() bool bHasLevelBonus=false;
    UPROPERTY(NotReplicated) FString CatalogName;
    UPROPERTY() TArray<FCelestDashRank> DashRanks;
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
    UPROPERTY() bool bFractionalPrerequisites=false;
    int32 RequiredRank(const FCelestLearnedSkill& R,const TArray<FCelestSkillSummary>& Catalog) const
    {
        if(!bFractionalPrerequisites)return LearnedLevel>0?FMath::Max(R.Level,FurtherPrerequisiteLevel):R.Level;
        const auto* Parent=Catalog.FindByPredicate([&R](const auto& S){return S.Number==R.Number;});
        if(!Parent||Parent->MaximumLevel<1)return MAX_int32;
        // A one-rank child is indivisible: its only rank uses the initial unlock threshold.
        const bool bUpperHalf=MaximumLevel>1&&LearnedLevel+1>MaximumLevel/2;
        const int32 Initial=Parent->bRaceCore?1:(Parent->MaximumLevel+3)/4;
        return bUpperHalf?FMath::Max(Initial,(Parent->MaximumLevel+1)/2):Initial;
    }
    bool PrerequisitesMet(const TArray<FCelestSkillSummary>& Catalog) const
    {
        for (const auto& R:Requirements)
        {
            const auto* S=Catalog.FindByPredicate([&R](const auto& V){return V.Number==R.Number;});
            if (!S || !S->bLearnedLevelKnown || S->LearnedLevel<RequiredRank(R,Catalog)) return false;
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
