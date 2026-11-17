#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestDeathScreen.generated.h"

UCLASS()
class CELESTFRONTENDAPI_API UCelestDeathScreen : public UUserWidget
{
    GENERATED_BODY()
protected:
    virtual void NativeOnInitialized() override;
    UFUNCTION() void Revive();
};
