#pragma once

#include "CelestDevMonster.h"
#include "CelestDevGoblin.generated.h"

UCLASS(NotBlueprintable)
class ACelestDevGoblin : public ACelestDevMonster
{
    GENERATED_BODY()

public:
    ACelestDevGoblin();
    virtual void Tick(float Seconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

protected:
    virtual const TCHAR* FixtureDisplayName() const override { return TEXT("Waldgoblin"); }
    virtual void PerformAttack(class ACelestPlayerState* Player, class ACelestCompanionActor* Pet) override;
    virtual bool UpdatePendingAttack() override;
    virtual void Defeated(AController* Source, AActor* Causer) override;

private:
    UPROPERTY() TObjectPtr<class USkeletalMeshComponent> GoblinBody;
    UPROPERTY() TObjectPtr<class UAnimSequence> IdleAnimation;
    UPROPERTY() TObjectPtr<class UAnimSequence> WalkAnimation;
    UPROPERTY() TObjectPtr<class UAnimSequence> JogAnimation;
    UPROPERTY() TObjectPtr<class UAnimSequence> AttackAnimation;

    // The client only needs the synchronized clip interval.
    UPROPERTY(Replicated) double AttackStartedAt = -1.;
    UPROPERTY(Replicated) float AttackDuration = 0.f;
    TWeakObjectPtr<class ACelestPlayerState> PendingPlayer;
    TWeakObjectPtr<class ACelestCompanionActor> PendingPet;
    bool bContactResolved = false;
    void CancelAttack();

    FVector LastVisualPosition = FVector::ZeroVector;
    double LastVisualMoveAt = -1.;
    float VisualSpeed = 0.f;
    bool bHasVisualPosition = false;
};
