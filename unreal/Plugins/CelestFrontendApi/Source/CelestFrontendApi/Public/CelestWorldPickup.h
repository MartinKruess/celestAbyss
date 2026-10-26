#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestWorldPickup.generated.h"
UCLASS()
class CELESTFRONTENDAPI_API ACelestWorldPickup : public AActor
{
    GENERATED_BODY()
public:
    ACelestWorldPickup();
    bool IsAvailable() const { return !bClaimed && !IsActorBeingDestroyed(); }
    bool Claim();
    UPROPERTY(ReplicatedUsing=RefreshAppearance) bool bExperienceReward=false;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
    void SetExperienceReward(bool Value);
private:
    UFUNCTION() void RefreshAppearance();
    UPROPERTY() TObjectPtr<class UTextRenderComponent> RewardLabel;
private:
    bool bClaimed = false;
};
