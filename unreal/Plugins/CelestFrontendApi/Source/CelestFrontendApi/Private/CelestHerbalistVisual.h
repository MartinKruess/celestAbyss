#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "GameFramework/Actor.h"
#include "CelestHerbalistVisual.generated.h"

class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

enum class EHerbalistLook : uint8 { Cloud, StormBolt, TargetedBolt, TargetedCast, BallCast, BallFlight, BallImpact, Spark };

namespace CelestHerbalist
{
    inline constexpr uint8 TargetedStyle = 10, BallStyle = 11;
    inline constexpr double Descent = .16, BallRadius = 42.;
    double ChargeSize(double Progress);
    FVector Hand(const AActor& Character);
    FVector Torso(const AActor& Target);
}

USTRUCT()
struct FHerbalistVisualStart
{
    GENERATED_BODY()

    UPROPERTY() FVector_NetQuantize10 From = FVector::ZeroVector;
    UPROPERTY() FVector_NetQuantize10 End = FVector::ZeroVector;
    UPROPERTY() TObjectPtr<AActor> Subject;
    UPROPERTY() double Began = 0.;
    UPROPERTY() float Duration = 0.f;
    UPROPERTY() uint8 Look = 0;
};

UCLASS()
class ACelestHerbalistVisual : public AActor
{
    GENERATED_BODY()
public:
    ACelestHerbalistVisual();
    static ACelestHerbalistVisual* Show(UWorld& World, EHerbalistLook Look, FVector From, double Duration,
                                       AActor* Subject = nullptr, FVector End = FVector::ZeroVector, bool bNetworked = true);
    void Resolve(FVector End, bool bGroundMiss = false);
    FVector GroundMiss(FVector Ground) const;
    void FlashCloud();
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;

private:
    UPROPERTY(ReplicatedUsing=InitializeVisual) FHerbalistVisualStart Start;
    UPROPERTY(Replicated) double FlashAt = -10.;
    UFUNCTION() void InitializeVisual();
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Surface;
    UPROPERTY() TObjectPtr<class UDecalComponent> GroundShade;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> GroundShadeSurface;
    UPROPERTY() TObjectPtr<class UPointLightComponent> Light;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Wires;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> WireSurface;
    UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> VioletWires;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> VioletSurface;
    TArray<FVector> BoltPath;
    FVector LastTip = FVector::ZeroVector;
    bool bFollowsProjectile = false;
    double Age() const;
    void RenderOrb(double Age, EHerbalistLook Look);
    void RenderBolt(double Age, EHerbalistLook Look);
};
