#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestQuantityWidget.generated.h"

enum class ECelestQuantityAction : uint8 { Deposit, Withdraw, SplitInventory, SplitStorage, DepositMoney, WithdrawMoney };
UCLASS()
class CELESTFRONTENDAPI_API UCelestQuantityWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    void Configure(const FString& Id,ECelestQuantityAction Action,int32 Maximum,int32 Revision,int32 Slot,const FString& Name);
    void ConfigureMoney(bool bDeposit,int64 Gold,int32 Silver,int32 Revision);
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
    int64 Limit=1;
    int32 SilverLimit=0,ExpectedRevision=0,DestinationSlot=-1;
    UPROPERTY() TObjectPtr<class UTextBlock> TitleLabel;
    UPROPERTY() TObjectPtr<class UTextBlock> RangeLabel;
    UPROPERTY() TObjectPtr<class UTextBlock> ErrorLabel;
    UPROPERTY() TObjectPtr<class UEditableTextBox> Amount;
    UPROPERTY() TObjectPtr<class UEditableTextBox> SilverAmount;
    UPROPERTY() TObjectPtr<class UTextBlock> GoldLabel;
    UPROPERTY() TObjectPtr<class UVerticalBox> SilverColumn;
    UFUNCTION() void Confirm();
    UFUNCTION() void Cancel();
};
