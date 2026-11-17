#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestQuantityWidget.generated.h"

enum class ECelestQuantityAction : uint8 { Deposit, Withdraw, SplitInventory, SplitStorage };
UCLASS()
class CELESTFRONTENDAPI_API UCelestQuantityWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    void Configure(const FString& Id,ECelestQuantityAction Action,int32 Maximum,int32 Revision,int32 Slot,const FString& Name);
    void FocusAmount();
protected:
    virtual void NativeOnInitialized() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry&,const FKeyEvent&) override;
private:
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestInventorySliceTest;
#endif
    FString InstanceId;
    ECelestQuantityAction Operation=ECelestQuantityAction::Deposit;
    int32 Limit=1,ExpectedRevision=0,DestinationSlot=-1;
    UPROPERTY() TObjectPtr<class UTextBlock> TitleLabel;
    UPROPERTY() TObjectPtr<class UTextBlock> RangeLabel;
    UPROPERTY() TObjectPtr<class UTextBlock> ErrorLabel;
    UPROPERTY() TObjectPtr<class UEditableTextBox> Amount;
    UFUNCTION() void Confirm();
    UFUNCTION() void Cancel();
};
