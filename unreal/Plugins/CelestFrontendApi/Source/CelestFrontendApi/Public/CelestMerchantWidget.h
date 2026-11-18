#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestMerchantWidget.generated.h"

UCLASS()
class CELESTFRONTENDAPI_API UCelestMerchantRow : public UUserWidget
{
    GENERATED_BODY()
public:
    void Configure(const struct FCelestInventoryEntry& Entry,const struct FCelestItemDefinition& Definition,int32 Revision);
protected:
    virtual void NativeOnInitialized() override;
private:
    FString Id;int32 Count=0,ExpectedRevision=0;
    UPROPERTY() TObjectPtr<class UTextBlock> Label;
    UPROPERTY() TObjectPtr<class UImage> Icon;
    UPROPERTY() TObjectPtr<class UButton> One;
    UPROPERTY() TObjectPtr<class UButton> All;
    UFUNCTION() void SellOne();
    UFUNCTION() void SellAll();
};
UCLASS()
class CELESTFRONTENDAPI_API UCelestMerchantWidget : public UUserWidget
{
    GENERATED_BODY()
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeTick(const FGeometry&,float Seconds) override;
private:
    UPROPERTY() TObjectPtr<class UVerticalBox> Items;
    UPROPERTY() TObjectPtr<class UTextBlock> Gold;
    int32 LastRevision=-1;
    UFUNCTION() void Close();
    UFUNCTION() void BuyMeat();
};
