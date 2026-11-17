#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestActionButtonWidget.generated.h"

class UButton;
class UImage;
class UTexture2D;
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FCelestActionButtonClicked);

// A single shared shape for icon actions. No login/menu behavior belongs here.
UCLASS(Blueprintable, meta=(DisplayName="Action Button"))
class CELESTFRONTENDAPI_API UCelestActionButtonWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter=SetIcon, Category="Action Button")
    TObjectPtr<UTexture2D> Icon;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter=SetIconColor, Category="Action Button")
    FLinearColor IconColor = FLinearColor::White;
    UPROPERTY(EditAnywhere, BlueprintReadWrite, BlueprintSetter=SetButtonColor, Category="Action Button")
    FLinearColor ButtonColor = FLinearColor::Transparent;
    UPROPERTY(BlueprintAssignable, Category="Action Button") FCelestActionButtonClicked OnClicked;

    UFUNCTION(BlueprintSetter, Category="Action Button") void SetIcon(UTexture2D* Value);
    UFUNCTION(BlueprintSetter, Category="Action Button") void SetIconColor(FLinearColor Value);
    UFUNCTION(BlueprintSetter, Category="Action Button") void SetButtonColor(FLinearColor Value);
    virtual void SynchronizeProperties() override;
protected:
    virtual TSharedRef<SWidget> RebuildWidget() override;
#if WITH_EDITOR
    virtual const FText GetPaletteCategory() override;
#endif
private:
    UPROPERTY(Transient) TObjectPtr<UButton> ActionButton;
    UPROPERTY(Transient) TObjectPtr<UImage> ActionIcon;
    UFUNCTION() void Clicked();
    void ApplyAppearance();
};
