#pragma once
#include "CoreMinimal.h"
#include "Components/Button.h"
#include "Components/Widget.h"
#include "CelestCloseButton.generated.h"

UCLASS()
class CELESTFRONTENDAPI_API UCelestCloseIcon : public UWidget
{
    GENERATED_BODY()
protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
};

// Shared window close action. The parent owns sizing and the close behavior.
UCLASS(meta=(DisplayName="Close Button"))
class CELESTFRONTENDAPI_API UCelestCloseButton : public UButton
{
    GENERATED_BODY()
protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
};
