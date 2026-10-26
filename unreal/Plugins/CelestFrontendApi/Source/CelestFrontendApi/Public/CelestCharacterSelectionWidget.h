#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestFrontendTypes.h"
#include "CelestCharacterSelectionWidget.generated.h"
class UHorizontalBox;
class UTextBlock;
class UButton;
DECLARE_MULTICAST_DELEGATE_OneParam(FCelestRosterChoice, const FString&);
DECLARE_MULTICAST_DELEGATE(FCelestRosterAction);
UCLASS()
class CELESTFRONTENDAPI_API UCelestCharacterSelectionWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    void Configure(const TArray<FCelestCharacterSummary>& Characters, const FString& SelectedId,
        bool bReady, bool bCapacity, bool bConfirmDelete);
    FCelestRosterChoice Selected;
    FCelestRosterAction Enter, Create, Reload, Delete, CancelDelete, Logout;
protected:
    virtual void NativeOnInitialized() override;
private:
    void Pick(const FString& Key);
    UFUNCTION() void EnterClicked();
    UFUNCTION() void CreateClicked();
    UFUNCTION() void ReloadClicked();
    UFUNCTION() void DeleteClicked();
    UFUNCTION() void CancelClicked();
    UFUNCTION() void LogoutClicked();
    UPROPERTY(Transient) TObjectPtr<UHorizontalBox> Cards;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Empty;
    UPROPERTY(Transient) TObjectPtr<UButton> EnterButton;
    UPROPERTY(Transient) TObjectPtr<UButton> CreateButton;
    UPROPERTY(Transient) TObjectPtr<UButton> ReloadButton;
    UPROPERTY(Transient) TObjectPtr<UButton> DeleteButton;
    UPROPERTY(Transient) TObjectPtr<UButton> CancelButton;
    UPROPERTY(Transient) TObjectPtr<UButton> LogoutButton;
    TArray<FString> ValidIds;
    bool bEnabled = false;
};
