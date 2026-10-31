#pragma once
#include "CoreMinimal.h"
#include "CelestTrainingTarget.h"
#include "CelestDamagePreviewTarget.generated.h"

// Development-only display fixture, spawned under the existing test flag.
UCLASS()
class CELESTFRONTENDAPI_API ACelestDamagePreviewTarget : public ACelestTrainingTarget
{
    GENERATED_BODY()
public:
    UPROPERTY(ReplicatedUsing=ConfigureAppearance) uint8 PreviewMode=0; // normal, XXL, pulse
    UPROPERTY(ReplicatedUsing=ConfigureAppearance) bool bPeriodicPreview=false;
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
    void Pulse();
    UFUNCTION() void ConfigureAppearance();
private:
    FTimerHandle PulseTimer;
};
