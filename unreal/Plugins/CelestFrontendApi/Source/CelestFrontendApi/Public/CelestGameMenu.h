#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestGameMenu.generated.h"
class UTextBlock;
class UBorder;
class UButton;
class UNativeWidgetHost;
class UScrollBox;

UCLASS()
class CELESTFRONTENDAPI_API UCelestGameMenu : public UUserWidget
{
    GENERATED_BODY()
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual void NativeTick(const FGeometry& Geometry,float DeltaTime) override;
    virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent) override;
private:
    struct FTileIcon
    {
        TWeakObjectPtr<UNativeWidgetHost> Host;
        TArray<TArray<FVector2D>> Paths;
    };

    void RefreshStatus();
    UFUNCTION() void Resume();
    UFUNCTION() void Characters();
    UFUNCTION() void Logout();
    UFUNCTION() void Quit();
    UFUNCTION() void OpenCharacter();
    UFUNCTION() void OpenInventory();
    UFUNCTION() void OpenSkills();
    UFUNCTION() void OpenCompanions();
    UPROPERTY(Transient) TObjectPtr<UBorder> Panel;
    UPROPERTY(Transient) TObjectPtr<UButton> CloseButton;
    UPROPERTY(Transient) TObjectPtr<UScrollBox> MenuScroll;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Status;
    FDelegateHandle FlowHandle;
    TArray<FTileIcon> TileIcons;
    float SlideElapsed=0.f;
};
