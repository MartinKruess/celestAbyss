#pragma once
#include "Blueprint/UserWidget.h"
#include "CelestPetNameWidget.generated.h"

UCLASS()
class UCelestPetNameWidget : public UUserWidget
{
    GENERATED_BODY()
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestInventorySliceTest;
#endif
public:
    void Configure(const FString& Id,const FString& Original);
    void ShowError(const FString& Message);
    void FocusName();
    bool IsForPet(const FString& Id) const { return PetId==Id; }
protected:
    virtual void NativeOnInitialized() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event) override;
private:
    UFUNCTION() void Confirm();
    UFUNCTION() void NameChanged(const FText& Text);
    UPROPERTY() TObjectPtr<class UEditableTextBox> NameInput;
    UPROPERTY() TObjectPtr<class UTextBlock> ErrorLabel;
    UPROPERTY() TObjectPtr<class UButton> ConfirmButton;
    FString PetId;
};
