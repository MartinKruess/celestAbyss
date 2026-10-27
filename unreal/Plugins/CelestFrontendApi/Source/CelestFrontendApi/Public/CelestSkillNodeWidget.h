#pragma once
#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CelestSkills.h"
#include "CelestSkillNodeWidget.generated.h"

DECLARE_MULTICAST_DELEGATE_OneParam(FCelestSkillNodeChosen,int32);

// Reusable icon, frame, rank and label. No learning or stat mutation lives here.
UCLASS()
class CELESTFRONTENDAPI_API UCelestSkillNodeWidget : public UUserWidget
{
    GENERATED_BODY()
public:
    void Configure(const FCelestSkillSummary& Skill,int32 CharacterLevel);
    void UpdateTooltip(int32 CharacterLevel,int32 Points,const TArray<FCelestSkillSummary>& Catalog);
    void SetSelected(bool Selected);
    int32 Number=0;
    FCelestSkillNodeChosen Chosen;
    FCelestSkillNodeChosen LearnRequested;
protected:
    virtual void NativeOnInitialized() override;
    virtual void NativeConstruct() override;
    virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry&,const FPointerEvent&) override;
    virtual void NativeOnDragDetected(const FGeometry&,const FPointerEvent&,UDragDropOperation*&) override;
private:
    bool bSelected=false;
    bool bCanDrag=false;
    UPROPERTY(Transient) TObjectPtr<class UImage> Icon;
    UPROPERTY(Transient) TObjectPtr<class UTextBlock> RankLabel;
    UPROPERTY(Transient) TObjectPtr<class UTextBlock> LevelLabel;
    UPROPERTY(Transient) TObjectPtr<class UButton> NodeButton;
    UPROPERTY(Transient) TObjectPtr<class UMaterialInstanceDynamic> Glow;
    UPROPERTY(Transient) TObjectPtr<class UCelestSkillTooltipWidget> Tooltip;
    FReply DoubleClicked(const FGeometry&,const FPointerEvent&);
    UFUNCTION() void Clicked();
    UFUNCTION() void Hovered();
    UFUNCTION() void Unhovered();
};
