#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestWaterSphereVisual.generated.h"

class ACelestCharacter;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

namespace CelestHealerIce
{
    constexpr int32 WaterSphereSkill = 68;
    constexpr double Radius = 24.0;
    constexpr double FlightStretch = 1.18;

    bool HasPack(int32 Body, int32 Frost);
    void ApplyPack(UMaterialInstanceDynamic* Material, int32 Body, int32 Frost);
    double CrystalFront(const UStaticMeshComponent& Component);
}

UCLASS()
class CELESTFRONTENDAPI_API ACelestWaterSphereVisual : public AActor
{
    GENERATED_BODY()

public:
    ACelestWaterSphereVisual();
    static ACelestWaterSphereVisual* Gather(ACelestCharacter& Caster, float Duration);
    static void Shatter(UWorld& World, const FVector& Contact, const FVector& Direction);
    static FVector HandOrigin(const ACelestCharacter& Caster);
    static void ConfigureCrystal(UStaticMeshComponent& Component);
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaTime) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestProjectileSkillTest;
#endif
    struct FShard
    {
        FVector Offset;
        FVector Velocity;
        FRotator Facing;
        FRotator Spin;
        double Size;
        double Life;
    };

    void UpdateCast(double Age);
    void UpdateShatter(double Age);

    UPROPERTY(Replicated) double StartedAt = 0.0;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Crystal;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Liquid;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Droplets;
    UPROPERTY() TArray<TObjectPtr<UInstancedStaticMeshComponent>> Fragments;
    UPROPERTY() TObjectPtr<UMaterialInstanceDynamic> Integrity;
    TWeakObjectPtr<ACelestCharacter> CastOwner;
    float CastDuration = 0.0f;
    TArray<FShard> Shards;
};
