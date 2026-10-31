#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestAncestorVisual.generated.h"

// Pose-following visual prototype; gameplay and projectile hits remain on the server.
UCLASS()
class CELESTFRONTENDAPI_API ACelestAncestorVisual : public AActor
{
    GENERATED_BODY()
public:
    ACelestAncestorVisual();
    void Start(class ACelestCharacter* Character,double Seconds);
    virtual void Tick(float Seconds) override;
    virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& Out) const override;
private:
    UPROPERTY(ReplicatedUsing=OnRep_Source) TObjectPtr<class ACelestCharacter> Source;
    UPROPERTY() TObjectPtr<class USkeletalMeshComponent> Left;
    UPROPERTY() TObjectPtr<class USkeletalMeshComponent> Right;
    UFUNCTION() void OnRep_Source();
    bool bConfigured=false;
};
