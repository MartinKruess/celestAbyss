#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/DragDropOperation.h"
#include "CelestItemSlotWidget.generated.h"

enum class ECelestItemClickAction : uint8 { None, Use, OpenActions, DepositAll, WithdrawAll, DepositAmount, WithdrawAmount };

UCLASS()
class CELESTFRONTENDAPI_API UCelestItemDragOperation : public UDragDropOperation
{
    GENERATED_BODY()
public:
    UPROPERTY() FString InstanceId;
    UPROPERTY() int32 SkillNumber=0;
    int32 SourceBar=-1,SourceIndex=-1;
    TWeakObjectPtr<class ACelestPlayerController> SourceController;
    virtual void Drop_Implementation(const FPointerEvent&) override;
    virtual void DragCancelled_Implementation(const FPointerEvent&) override;
};
UCLASS()
class CELESTFRONTENDAPI_API UCelestItemSlotWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    // -2 = storage, -1 = inventory, 0 = F-row, 1 = number row.
    static constexpr int32 CompanionBar=-3;
    DECLARE_DELEGATE_OneParam(FCompanionSelected,int32);
    FCompanionSelected CompanionSelected;
    void SetCompanionHighlight(bool bSelected);
    void SetCompanionEditingEnabled(bool bEnabled) { bCompanionEditingEnabled=bEnabled; }
    void Configure(int32 InBar, int32 InIndex, const FString& InKey=TEXT(""),float Size=56);
    static ECelestItemClickAction ResolveItemClick(int32 SourceBar,bool bStorageOpen,bool bShift,bool bDoubleClick);
protected:
    virtual void NativeTick(const FGeometry& Geometry,float DeltaTime) override;
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeDestruct() override;
    virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
    virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry&,const FPointerEvent&) override;
    virtual FReply NativeOnMouseButtonUp(const FGeometry&,const FPointerEvent&) override;
    virtual void NativeOnDragDetected(const FGeometry& Geometry, const FPointerEvent& Event, UDragDropOperation*& Operation) override;
    virtual bool NativeOnDrop(const FGeometry& Geometry, const FDragDropEvent& Event, UDragDropOperation* Operation) override;
private:
#if WITH_DEV_AUTOMATION_TESTS
    friend class FCelestHunterEffectsTest;
    friend class FCelestProjectileSkillTest;
    friend class FCelestTargetingTest;
#endif
    void Refresh();
    void RefreshSkillCooldown();
    bool HandleItemClick(bool bShift,bool bDoubleClick);
    bool OpenItemActions(const FVector2D& ScreenPosition);
    void CloseItemActions();
    TWeakPtr<class IMenu> ItemActionMenu;
    FString ActionItemId;
    UPROPERTY(Transient) TObjectPtr<class UWidget> ItemActionInfo;
    bool bItemDragStarted=false,bShiftItemPress=false,bDragPreview=false;
    bool bCompanionCard=false;
    bool bCompanionEditingEnabled=true;
    int32 Bar=-1, Index=0;
    FString InstanceId;
    int32 SkillNumber=0;
    UPROPERTY(Transient) TObjectPtr<class UImage> SkillIcon;
    UPROPERTY(Transient) TObjectPtr<class UBorder> CooldownShade;
    UPROPERTY(Transient) TObjectPtr<class UTextBlock> CooldownLabel;
    UPROPERTY(Transient) TObjectPtr<class UProgressBar> CooldownProgress;
    UPROPERTY(Transient) TObjectPtr<class UTextBlock> Label;
    UPROPERTY(Transient) TObjectPtr<class UTextBlock> KeyLabel;
    UPROPERTY(Transient) TObjectPtr<class UCelestSkillTooltipWidget> SkillTooltip;
    TWeakObjectPtr<class ACelestPlayerState> State;
    FDelegateHandle Changed;
};

// A temporary bottom-layer drop target: only genuinely uncovered viewport space clears a binding.
UCLASS()
class CELESTFRONTENDAPI_API UCelestToolbarClearZone : public UUserWidget
{
    GENERATED_BODY()
protected:
    virtual void NativeOnInitialized() override;
    virtual bool NativeOnDrop(const FGeometry&,const FDragDropEvent&,UDragDropOperation*) override;
};
