#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestFrontendWidget.generated.h"
class UWidgetSwitcher;
class UCelestCharacterSelectionWidget;
class UEditableTextBox;
class UButton;
class UTextBlock;
class UVerticalBox;
class UCelestCharacterCreationWidget;

UCLASS(Blueprintable)
class CELESTFRONTENDAPI_API UCelestFrontendWidget : public UUserWidget
{
    GENERATED_BODY()
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
private:
    void Refresh();
    void Selected(const FString& Id);
    UFUNCTION() void OpenCreation();
    void SubmitCreation(const FString& Name, const FString& ClassKey);
    void BackToSelection();
    void CreationCompleted(const FString& CharacterId);
    UFUNCTION() void Delete();
    UFUNCTION() void CancelDelete();
    UFUNCTION() void Enter();
    UFUNCTION() void Reload();
    UFUNCTION() void Logout();
    UPROPERTY(Transient) TObjectPtr<UWidgetSwitcher> Pages;
    UPROPERTY(Transient) TObjectPtr<UCelestCharacterSelectionWidget> Selection;
    UPROPERTY(Transient) TObjectPtr<UCelestCharacterCreationWidget> Creation;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Status;
    FString DeleteCandidate;
    FDelegateHandle FlowHandle;
    FDelegateHandle CreatedHandle;
    bool bCreating = false;
};
