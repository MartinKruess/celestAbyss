#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestPickupPromptWidget.generated.h"
UCLASS()
class CELESTFRONTENDAPI_API UCelestPickupPromptWidget : public UUserWidget
{
    GENERATED_BODY()
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry& Geometry, float Delta) override;
private:
    UPROPERTY(Transient) TObjectPtr<class UTextBlock> Label;
};
