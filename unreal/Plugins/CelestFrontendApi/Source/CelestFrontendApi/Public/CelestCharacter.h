#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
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
    void CastUnarmedMagic(class ACelestTrainingTarget* Target);
    UFUNCTION(BlueprintCallable, Category="Celest|Diagnostics") void PreviewWindGesture();
    UFUNCTION(Server,Reliable) void ServerPreviewWindGesture();
    UFUNCTION(NetMulticast,Reliable) void MulticastPreviewWindGesture();
    UFUNCTION(Server,Reliable) void ServerCastUnarmedMagic(class ACelestTrainingTarget* Target);
    UFUNCTION(NetMulticast,Reliable) void MulticastMagicWindup(FVector Aim,uint8 Variant);
    virtual bool CanJumpInternal_Implementation() const override;
    virtual void OnJumped_Implementation() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    void SetRunning(bool Requested);
    UFUNCTION(Server,Reliable) void ServerSetRunning(bool Requested);
private:
    UPROPERTY(Replicated) bool bWantsToRun=false;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> ChargeOrb;
    TWeakObjectPtr<class ACelestTrainingTarget> CastTarget;
    FTimerHandle ReleaseTimer,ChargeTimer;
    double NextMagicAttackTime=-1;
    uint8 NextMagicVariant=0,ActiveMagicVariant=0;
    void ReleaseMagicProjectile();
    void HideCharge();
    bool ValidateMagicTarget(class ACelestTrainingTarget* Target) const;
};
