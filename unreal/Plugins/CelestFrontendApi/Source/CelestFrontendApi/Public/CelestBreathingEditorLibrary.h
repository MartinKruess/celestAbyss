#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CelestBreathingEditorLibrary.generated.h"

UCLASS()
class CELESTFRONTENDAPI_API UCelestBreathingEditorLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    /** Creates the shared input-pose graph once. Existing assets are never rebuilt. */
    UFUNCTION(BlueprintCallable, Category="Celest|Animation|Editor")
    static class UAnimBlueprint* CreateBreathingLayer(class USkeleton* Skeleton);
    /** Evaluate a frozen editor pose explicitly, also in unattended review windows. */
    UFUNCTION(BlueprintCallable,Category="Celest|Animation|Editor")
    static void PreviewAnimationPose(class USkeletalMeshComponent* Mesh,class UAnimSequence* Animation,float Seconds);
};
