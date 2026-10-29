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
    UFUNCTION(Server,Reliable) void ServerCastToolbarSkill(int32 Bar,int32 Index,class ACelestCreature* Target);
    UFUNCTION(NetMulticast,Reliable) void MulticastSkillWindup(FVector Aim,float CastSeconds);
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
    friend class FCelestProjectileSkillTest;
    friend class FCelestMovementBuffTest;
    friend class FCelestBuffCatalogTest;
    friend class FCelestBodyBuffActivationTest;
    friend class FCelestArrowTest;
    friend class FCelestCombatRangeTest;
#endif
    FTimerHandle SkillCastTimer;
    int32 CastingSkill=0;
    FCelestProjectileRank CastingRank;
    FCelestMovementBuffRank CastingBuffRank;
    int32 CastingBuffLevel=0;
    void StartMovementBuffCast(const FCelestSkillSummary& Skill);
    void CompleteMovementBuffCast();
    TWeakObjectPtr<class ACelestCreature> SkillTarget;
    void CompleteSkillCast();
    void CancelSkillCast();
    bool ValidateSkillTarget(class ACelestCreature* Target) const;
    FTimerHandle ArrowWaveTimer;
    UPROPERTY() TObjectPtr<class ACelestArrowSkillVisual> ArrowChargeVisual;
    TArray<int32> PendingArrowWaves;
    TWeakObjectPtr<class ACelestCreature> ArrowWaveTarget;
    int32 ArrowWaveIndex=0,ArrowShotSequence=0;
    double ArrowWaveDamage=0;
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
