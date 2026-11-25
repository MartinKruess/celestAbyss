#pragma once
#include "CoreMinimal.h"
#include "CelestCreature.h"
#include "CelestDpsMeter.h"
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
class CELESTFRONTENDAPI_API ACelestTrainingTarget : public ACelestCreature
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
    // Opt-in development fixture. Called after spawn only for training target 2.
    void ConfigureProjectileMovementTest(bool bSideStep=false);
    void OnProjectileLaunchedFrom(const FVector& ShooterLocation);
    void ConfigureDpsTarget();
    UPROPERTY(ReplicatedUsing=RefreshAppearance) bool bDpsTarget=false;
    UPROPERTY(ReplicatedUsing=RefreshAppearance) FCelestTrainingHits Hits;
    static constexpr double MaximumHealth=1000;
private:
    virtual double PhysicalDefenseForHit(int32 AttackerLevel) const override;
    TMap<TWeakObjectPtr<class ACelestPlayerController>,FCelestDpsMeter> PlayerMeters;
    UPROPERTY(ReplicatedUsing=RefreshAppearance) bool bProjectileMovementTest=false;
    UPROPERTY(ReplicatedUsing=RefreshAppearance) bool bProjectileSideStep=false;
    UPROPERTY(ReplicatedUsing=RefreshAppearance) uint8 MovementTestStage=0; // off, ready, away, wait, return
    FVector TestHome=FVector::ZeroVector,TestStart=FVector::ZeroVector,TestEnd=FVector::ZeroVector;
    double MovementTestElapsed=0;
    void AdvanceMovementTest(float Seconds);
    UPROPERTY() TObjectPtr<class UTextRenderComponent> Label;
    UFUNCTION() void RefreshAppearance();
};
