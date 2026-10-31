#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestSkillsWidget.generated.h"

// Full-page skill browser. The authoritative catalog comes from the PlayerState.
UCLASS()
class CELESTFRONTENDAPI_API UCelestSkillsWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    void LearnConfirmed(int32 Number,int32 Rank);
    void BindState(class ACelestPlayerState* NewState);
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual void NativeTick(const FGeometry&,float) override;
    virtual void NativeDestruct() override;
private:
    TWeakObjectPtr<class ACelestPlayerState> State;
    FDelegateHandle Changed;
    int32 SelectedNumber = INDEX_NONE;
    int32 PendingAnimation=0, PendingRank=0;
    uint32 CatalogHash = 0;
    bool bHasCatalog = false;
    UPROPERTY(Transient) TObjectPtr<class UBorder> MainBackground;
    UPROPERTY(Transient) TObjectPtr<class UBorder> LeftWing;
    UPROPERTY(Transient) TObjectPtr<class UBorder> RightWing;
    UPROPERTY(Transient) TObjectPtr<class UCanvasPanelSlot> HeaderSlot;
    UPROPERTY(Transient) TObjectPtr<class UCanvasPanelSlot> TreeSlot;
    UPROPERTY(Transient) TObjectPtr<class UCanvasPanelSlot> DetailSlot;
    UPROPERTY(Transient) TObjectPtr<class UTextBlock> Points;
    UPROPERTY(Transient) TObjectPtr<class UTextBlock> Empty;
    UPROPERTY(Transient) TObjectPtr<class UTextBlock> DetailDescription;
    UPROPERTY(Transient) TObjectPtr<class UCelestSkillTooltipWidget> DetailTooltip;
    UPROPERTY(Transient) TObjectPtr<class UCanvasPanel> TreeCanvas;
    UPROPERTY(Transient) TObjectPtr<class UCelestSkillCanvas> PanCanvas;
    UPROPERTY(Transient) TObjectPtr<class UCelestSkillCanvas> LowerLeftCanvas;
    UPROPERTY(Transient) TObjectPtr<class UCelestSkillCanvas> LowerRightCanvas;
    UPROPERTY(Transient) TObjectPtr<class UCanvasPanelSlot> LowerLeftSlot;
    UPROPERTY(Transient) TObjectPtr<class UCanvasPanelSlot> LowerRightSlot;
    UPROPERTY(Transient) TArray<TObjectPtr<class UCelestSkillTreeLinks>> AllLinks;
    UPROPERTY(Transient) TObjectPtr<class UButton> LearnButton;
    UPROPERTY(Transient) TObjectPtr<class UTextBlock> LearnLabel;
    UPROPERTY(Transient) TObjectPtr<class UCelestSkillTreeLinks> Links;
    UPROPERTY(Transient) TArray<TObjectPtr<class UCelestSkillNodeWidget>> Nodes;
    UTextBlock* MakeText(const FString& Value, int32 Size = 14, bool Muted = false);
    void Refresh();
    void RebuildCards();
    void RefreshSelection();
    void ChooseNode(int32 Number);
    void LearnNode(int32 Number);
    UPROPERTY(Transient) TObjectPtr<class UButton> GrantButton;
    UPROPERTY(Transient) TObjectPtr<class UTextBlock> GrantLabel;
    UFUNCTION() void SelectGrant();
    UFUNCTION() void Learn();
    UFUNCTION() void Close();
};
