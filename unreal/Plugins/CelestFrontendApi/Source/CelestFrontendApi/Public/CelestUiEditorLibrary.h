#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "CelestUiEditorLibrary.generated.h"

// Explicit editor operation: writes a designer-editable login template; never called at runtime.
UCLASS()
class CELESTFRONTENDAPI_API UCelestUiEditorLibrary : public UBlueprintFunctionLibrary
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintCallable, Category="Celest|Editor", meta=(DevelopmentOnly))
    static bool RebuildLoginTemplate(const FString& AssetPath);
    UFUNCTION(BlueprintCallable, Category="Celest|Editor", meta=(DevelopmentOnly))
    static bool BuildCharacterCreationTemplate();
    UFUNCTION(BlueprintCallable, Category="Celest|Editor", meta=(DevelopmentOnly))
    static bool RebuildCharacterHUDTemplate();
};
