#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestTargetWidget.generated.h"

UCLASS()
class CELESTFRONTENDAPI_API UCelestTargetWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    void BindTarget(class ACelestCreature* Target);
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry&,float Seconds) override;
private:
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestBuffStripTest;
#endif
    TWeakObjectPtr<class ACelestCreature> ObservedTarget;
    FDelegateHandle ChangedHandle;
    UPROPERTY(Transient) TObjectPtr<class UTextBlock> NameLabel;
    UPROPERTY(Transient) TObjectPtr<class UTextBlock> HealthLabel;
    UPROPERTY(Transient) TObjectPtr<class UProgressBar> HealthBar;
    UPROPERTY(Transient) TObjectPtr<class UWrapBox> DebuffRow;
    UPROPERTY(Transient) TArray<TObjectPtr<class UTextBlock>> DebuffTimes;
    UPROPERTY(Transient) TArray<TObjectPtr<class UCelestBuffTooltip>> DebuffCards;
    FString DebuffLayout;
    double NextDebuffRefresh=0;
    void Refresh();
    void RefreshDebuffs();
};
