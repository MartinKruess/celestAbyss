#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestCharacterCreationWidget.generated.h"
class UTexture2D;
class UCelestChoiceButton;
class UUniformGridPanel;
class UEditableTextBox;
class UButton;
class UTextBlock;
class UBorder;
DECLARE_MULTICAST_DELEGATE_TwoParams(FCelestCreationSubmitted, const FString&, const FString&);
DECLARE_MULTICAST_DELEGATE(FCelestCreationBack);

UCLASS(Blueprintable, meta=(DisplayName="Character Creation"))
class CELESTFRONTENDAPI_API UCelestCharacterCreationWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Race Icons") TObjectPtr<UTexture2D> HumanIcon;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Race Icons") TObjectPtr<UTexture2D> AuroraIcon;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Race Icons") TObjectPtr<UTexture2D> UmbraIcon;
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Navigation") TObjectPtr<UTexture2D> BackIcon;
    void Configure(const TArray<FString>& AllowedClasses, bool bEnabled, bool bHasCapacity = true);
    void ClearDraft();
    static FString ClassDisplayName(const FString& Key);
    FCelestCreationSubmitted Submitted;
    FCelestCreationBack Back;
protected:
    virtual void NativeOnInitialized() override;
private:
    void PickRace(const FString& Key);
    void PickClass(const FString& Key);
    void RefreshChoices();
    void RefreshDetails();
    UFUNCTION() void Submit();
    UFUNCTION() void GoBack();
    UFUNCTION() void NameChanged(const FText& Text);
    UPROPERTY(Transient) TArray<TObjectPtr<UCelestChoiceButton>> RaceButtons;
    UPROPERTY(Transient) TArray<TObjectPtr<UCelestChoiceButton>> ClassButtons;
    UPROPERTY(Transient) TObjectPtr<UUniformGridPanel> ClassGrid;
    UPROPERTY(Transient) TObjectPtr<UEditableTextBox> NameInput;
    UPROPERTY(Transient) TObjectPtr<UButton> SubmitButton;
    UPROPERTY(Transient) TObjectPtr<UButton> BackButton;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> ClassHint;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> DetailTitle;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> DetailRole;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> DetailDescription;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> DetailWeapon;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> PreviewHint;
    FString SelectedRace, SelectedClass;
    TArray<FString> Allowed;
    bool bInteractionEnabled = false;
    bool bCapacity = true;
};
