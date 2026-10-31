#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "CelestMagicFlight.h"
#include "CelestSkills.h"
#include "CelestCharacter.generated.h"

UCLASS()
class CELESTFRONTENDAPI_API ACelestCharacter : public ACharacter
{
    GENERATED_BODY()
public:
    void OnSuccessfulArrow(class ACelestCreature* Target,const FCelestArrowEffects& Effects,int32 SkillNumber,bool bBasic,bool bTriggered);
    TWeakObjectPtr<class ACelestCreature> AncestorTarget;
    UPROPERTY() TObjectPtr<class ACelestAncestorVisual> AncestorVisual;
    ACelestCharacter();
    virtual void Tick(float Seconds) override;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    void CastUnarmedMagic(class ACelestCreature* Target);
    UFUNCTION(BlueprintCallable, Category="Celest|Diagnostics") void PreviewWindGesture();
    UFUNCTION(Server,Reliable) void ServerPreviewWindGesture();
    UFUNCTION(NetMulticast,Reliable) void MulticastPreviewWindGesture();
    UFUNCTION(Server,Reliable) void ServerCastUnarmedMagic(class ACelestCreature* Target);
    UFUNCTION(NetMulticast,Reliable) void MulticastMagicWindup(FVector Aim,uint8 Variant,float PlayRate);
    UFUNCTION(NetMulticast,Reliable) void MulticastCancelMagicWindup();
    UFUNCTION(Server,Reliable) void ServerToggleAutoAttack(class ACelestCreature* Target);
    UFUNCTION(Server,Reliable) void ServerUpdateAutoAttackTarget(class ACelestCreature* Target);
    // Trusted server-side skill execution hook; duration excludes recovery.
    void BeginSkillAction(double Duration);
    void StopAutoAttack();
    bool IsCastingSkill() const { return CastingSkill!=0; }
    void EnforceDebuffControls();
    UFUNCTION(Server,Reliable) void ServerCancelCombatAction();
    UPROPERTY(Replicated) bool bCombatActionActive=false;
    UPROPERTY(Replicated) bool bAutoAttackActive=false;
    UFUNCTION(Server,Reliable) void ServerCastToolbarSkill(int32 Bar,int32 Index,class ACelestCreature* Target);
    UFUNCTION(NetMulticast,Reliable) void MulticastSkillWindup(FVector Aim,float CastSeconds);
    UFUNCTION(NetMulticast,Reliable) void MulticastShieldSkill(FVector Aim,uint8 Phase,float PlayRate);
    UFUNCTION(NetMulticast,Reliable) void MulticastArrowFacing(FVector Aim);
    UFUNCTION(NetMulticast,Reliable) void MulticastArrowCharge(uint8 Style,bool bStart);
    UFUNCTION(NetMulticast,Reliable) void MulticastMovementBuffActivated();
    UFUNCTION(NetMulticast,Reliable) void MulticastBodyBuffActivated(uint8 Style);
    virtual bool CanJumpInternal_Implementation() const override;
    virtual void OnJumped_Implementation() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    void SetRunning(bool Requested);
    void ApplyDeathState();
    UFUNCTION(Server,Reliable) void ServerSetRunning(bool Requested);
private:
    bool bDeathApplied=false;
    bool bSavedDeathPostProcessDisabled=false;
    UPROPERTY(Transient) TSubclassOf<class UAnimInstance> SavedDeathAnimClass;
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestHealingTest;
    friend class FCelestHunterEffectsTest;
    friend class FCelestProjectileSkillTest;
    friend class FCelestMovementBuffTest;
    friend class FCelestBuffCatalogTest;
    friend class FCelestBodyBuffActivationTest;
    friend class FCelestArrowTest;
    friend class FCelestCombatRangeTest;
    friend class FCelestTargetingTest;
    friend class FCelestShieldSkillsTest;
#endif
    FTimerHandle SkillCastTimer;
    bool bShieldSkillActive=false;
    uint8 ShieldPhase=0;
    uint16 ShieldRootMotionId=0;
    FVector ShieldGoal=FVector::ZeroVector;
    double ShieldMoveStarted=0,ShieldMoveDuration=0;
    void StartShieldSkillCast(const FCelestSkillSummary& Skill,const FCelestProjectileRank& Rank,class ACelestCreature* Target);
    void BeginShieldAnimation();
    void BeginShieldCharge();
    void TickShieldCharge();
    void FinishShieldCharge();
    void CompleteShieldImpact();
    void ResetShieldSkill();
    bool ShieldPathSafe(const FVector& Goal) const;
    UPROPERTY(Replicated) int32 CastingSkill=0;
    FCelestProjectileRank CastingRank;
    FCelestMovementBuffRank CastingBuffRank;
    int32 CastingBuffLevel=0;
    void StartMovementBuffCast(const FCelestSkillSummary& Skill,class ACelestCreature* Target=nullptr);
    void CompleteMovementBuffCast();
    int32 CastingHealingLevel=0;
    void StartHealingCast(const FCelestSkillSummary& Skill);
    void CompleteHealingCast();
    struct FPendingHeal { int32 Number=0; double At=0; double Amount=0; bool bAura=false; };
    TArray<FPendingHeal> PendingHeals;
    FTimerHandle HealingTimer;
    TWeakObjectPtr<class ACelestHealingVisual> RecoveryVisual;
    void ProcessHealing();
    void CancelHealingAura();
    TWeakObjectPtr<class ACelestCreature> SkillTarget;
    void CompleteSkillCast();
    void CancelSkillCast();
    bool ValidateSkillTarget(class ACelestCreature* Target,double Range=-1) const;
    FTimerHandle ArrowWaveTimer;
    UPROPERTY() TObjectPtr<class ACelestArrowSkillVisual> ArrowChargeVisual;
    TArray<int32> PendingArrowWaves;
    TWeakObjectPtr<class ACelestCreature> ArrowWaveTarget;
    int32 ArrowWaveIndex=0,ArrowShotSequence=0;
    double ArrowWaveDamage=0;
    FCelestArrowEffects ArrowWaveEffects;
    int32 ArrowWaveSkillNumber=0,ArrowDistributionCursor=0;
    FVector ArrowAreaCenter=FVector::ZeroVector;
    TArray<class ACelestCreature*> ArrowCandidates(class ACelestCreature* Main,double Radius) const;
    TArray<class ACelestArrowProjectile*> SpawnArrowWave(class ACelestCreature* Main,int32 Count,double Damage,int32 Number,const FCelestArrowEffects& Effects);
    bool TryArrowAutoAttack(class ACelestCreature* Target,bool bSilent);
    void StartArrowSkillCast(const FCelestSkillSummary& Skill,class ACelestCreature* Target);
    void CompleteArrowSkillCast();
    void ReleaseArrowWave();
    class ACelestArrowProjectile* SpawnArrow(class ACelestCreature* Target,double Damage,bool bFire=false,uint8 Style=0);
    UPROPERTY(Replicated) bool bWantsToRun=false;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> ChargeOrb;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> ChargeHalo;
    TWeakObjectPtr<class ACelestCreature> CastTarget;
    FTimerHandle ReleaseTimer,ChargeTimer;
    CelestMagic::FAutoAttackTiming AutoAttack;
    TWeakObjectPtr<class ACelestCreature> AutoAttackTarget;
    UPROPERTY(Transient) TObjectPtr<class UAnimMontage> AttackMontage;
    UPROPERTY(Transient) TObjectPtr<class UAnimMontage> SelfBuffMontage;
    double ActiveMagicReleaseDelay=0;
    uint8 NextMagicVariant=0,ActiveMagicVariant=0;
    void ReleaseMagicProjectile();
    void HideCharge();
    bool TryUnarmedMagic(class ACelestCreature* Target,bool bSilent);
    void CancelMagicWindup();
    bool ValidateMagicTarget(class ACelestCreature* Target) const;
};
