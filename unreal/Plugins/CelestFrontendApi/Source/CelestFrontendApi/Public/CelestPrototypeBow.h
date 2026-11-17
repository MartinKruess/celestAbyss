#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CelestPrototypeBow.generated.h"

// Cosmetic, nonreplicated test weapon. Gameplay and skill timing remain external.
UCLASS()
class CELESTFRONTENDAPI_API ACelestPrototypeBow : public AActor
{
    GENERATED_BODY()
public:
    ACelestPrototypeBow();
    virtual void OnConstruction(const FTransform& Transform) override;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Bow",meta=(ClampMin="80",ClampMax="220")) float HeightCm=160;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Bow",meta=(ClampMin="0",ClampMax="1")) float DrawAmount=0;
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Bow") FLinearColor StringTint=FLinearColor(.025,.018,.012);
    UPROPERTY(EditAnywhere,BlueprintReadWrite,Category="Bow",meta=(ClampMin="0",ClampMax="20")) float StringGlow=0;
    FTransform HandDock=FTransform::Identity;
    UFUNCTION(BlueprintCallable,Category="Bow") void SetDrawAmount(float Amount);
    UFUNCTION(BlueprintCallable,Category="Bow") void SetStringAppearance(FLinearColor Tint,float Glow);
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Bow|Anchors") TObjectPtr<USceneComponent> GripLeft;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Bow|Anchors") TObjectPtr<USceneComponent> SupportRight;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Bow|Anchors") TObjectPtr<USceneComponent> StringTop;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Bow|Anchors") TObjectPtr<USceneComponent> StringBottom;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Bow|Anchors") TObjectPtr<USceneComponent> StringPull;
    UPROPERTY(VisibleAnywhere,BlueprintReadOnly,Category="Bow|Anchors") TObjectPtr<USceneComponent> ArrowRest;
private:
    void Rebuild();
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Wood;
    UPROPERTY() TObjectPtr<class UInstancedStaticMeshComponent> Leather;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> UpperString;
    UPROPERTY() TObjectPtr<class UStaticMeshComponent> LowerString;
    UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> StringMaterial;
};
