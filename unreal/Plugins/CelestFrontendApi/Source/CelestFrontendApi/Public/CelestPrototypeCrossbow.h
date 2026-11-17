#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestPrototypeCrossbow.generated.h"

// Cosmetic weapon prototype. No damage, firing or reload rules live here.
UCLASS()
class CELESTFRONTENDAPI_API ACelestPrototypeCrossbow : public AActor
{
    GENERATED_BODY()
public:
    ACelestPrototypeCrossbow();
    virtual void OnConstruction(const FTransform& Transform) override;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Crossbow",meta=(ClampMin="0",ClampMax="1")) float DrawAmount=1;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Crossbow") bool bLoaded=true;
    UFUNCTION(BlueprintCallable,Category="Crossbow") void SetDrawAmount(float Amount);
    void SetSoulEnergy(bool Enabled);
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Crossbow|Anchors") TObjectPtr<USceneComponent> GripRight;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Crossbow|Anchors") TObjectPtr<USceneComponent> SupportLeft;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Crossbow|Anchors") TObjectPtr<USceneComponent> Shoulder;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Crossbow|Anchors") TObjectPtr<USceneComponent> BoltRest;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Crossbow|Anchors") TObjectPtr<USceneComponent> Muzzle;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Crossbow|Anchors") TObjectPtr<USceneComponent> StringCatch;
private:
    void Rebuild();
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Wood;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Metal;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Cord;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Bolt;
    UPROPERTY() TObjectPtr<class UMaterialInterface> OriginalSoulCord;
    UPROPERTY() TObjectPtr<class UMaterialInterface> OriginalSoulBolt;
    bool bSoulEnergy=false;
};
