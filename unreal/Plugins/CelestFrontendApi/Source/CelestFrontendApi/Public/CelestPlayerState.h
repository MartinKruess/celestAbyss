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
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestStealthTest;
#endif
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestRemainingMechanicsTest;
    friend class FCelestDefinedCombatTest;
    friend class FCelestCatalogModifierTest;
    friend class FCelestSpecialMechanicsTest;
    friend class FCelestAttackSkillPassivesTest;
    friend class FCelestPermanentPassivesTest;
    friend class FCelestTriggeredPassivesTest;
    friend class FCelestTargetPassivesTest;
#endif
public:
    uint64 CombatLifeId=1;
    double KunaiWindowUntil=0,KunaiNextUseAt=0;
    int32 KunaiUses=0,KunaiAllowedUses=0;
    uint64 KunaiLifeId=0;
    bool CanUseKunai(const FCelestProjectileRank& Rank,double Now) const;
    void CommitKunai(const FCelestProjectileRank& Rank,double TargetHealthFraction,double Now);
    double ReceiveCombatHit(const CelestCombat::FDamageParts& Raw,int32 AttackerLevel,
        const CelestCombat::FRatings& Attacker,const CelestCombat::FHitRules& Rules={},int32 SkillNumber=0,
        const TArray<FCelestDebuffSpec>& Effects={},AActor* Source=nullptr,AController* SourceController=nullptr,FName DamageSchool=NAME_None);
    UPROPERTY(ReplicatedUsing=OnRep_Debuffs) TArray<FCelestCreatureDebuff> Debuffs;
    bool ApplyDebuffEffect(int32 Number,AActor* Source,AController* SourceController,const FCelestDebuffSpec& Spec);
    void ProcessDebuffs();
    void ClearDebuffs();
    double CombatStat(FName Key) const;
    double DebuffMovementMultiplier() const;
    double DebuffAttackMultiplier() const;
    bool IsStunned() const;
    bool IsRooted() const;
    bool IsSilenced() const;
    AActor* ForcedAttackTarget() const;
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
    bool SelectForgottenSpellTarget(int32 Number);
    void ApplyForgottenSpellSelection();
    TArray<FCelestSkillSummary> BaseSkillCatalog,BonusSkillCatalog;
    UPROPERTY(ReplicatedUsing=OnStatsChanged) double StealthActiveUntil=0;
    UPROPERTY(ReplicatedUsing=OnStatsChanged) double StealthFullAt=0;
    UPROPERTY(ReplicatedUsing=OnStatsChanged) double StealthRevealEnd=0;
    UPROPERTY(ReplicatedUsing=OnStatsChanged) double StealthWarmup=0;
    void UpdateStealthPresentation();
    bool IsStealthed() const;
    bool IsStealthVisualHidden() const;
    void BreakStealth();
    void ProcessStealth();
    void OnOwnAttackCommitted(int32 Number);
    FTimerHandle StealthTimer;
    bool bStealthWasHidden=false;
    double EffectiveDashStaminaCost(double BaseFraction) const;
    bool SpendDashStamina(double BaseFraction);
    double AbsorbShieldDamage(double Damage);
    bool TryBeginLastStand();
    double UnbrokenCooldownUntil=0;
    double DamageThreatMultiplier() const;
    double BasicAttackDamageMultiplier() const;
    void TriggerReceivedCriticalPassives(double Roll);
    void TriggerBasicAttackResourceGains();
    bool IsToggleActive(int32 Number) const;
    void DeactivateToggle(int32 Number);
    bool ProcessToggleManaDrains();
    double PermafrostCooldownReduction(int32 Number) const;
    double PermafrostFreezeChance() const;
    double PermafrostMinimumCooldown() const;
    bool ShouldResistStatus(FName Status,double Roll) const;
    double SchoolDamageReduction(FName School) const;
    double RandomSkillDamageBonus() const;
    UPROPERTY(ReplicatedUsing=OnStatsChanged) double LightSwordBuffUntil = 0.;
    void SetLightSwordBuffEnd(FName Source, double Until);
    double BuffSkillDamageBonus(int32 Number,bool bPhysical) const;
    TMap<TWeakObjectPtr<AActor>,double> AreaMagicalAttackBonuses;
    double UnderworldProtectionUntil=0;
    uint64 UnderworldProtectionLifeId=0;
    bool AttackSkillModifier(double& HealthCost,double& DamageMultiplier) const;
    bool CanPayAttackSkill(double ManaCost,double ExtraHealthCost=0) const;
    bool PayAttackSkill(double ManaCost,double ExtraHealthCost=0);
    double EffectiveSkillCooldown(double BaseSeconds,int32 Number=0) const;
    FCelestSkillModifiers SkillModifiers(int32 Number) const;
    double EffectiveSkillMana(double BaseMana,int32 Number) const;
    bool CanAffordSkillMana(double BaseMana,int32 Number) const;
    double EffectiveSkillCast(double BaseSeconds,int32 Number) const;
    void RefreshModifiedSkillNames();
    void TriggerOwnAttackPassives();
    double IncomingBuffDamageReduction() const;
    uint64 BeginTargetPassiveAction(int32 SkillNumber);
    void PrepareTargetPassiveHit(uint64 ActionId,class ACelestCreature* Target,struct FCelestDamageEvent& Event);
    void OnTargetPassiveHit(uint64 ActionId,class ACelestCreature* Target,AController* Controller,int32 SkillNumber);
    double TargetPassiveSkillMultiplier(int32 SkillNumber) const;
    bool ActivateMovementBuff(int32 Number,int32 Level,double DurationSeconds,bool bApply=true,const FCelestActiveBuff* Restored=nullptr);
    const FCelestSkillSummary* BuffDefinition(const FCelestActiveBuff& Buff) const;
    void RefreshMovementBuffs();
    // Duration is already resolved by the caller (including fixed/burst policies).
    // Notification remains with the enclosing action so payment and effects publish together.
    void RecordSkillCooldown(int32 Number,double Duration,double Now,double StartsAt=0);
    double SkillCooldownRemaining(int32 Number,double ServerNow) const
    {
        const auto* C=SkillCooldowns.FindByPredicate([=](const auto& V){return V.Number==Number;});
        // Kunai permits a final input at the inclusive end of its burst window.
        if (Number==70 && C && ServerNow<=C->StartsAt+1e-6) return 0.;
        return C&&ServerNow>=C->StartsAt?FMath::Clamp(C->Until-ServerNow,0.,C->Duration):0.;
    }
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Skills") bool bSkillsLoaded = false;
    UPROPERTY(ReplicatedUsing=OnStatsChanged, BlueprintReadOnly, Category="Celest|Skills") int32 SkillCatalogCount = -1;
    UFUNCTION(BlueprintPure, Category="Celest|Diagnostics") FString CharacterDataReport() const;
    void Load(const FCelestAdmission& Admission);
    void SyncLightmageWardVisuals(int32 FreshSkill = 0);
    void Deactivate();
    FCelestPlayState Snapshot() const;
    bool GrantExperience(int64 Amount);
    const FCelestStatProfile& GetStatProfile() const { return Profile; }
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
    TWeakObjectPtr<class ACelestDruidPresentation> AuraSuppressionVisual;
    TWeakObjectPtr<class ACelestDruidPresentation> SanctifiedBarrierVisual;
    TMap<FName,double> LightSwordFieldEnds;
    FCelestStatProfile Profile;
    TMap<FName, TArray<FCelestStatBonus>> Sources;
    TMap<FName, ECelestBonusSource> SourceKinds;
    TArray<FCelestSkillSummary> PendingSkills; // Server-only; hidden definitions never replicate.
    FTimerHandle RegenerationTimer;
    FTimerHandle HealthRecoveryTimer;
    FTimerHandle BuffExpiryTimer;
    FTimerHandle DebuffTimer;
    FTimerHandle PassiveDrainTimer;
    int32 PassiveDrainRank=0;
    double NextPassiveDrainAt=0;
    bool RefreshPermanentPassives();
    void ProcessPassiveHealthDrain();
    void EvaluateOwnAttackPassives(TFunctionRef<double()> Roll);
    const FCelestMovementBuffRank* ActivePermafrostRank() const;
    struct FTargetPassiveAction
    {
        int32 SkillNumber=0;
        double BasicMagicDamage=0,BasicManaGain=0,BasicDamageMultiplier=1;
        bool bBasicBonusDelivered=false,bSuccessfulProcChecked=false,bCanTriggerSuccessfulProc=true;
        double ExtraFreezeChance=0;
        double ExtraFreezeSeconds=0;
        double Created=0;
        bool bIce=false,bElectric=false,bElementalEligible=false,bElementalRolled=false,bElementalSuccess=false,bParalysisEligible=false,bParalysisTriggered=false;
        FCelestTargetProcRank Elemental,Frostburn,Paralysis;
        TSet<TWeakObjectPtr<AActor>> LandedTargets;
    };
    TMap<uint64,FTargetPassiveAction> TargetPassiveActions;
    uint64 NextTargetPassiveActionId=0;
    int32 ElementalAttackCount=0;
    bool bHealthRegenerationPaused=false;
    void ResumeHealthRegeneration();
    double StaminaRecoveryDelay=0, StaminaNotifySeconds=0;
    void RevealSkills();
    bool Recalculate();
    UFUNCTION() void OnStatsChanged();
    UFUNCTION() void OnRep_Debuffs();
};
