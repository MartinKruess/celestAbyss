#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestIceLanceV2Visual.generated.h"

namespace CelestIceLanceV2
{
    inline constexpr int32 Skill = 29;
    inline constexpr uint8 ProjectileStyle = 4;
    inline constexpr double RiseSeconds = .32;
    inline constexpr double HoldSeconds = 1.5;
    inline constexpr double CollapseSeconds = .44;
    inline constexpr double Lifetime = RiseSeconds + HoldSeconds + CollapseSeconds;
    inline constexpr double TravelCentimeters = 300.0;
    inline constexpr double IceSurfaceCentimeters = 5.0;

    double VerticalOffsetAtAge(double Age);
    bool IsCrossingSurface(double Age);
}

UCLASS()
class CELESTFRONTENDAPI_API ACelestIceLanceV2Visual : public AActor
{
    GENERATED_BODY()

public:
    ACelestIceLanceV2Visual();
    static bool HasFormation();
    static void AtImpact(UWorld& World, const AActor& Target, const AActor* Caster, const FVector& CastOrigin);
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    UPROPERTY()
    TObjectPtr<class UStaticMeshComponent> Shelf;

    UPROPERTY()
    TObjectPtr<class UStaticMeshComponent> Formation;

    UPROPERTY()
    TObjectPtr<class UMaterialInstanceDynamic> ClippedIce;

    UPROPERTY()
    TObjectPtr<class UMaterialInterface> PackMaterial;

    UPROPERTY(Replicated)
    double StartedAt = 0;

    void UpdateFormation();
};
