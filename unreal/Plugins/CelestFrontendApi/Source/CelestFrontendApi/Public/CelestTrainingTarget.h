#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestTrainingTarget.generated.h"

DECLARE_MULTICAST_DELEGATE(FCelestTrainingTargetChanged);

USTRUCT()
struct FCelestTrainingHits
{
    GENERATED_BODY()
    UPROPERTY() int32 Count=0;
    UPROPERTY() double LastDamage=0;
    UPROPERTY() double TotalDamage=0;
};

UCLASS()
class CELESTFRONTENDAPI_API ACelestTrainingTarget : public AActor
{
    GENERATED_BODY()
public:
    ACelestTrainingTarget();
    virtual void Tick(float Seconds) override;
    virtual void BeginPlay() override;
    virtual float TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    void SetTargetNumber(int32 Number);
    void SetSelected(bool Value);
    UPROPERTY(ReplicatedUsing=RefreshAppearance) int32 TargetNumber=1;
    UPROPERTY(ReplicatedUsing=RefreshAppearance) FCelestTrainingHits Hits;
    UPROPERTY(ReplicatedUsing=RefreshAppearance) double Health=1000;
    static constexpr double MaximumHealth=1000;
    FCelestTrainingTargetChanged Changed;
private:
    UPROPERTY() TObjectPtr<class UTextRenderComponent> Label;
    bool bSelected=false;
    UFUNCTION() void RefreshAppearance();
};
