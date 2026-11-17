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
    UPROPERTY(ReplicatedUsing=RefreshAppearance) FString DefinitionId;
    // A world bundle may exceed one inventory stack; AddItem distributes it atomically.
    UPROPERTY(ReplicatedUsing=RefreshAppearance) int32 Amount=1;
    UPROPERTY(Replicated) FString OwnerCharacterId;
    void SetItem(const FString& Key,const FString& CharacterId,int32 Count=1);
private:
    UFUNCTION() void RefreshAppearance();
    UPROPERTY() TObjectPtr<class UTextRenderComponent> RewardLabel;
private:
    bool bClaimed = false;
};
