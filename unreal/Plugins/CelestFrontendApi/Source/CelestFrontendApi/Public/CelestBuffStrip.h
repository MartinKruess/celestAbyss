#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestBuffStrip.generated.h"

UCLASS()
class CELESTFRONTENDAPI_API UCelestBuffStrip : public UUserWidget
{
    GENERATED_BODY()
public:
    void BindState(class ACelestPlayerState* NewState);
    static FString FormatRemaining(double Seconds);
    static class UTextBlock* AttachTooltip(class UWidgetTree& Tree, UWidget& Icon);
    static constexpr float IconSize=32;
    static constexpr float IconGap=6;
    static constexpr int32 Columns=8;
    static constexpr int32 MaximumIcons=16;
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeDestruct() override;
    virtual FReply NativeOnMouseButtonDown(const FGeometry&,const FPointerEvent&) override { return FReply::Handled(); }
    virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry&,const FPointerEvent&) override { return FReply::Handled(); }
private:
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestBuffStripTest;
#endif
    TWeakObjectPtr<class ACelestPlayerState> State;
    FDelegateHandle Changed;
    FTimerHandle CountdownTimer;
    TArray<int32> DisplayedOrder;
    UPROPERTY() TObjectPtr<class UWrapBox> Row;
    UPROPERTY() TMap<int32,TObjectPtr<class USizeBox>> Icons;
    UPROPERTY() TMap<int32,TObjectPtr<class UTextBlock>> Tooltips;
    void Refresh();
};
