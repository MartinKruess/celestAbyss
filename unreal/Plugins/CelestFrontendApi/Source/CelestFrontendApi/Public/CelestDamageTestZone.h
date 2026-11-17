#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestCharacterStats.h"
#include "CelestDamageTestZone.generated.h"

UCLASS()
class CELESTFRONTENDAPI_API ACelestDamageTestZone : public AActor
{
    GENERATED_BODY()
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestStealthTest;
#endif
public:
    ACelestDamageTestZone();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Celest|Test", meta=(ClampMin="0")) double HealthDamage=100;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Celest|Test", meta=(ClampMin="0")) int32 AttackerLevel=0; // Zero follows the victim level.
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Celest|Test") ECelestDamageType DamageType=ECelestDamageType::Physical;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Celest|Test", meta=(ClampMin="0")) double ManaDrain=10;
private:
    UPROPERTY() TObjectPtr<class UBoxComponent> DamageArea;
    FTimerHandle PulseTimer;
    void Pulse();
};
