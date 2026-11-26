#pragma once
#include "CoreMinimal.h"
#include "CelestInventoryWidget.h"
#include "CelestStorageWidget.generated.h"
UCLASS()
class CELESTFRONTENDAPI_API UCelestStorageWidget : public UCelestInventoryWidget
{
    GENERATED_BODY()
protected:
    virtual void NativeOnInitialized() override;
private:
    UFUNCTION() void Deposit();
    UFUNCTION() void Withdraw();
};
