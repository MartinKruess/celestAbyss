#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestInventoryTypes.h"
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
    UPROPERTY(Transient) TArray<TObjectPtr<class UCelestItemSlotWidget>> ItemSlots;
    UPROPERTY(Transient) TObjectPtr<class UButton> AllButton;
    UPROPERTY(Transient) TObjectPtr<class UButton> EquipmentButton;
    UPROPERTY(Transient) TObjectPtr<class UButton> MaterialButton;
    UPROPERTY(Transient) TObjectPtr<class UBorder> EquipmentOutline;
    UPROPERTY(Transient) TObjectPtr<class UBorder> MaterialOutline;
    UPROPERTY(Transient) TObjectPtr<class UButton> CompactButton;
    bool bFiltered=false;
    ECelestItemCategory ActiveCategory=ECelestItemCategory::Other;
    void RefreshFooter();
    UFUNCTION() void ShowAll();
    UFUNCTION() void ToggleEquipment();
    UFUNCTION() void ToggleMaterials();
    UFUNCTION() void CompactInventory();
    UFUNCTION() void Close();
};
