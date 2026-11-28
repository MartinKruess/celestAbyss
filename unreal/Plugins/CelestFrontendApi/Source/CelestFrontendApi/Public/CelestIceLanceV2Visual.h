#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestIceLanceV2Visual.generated.h"

namespace CelestIceLanceV2
{
    inline constexpr int32 Skill = 29;
    inline constexpr double RiseSeconds = 2.;
    inline constexpr double Lifetime = 4.;
    FVector ResolveGround(UWorld& World, const AActor& Target, const AActor& Caster);
    bool OverlapsEruption(const FVector& Ground, const AActor& Target);
    FVector GrowthScale(double Age, double Onset);
}

UCLASS()
class CELESTFRONTENDAPI_API ACelestIceLanceV2Visual : public AActor
{
    GENERATED_BODY()

public:
    ACelestIceLanceV2Visual();
    static bool HasFormation();
    static ACelestIceLanceV2Visual* StartCast(UWorld& World, const FVector& Ground, const AActor& Caster,
                                              double CastSeconds);
    void Erupt();
    UFUNCTION(BlueprintCallable, Category="Ice Lance")
    void PreviewAt(double Age);
    UFUNCTION(BlueprintCallable, Category="Ice Lance")
    void PreviewCast(double Progress);
    UFUNCTION(BlueprintCallable, Category="Ice Lance")
    void PreviewEruption(double Age);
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
    UPROPERTY(Replicated)
    double CastDuration = 0;
    UPROPERTY(Replicated)
    double EruptedAt = -1.;

    void UpdateGround(double Progress, bool bVisible);
    void UpdateFormation();
};
