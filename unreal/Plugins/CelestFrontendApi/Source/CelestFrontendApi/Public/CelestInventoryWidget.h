#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestInventoryTypes.h"
#include "CelestInventoryWidget.generated.h"

class ACelestPlayerState;
class UTextBlock;
class UVerticalBox;

// Eight-by-eight bag backed by the owning Dedicated player state.
UCLASS(Blueprintable)
class CELESTFRONTENDAPI_API UCelestInventoryWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    void SetStandaloneCompanionFormation(bool bStandalone);
    bool IsStandaloneCompanionFormation() const { return bStandaloneCompanionFormation; }
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
protected:
    void SetStorageMode();
    bool bStorageMode=false;
    bool bStandaloneCompanionFormation=false;
    UPROPERTY(Transient) TObjectPtr<class UBorder> InventoryPanel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> TitleLabel;
    UPROPERTY(Transient) TObjectPtr<class UCanvasPanelSlot> AnchorSlot;
    UPROPERTY(Transient) TObjectPtr<class UHorizontalBox> GoldCurrencyGroup;
    UPROPERTY(Transient) TObjectPtr<class UHorizontalBox> BronzeCurrencyGroup;
    UPROPERTY(Transient) TObjectPtr<class UCelestCloseButton> WindowCloseButton;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> CapacityLabel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> CurrencyLabel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> SilverLabel;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> BronzeLabel;
    TWeakObjectPtr<ACelestPlayerState> State;
    FDelegateHandle Changed;
    UPROPERTY(Transient) TArray<TObjectPtr<class UCelestItemSlotWidget>> ItemSlots;
    UPROPERTY(Transient) TArray<TObjectPtr<class UCelestItemSlotWidget>> FormationItems;
    UPROPERTY(Transient) TObjectPtr<class UButton> AllButton;
    UPROPERTY(Transient) TObjectPtr<class UButton> EquipmentButton;
    UPROPERTY(Transient) TObjectPtr<class UButton> MaterialButton;
    UPROPERTY(Transient) TObjectPtr<class UBorder> EquipmentOutline;
    UPROPERTY(Transient) TObjectPtr<class UBorder> MaterialOutline;
    UPROPERTY(Transient) TObjectPtr<class UButton> CompactButton;
    bool bFiltered=false;
    ECelestItemCategory ActiveCategory=ECelestItemCategory::Other;
    virtual void RefreshFooter();
    UFUNCTION() void ShowAll();
    UFUNCTION() void ToggleEquipment();
    UFUNCTION() void ToggleMaterials();
    UFUNCTION() void CompactInventory();
    UFUNCTION() void ToggleCompanions();
    UFUNCTION() void CloseCompanions();
    UFUNCTION() void ShowCompanionInfo();
    UFUNCTION() void ShowCompanionAttributes();
    UFUNCTION() void ShowCompanionAbilities();
    UFUNCTION() void ShowActiveCompanionAbilities();
    UFUNCTION() void ShowPassiveCompanionAbilities();
    void BuildCompanionDetails(UVerticalBox* Column);
    void SelectCompanionPage(int32 Index);
    void SelectCompanionAbilityPage(int32 Index);
    void SelectCompanionSlot(int32 Index);
    void RefreshCompanionDetails();
    int32 SelectedCompanionSlot=0;
    UFUNCTION() void Close();
};
