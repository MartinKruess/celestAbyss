#pragma once
#include "CelestDevMonster.h"
#include "CelestDevSlime.generated.h"

// Arena fixture: shared creature combat/rewards, approved blue slime presentation.
UCLASS()
class CELESTFRONTENDAPI_API ACelestDevSlime : public ACelestDevMonster
{
    GENERATED_BODY()
public:
    ACelestDevSlime();
    virtual void Configure(bool Aggressive,int32 Number) override;
    virtual const TCHAR* TamingVariant() const override { return TEXT("world-blue-slime"); }
    virtual double BasePhysicalAttack() const override;
    virtual double BaseAttackSpeed() const override;
    virtual void Tick(float Seconds) override;
    virtual void RespawnCreature() override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    UPROPERTY(VisibleAnywhere) TObjectPtr<class UStaticMeshComponent> SlimeBody;
    // Client consumers: synchronized body trajectory/dent and death collapse only.
    UPROPERTY(Replicated) double AttackStartedAt=-1;
    UPROPERTY(Replicated) double AttackDuration=0;
    UPROPERTY(Replicated) double DeathStartedAt=-1;
protected:
    virtual void RefreshCreature() override;
    virtual void Defeated(AController* Source,AActor* Causer) override;
    virtual void PerformAttack(class ACelestPlayerState* Player,class ACelestCompanionActor* Pet) override;
    virtual bool UpdatePendingAttack() override;
private:
    TWeakObjectPtr<class ACelestPlayerState> PendingPlayer;
    TWeakObjectPtr<class ACelestCompanionActor> PendingPet;
    bool bContactResolved=true;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> SlimeMaterial;
    FVector LastVisualPosition=FVector::ZeroVector;
    double HopStartedAt=-1,LastMovedAt=-1;
    void CancelAttack();
};
