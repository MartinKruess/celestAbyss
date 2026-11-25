#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestCharacterWidget.generated.h"
class ACelestPlayerState;
class UTextBlock;
class UProgressBar;
class UButton;

UCLASS(Blueprintable)
class CELESTFRONTENDAPI_API UCelestCharacterWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    void BindState(ACelestPlayerState* State);
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual bool Detailed() const { return true; }
    virtual bool ShowSkills() const { return false; }
    UFUNCTION(BlueprintImplementableEvent, Category="Celest|Stats") void OnCharacterValuesChanged();
    UFUNCTION(BlueprintPure, Category="Celest|Stats") ACelestPlayerState* GetCharacterState() const;
private:
    TWeakObjectPtr<ACelestPlayerState> State;
    FDelegateHandle ChangeHandle;
    UPROPERTY(Transient, meta=(BindWidgetOptional)) TObjectPtr<UTextBlock> Title;
    UPROPERTY(Transient, meta=(BindWidgetOptional)) TObjectPtr<UTextBlock> HUDLevel;
    UPROPERTY(Transient, meta=(BindWidgetOptional)) TObjectPtr<class UImage> ClassEmblem;
    FString DisplayedClassKey;
    UPROPERTY(Transient, meta=(BindWidgetOptional)) TObjectPtr<UTextBlock> HPText;
    UPROPERTY(Transient, meta=(BindWidgetOptional)) TObjectPtr<UTextBlock> MPText;
    UPROPERTY(Transient, meta=(BindWidgetOptional)) TObjectPtr<UTextBlock> XPText;
    UPROPERTY(Transient, meta=(BindWidgetOptional)) TObjectPtr<UTextBlock> Values;
    UPROPERTY(Transient, meta=(BindWidgetOptional)) TObjectPtr<UProgressBar> HPBar;
    UPROPERTY(Transient, meta=(BindWidgetOptional)) TObjectPtr<UProgressBar> MPBar;
    UPROPERTY(Transient, meta=(BindWidgetOptional)) TObjectPtr<UProgressBar> XPBar;
    UPROPERTY(Transient, meta=(BindWidgetOptional)) TObjectPtr<UButton> CloseButton;
    UPROPERTY(Transient) TMap<FString, TObjectPtr<UTextBlock>> StatLabels;
    UPROPERTY(Transient) TArray<TObjectPtr<class UCelestBuffTooltip>> CompanionBuffTooltips;
    FTimerHandle CompanionBuffCountdown;
    void BuildStatusPanel();
    void RefreshStatusPanel();
    void Refresh();
    void BuildCompanionCards();
    void RefreshCompanionCards();
    void SelectCompanionCard(int32 Slot);
    UFUNCTION() void SelectFirstCompanion() { SelectCompanionCard(0); }
    UFUNCTION() void SelectSecondCompanion() { SelectCompanionCard(1); }
    UFUNCTION() void SelectThirdCompanion() { SelectCompanionCard(2); }
    UFUNCTION() void Close();
};
UCLASS(Blueprintable)
class CELESTFRONTENDAPI_API UCelestCharacterHUD : public UCelestCharacterWidget
{
    GENERATED_BODY()
protected:
    virtual bool Detailed() const override { return false; }
};
