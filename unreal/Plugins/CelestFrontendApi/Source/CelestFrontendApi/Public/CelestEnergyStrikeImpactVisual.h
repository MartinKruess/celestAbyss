#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestEnergyStrikeImpactVisual.generated.h"

UCLASS()
class CELESTFRONTENDAPI_API ACelestEnergyStrikeImpactVisual : public AActor
{
    GENERATED_BODY()

public:
    ACelestEnergyStrikeImpactVisual();
    static void AtImpact(UWorld& World, const FVector& Position, const FVector& TravelDirection, bool bCritical);
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestProjectileSkillTest;
#endif
    UPROPERTY(Replicated) bool bCriticalHit = false;
    UPROPERTY(Replicated) double StartedAt = 0.0;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> Flash;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> Wave;
    UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Sparks;
    UPROPERTY() TObjectPtr<class UMaterialInstanceDynamic> WaveTint;

    void UpdateVisual(double Age);
};
