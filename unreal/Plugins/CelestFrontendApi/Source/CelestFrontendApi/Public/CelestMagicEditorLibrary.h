#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CelestMagicEditorLibrary.generated.h"
UCLASS()
class CELESTFRONTENDAPI_API UCelestMagicEditorLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable,Category="Celest|Editor",meta=(DevelopmentOnly)) static bool BuildMagicAssets();
};
