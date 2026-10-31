#pragma once
#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "CelestPlayTypes.h"
#include "CelestCombatDamage.h"
#include "CelestPlayerState.generated.h"
DECLARE_MULTICAST_DELEGATE(FCelestStatsChanged);

UCLASS()
class CELESTFRONTENDAPI_API ACelestPlayerState : public APlayerState
{
    GENERATED_BODY()
public:
    double ReceiveCombatHit(const CelestCombat::FDamageParts& Raw,int32 AttackerLevel,
        const CelestCombat::FRatings& Attacker,const CelestCombat::FHitRules& Rules={},int32 SkillNumber=0,
        const TArray<FCelestDebuffSpec>& Effects={},AActor* Source=nullptr,AController* SourceController=nullptr);
    UPROPERTY(ReplicatedUsing=OnStatsChanged) TArray<FCelestCreatureDebuff> Debuffs;
    bool ApplyDebuffEffect(int32 Number,AActor* Source,AController* SourceController,const FCelestDebuffSpec& Spec);
    void ProcessDebuffs();
    void ClearDebuffs();
    double CombatStat(FName Key) const;
    double DebuffMovementMultiplier() const;
    double DebuffAttackMultiplier() const;
    bool IsStunned() const;
    bool IsRooted() const;
    bool IsSilenced() const;
    bool CanUseSkill(const FCelestSkillSummary& Skill) const;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Character") FCelestCharacterSummary Character;
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Character") FCelestPlayState Progress;
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Character") bool bCharacterLoaded = false;
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Stats") FCelestStatsSnapshot Stats;
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Stats") FCelestVitalState Health;
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Stats") FCelestVitalState Mana;
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Stats") FCelestVitalState Stamina;
    bool SpendJumpStamina();
    void AdvanceStamina(double Seconds,bool Running,bool Airborne);
    FCelestStatsChanged StatsChanged;
    UPROPERTY(ReplicatedUsing=OnStatsChanged,BlueprintReadOnly,Category="Celest|Death") bool bDead=false;
    UPROPERTY(ReplicatedUsing=OnStatsChanged) double DeathScreenAt=0;
    UPROPERTY(ReplicatedUsing=OnStatsChanged) int64 DeathExperienceLost=0;
    void EnterDeath();
    bool ReviveAtCheckpoint();
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Skills") TArray<FCelestSkillSummary> Skills;
    UPROPERTY(ReplicatedUsing=OnStatsChanged) TArray<FCelestSkillCooldown> SkillCooldowns;
    UPROPERTY(ReplicatedUsing=OnStatsChanged) TArray<FCelestActiveBuff> ActiveBuffs;
    UPROPERTY(ReplicatedUsing=OnStatsChanged) double MovementBuffPoints=0;
    UPROPERTY(ReplicatedUsing=OnStatsChanged) double MovementBuffFraction=0;
    double BuffSkillDamageBonus(int32 Number,bool bPhysical) const;
    bool ActivateMovementBuff(int32 Number,int32 Level,double DurationSeconds,bool bApply=true);
    void RefreshMovementBuffs();
    double SkillCooldownRemaining(int32 Number,double ServerNow) const
    {
        const auto* C=SkillCooldowns.FindByPredicate([=](const auto& V){return V.Number==Number;});
        return C?FMath::Clamp(C->Until-ServerNow,0.,C->Duration):0.;
    }
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Skills") bool bSkillsLoaded = false;
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Skills") int32 SkillCatalogCount = -1;
    UFUNCTION(BlueprintPure, Category="Celest|Diagnostics") FString CharacterDataReport() const;
    void Load(const FCelestAdmission& Admission);
    void Deactivate();
    FCelestPlayState Snapshot() const;
    bool GrantExperience(int64 Amount);
    bool RefreshLearnedStats();
    int32 CompleteTestSkillQuests();
    void RegenerateVitals();
    UFUNCTION(BlueprintPure, Category="Celest|Stats") bool IsHealthRegenerationPaused() const { return bHealthRegenerationPaused; }
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Celest|Stats") bool SetStatSource(FName SourceID, ECelestBonusSource Kind, const TArray<FCelestStatBonus>& Bonuses);
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Celest|Stats") void RemoveStatSource(FName SourceID);
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Celest|Combat") double ReceiveCombatDamage(double RawDamage, int32 AttackerLevel, ECelestDamageType DamageType);
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Celest|Stats") void ChangeHealth(double Amount,bool bCritical=false);
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Celest|Stats") bool SpendMana(double Amount);
    UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category="Celest|Stats") void RestoreMana(double Amount);
private:
    FCelestStatProfile Profile;
    TMap<FName, TArray<FCelestStatBonus>> Sources;
    TMap<FName, ECelestBonusSource> SourceKinds;
    TArray<FCelestSkillSummary> PendingSkills; // Server-only; hidden definitions never replicate.
    FTimerHandle RegenerationTimer;
    FTimerHandle HealthRecoveryTimer;
    FTimerHandle BuffExpiryTimer;
    FTimerHandle DebuffTimer;
    bool bHealthRegenerationPaused=false;
    void ResumeHealthRegeneration();
    double StaminaRecoveryDelay=0, StaminaNotifySeconds=0;
    void RevealSkills();
    bool Recalculate();
    UFUNCTION() void OnStatsChanged();
};
