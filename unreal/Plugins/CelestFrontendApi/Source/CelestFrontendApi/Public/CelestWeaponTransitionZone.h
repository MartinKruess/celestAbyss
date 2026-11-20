#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestWeaponTransitionZone.generated.h"

// Local +X points towards combat, -X towards safety. Only perimeter crossings
// change the requested presentation; movement inside the box has no effect.
UCLASS(Blueprintable)
class CELESTFRONTENDAPI_API ACelestWeaponTransitionZone : public AActor
{
    GENERATED_BODY()
public:
    ACelestWeaponTransitionZone();
    virtual void Tick(float Seconds) override;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Celest|Weapons") TObjectPtr<class UBoxComponent> TransitionArea;
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Celest|Weapons") TObjectPtr<class UArrowComponent> CombatDirection;
    static TOptional<bool> Crossing(const FVector& From, const FVector& To, const FVector& Extent);
private:
    TMap<TWeakObjectPtr<class ACelestCharacter>, FVector> PreviousPositions;
};
