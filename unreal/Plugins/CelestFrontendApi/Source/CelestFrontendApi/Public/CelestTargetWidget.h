#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestTargetWidget.generated.h"

UCLASS()
class CELESTFRONTENDAPI_API UCelestTargetWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    void BindTarget(class ACelestTrainingTarget* Target);
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeDestruct() override;
private:
    TWeakObjectPtr<class ACelestTrainingTarget> ObservedTarget;
    FDelegateHandle ChangedHandle;
    UPROPERTY(Transient) TObjectPtr<class UTextBlock> NameLabel;
    UPROPERTY(Transient) TObjectPtr<class UTextBlock> HealthLabel;
    UPROPERTY(Transient) TObjectPtr<class UProgressBar> HealthBar;
    void Refresh();
};
