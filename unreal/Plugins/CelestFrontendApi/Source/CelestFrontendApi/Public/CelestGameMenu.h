#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestGameMenu.generated.h"
class UTextBlock;
class UBorder;
class UButton;
class UHorizontalBox;
class UNativeWidgetHost;
class UScrollBox;
class UUniformGridPanel;
class UVerticalBox;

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
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestGameMenuLayoutTest;
#endif
    struct FTileIcon
    {
        TWeakObjectPtr<UNativeWidgetHost> Host;
        TArray<TArray<FVector2D>> Paths;
    };

    void RefreshStatus();
    void UpdateTileColumns(double PanelWidth);
    UFUNCTION() FEventReply OnBackdropMouseDown(FGeometry Geometry, const FPointerEvent& Event);
    UFUNCTION() void CloseMenu();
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
    UPROPERTY(Transient) TObjectPtr<UHorizontalBox> Footer;
    UPROPERTY(Transient) TObjectPtr<UVerticalBox> Sections;
    UPROPERTY(Transient) TArray<TObjectPtr<UUniformGridPanel>> TileGroups;
    UPROPERTY(Transient) TObjectPtr<UTextBlock> Status;
    FDelegateHandle FlowHandle;
    TArray<FTileIcon> TileIcons;
    int32 TileColumns=4;
    float SlideElapsed=0.f;
};
