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
    virtual bool CanJumpInternal_Implementation() const override;
    virtual void OnJumped_Implementation() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    void SetRunning(bool Requested);
    UFUNCTION(Server,Reliable) void ServerSetRunning(bool Requested);
private:
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestProjectileSkillTest;
#endif
    FTimerHandle SkillCastTimer;
    int32 CastingSkill=0;
    FCelestProjectileRank CastingRank;
    TWeakObjectPtr<class ACelestCreature> SkillTarget;
    void CompleteSkillCast();
    void CancelSkillCast();
    bool ValidateSkillTarget(class ACelestCreature* Target) const;
    UPROPERTY(Replicated) bool bWantsToRun=false;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> ChargeOrb;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> ChargeHalo;
    TWeakObjectPtr<class ACelestCreature> CastTarget;
    FTimerHandle ReleaseTimer,ChargeTimer;
    CelestMagic::FAutoAttackTiming AutoAttack;
    TWeakObjectPtr<class ACelestCreature> AutoAttackTarget;
    UPROPERTY(Transient) TObjectPtr<class UAnimMontage> AttackMontage;
    double ActiveMagicReleaseDelay=0;
    uint8 NextMagicVariant=0,ActiveMagicVariant=0;
    void ReleaseMagicProjectile();
    void HideCharge();
    bool TryUnarmedMagic(class ACelestCreature* Target,bool bSilent);
    void CancelMagicWindup();
    bool ValidateMagicTarget(class ACelestCreature* Target) const;
};
