#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestInventoryWidget.generated.h"

class ACelestPlayerState;
class UTextBlock;

// Eight-by-eight bag backed by the owning Dedicated player state.
UCLASS(Blueprintable)
class CELESTFRONTENDAPI_API UCelestInventoryWidget : public UUserWidget
{
    GENERATED_BODY()
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
private:
    UPROPERTY(Transient) TObjectPtr<UTextBlock> CapacityLabel;
    TWeakObjectPtr<ACelestPlayerState> State;
    FDelegateHandle Changed;
    void RefreshFooter();
    UFUNCTION() void Close();
};
