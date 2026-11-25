#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestIceLanceV2Visual.generated.h"

namespace CelestIceLanceV2
{
    inline constexpr int32 Skill = 29;
    inline constexpr uint8 ProjectileStyle = 4;
    inline constexpr double RiseSeconds = 2.;
    inline constexpr double Lifetime = 4.;
    FVector GrowthScale(double Age, double Onset);
}

UCLASS()
class CELESTFRONTENDAPI_API ACelestIceLanceV2Visual : public AActor
{
    GENERATED_BODY()

public:
    ACelestIceLanceV2Visual();
    static bool HasFormation();
    static void AtImpact(UWorld& World, const AActor& Target, const AActor* Caster, const FVector& CastOrigin);
    UFUNCTION(BlueprintCallable, Category="Ice Lance")
    void PreviewAt(double Age);
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

private:
    UPROPERTY()
    TArray<TObjectPtr<class UStaticMeshComponent>> Shards;
    UPROPERTY()
    TObjectPtr<class UStaticMeshComponent> Shelf;
    UPROPERTY()
    TObjectPtr<class UStaticMeshComponent> Ferns;
    UPROPERTY()
    TObjectPtr<class UMaterialInstanceDynamic> ShelfClock;
    UPROPERTY()
    TObjectPtr<class UMaterialInstanceDynamic> FernClock;

    UPROPERTY(Replicated)
    double StartedAt = 0;

    void UpdateFormation();
};
