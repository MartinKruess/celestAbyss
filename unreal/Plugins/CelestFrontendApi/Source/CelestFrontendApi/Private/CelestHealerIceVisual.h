#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestHealerIceVisual.generated.h"

class ACharacter;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

UCLASS()
class ACelestHealerIceVisual : public AActor
{
    GENERATED_BODY()

public:
    ACelestHealerIceVisual();
    void StartFrostShower(AActor* Field);
    void StartPermafrost(ACharacter* Character);
    void Tick(float DeltaSeconds) override;

private:
    struct FParticle
    {
        float Lane, Across, Fall, Speed, Size;
    };

    void RenderStorm(double Age, const FVector& Camera);
    void RenderActivation(double Age, const FVector& Camera);

    UPROPERTY() TObjectPtr<UStaticMeshComponent> Ground;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Flakes;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Gusts;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> ActivationFlakes;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> ActivationMaterials;
    TArray<FParticle> StormParticles, GustParticles;
    TWeakObjectPtr<AActor> Anchor;
    FVector GroundPosition;
    double StartedAt = 0.;
};
