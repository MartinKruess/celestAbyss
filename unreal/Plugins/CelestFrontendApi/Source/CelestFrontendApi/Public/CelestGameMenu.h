#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestGameMenu.generated.h"
class UTextBlock;

UCLASS()
class CELESTFRONTENDAPI_API UCelestGameMenu : public UUserWidget
{
    GENERATED_BODY()
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent) override;
private:
    void RefreshStatus();
    UFUNCTION() void Resume();
    UFUNCTION() void Characters();
    UFUNCTION() void Logout();
    UFUNCTION() void Quit();
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Status;
    FDelegateHandle FlowHandle;
};
