#include "CelestItemSlotWidget.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestSkillTooltipWidget.h"
#include "CelestSlotLayout.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "InputCoreTypes.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Engine/Texture2D.h"
void UCelestItemSlotWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized(); SetVisibility(ESlateVisibility::Visible);
    auto* Box=MakeCelestSlot(WidgetTree,TEXT("ItemSlotFrame"),56); WidgetTree->RootWidget=Box;
    auto* Border=Cast<UBorder>(Box->GetChildAt(0)); auto* Overlay=Cast<UOverlay>(Border->GetChildAt(0));
    SkillIcon=WidgetTree->ConstructWidget<UImage>(); SkillIcon->SetVisibility(ESlateVisibility::Collapsed);
    auto* PictureSlot=Overlay->AddChildToOverlay(SkillIcon); PictureSlot->SetHorizontalAlignment(HAlign_Fill); PictureSlot->SetVerticalAlignment(VAlign_Fill);
    Label=WidgetTree->ConstructWidget<UTextBlock>(); Label->SetFont(CelestUi::CompactFont(12,true)); Label->SetColorAndOpacity(CelestUi::Experience());
    Label->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* Position=Overlay->AddChildToOverlay(Label); Position->SetHorizontalAlignment(HAlign_Center); Position->SetVerticalAlignment(VAlign_Center);
    KeyLabel=WidgetTree->ConstructWidget<UTextBlock>(); KeyLabel->SetFont(CelestUi::CompactFont(10)); KeyLabel->SetColorAndOpacity(CelestUi::Muted());
    KeyLabel->SetVisibility(ESlateVisibility::HitTestInvisible); Overlay->AddChildToOverlay(KeyLabel);
    Refresh();
}
void UCelestItemSlotWidget::Configure(int32 InBar,int32 InIndex,const FString& InKey,float Size)
{ if (auto* Box=Cast<USizeBox>(WidgetTree->RootWidget)) { Box->SetWidthOverride(Size); Box->SetHeightOverride(Size); } Bar=InBar; Index=InIndex; if (KeyLabel) KeyLabel->SetText(FText::FromString(InKey)); Refresh(); }
void UCelestItemSlotWidget::NativeConstruct()
{
    Super::NativeConstruct(); auto* PC=GetOwningPlayer(); State=PC ? PC->GetPlayerState<ACelestPlayerState>() : nullptr;
    if (State.IsValid()) Changed=State->StatsChanged.AddUObject(this,&UCelestItemSlotWidget::Refresh);
    Refresh();
}
void UCelestItemSlotWidget::NativeDestruct()
{ if (State.IsValid()) State->StatsChanged.Remove(Changed); Changed.Reset(); State.Reset(); Super::NativeDestruct(); }
void UCelestItemSlotWidget::Refresh()
{
    if (!Label) return;
    InstanceId.Reset(); SkillNumber=0;
    if (State.IsValid() && State->bCharacterLoaded)
    {
        const auto& Bag=State->Progress.Inventory;
        if (Bar==-1) { if (auto* Entry=Bag.Entries.FindByPredicate([&](const auto& E){return E.Slot==Index;})) InstanceId=Entry->InstanceId; }
        else if (Bar==0 && Bag.Toolbar.IsValidIndex(Index)) InstanceId=Bag.Toolbar[Index];
        if (Bar>=0) if (const auto* Binding=State->Progress.ToolbarSkills.FindByPredicate([this](const auto& B){return B.Bar==Bar && B.Index==Index;})) SkillNumber=Binding->Number;
    }
    Label->SetText(FText::FromString(InstanceId.IsEmpty() ? TEXT("") : TEXT("X")));
    if (SkillNumber>0)
    {
        const TCHAR* Path=SkillNumber%2?TEXT("/Game/UI/Icons/Skills/T_SkillPhysical.T_SkillPhysical"):TEXT("/Game/UI/Icons/Skills/T_SkillMagical.T_SkillMagical");
        SkillIcon->SetBrushFromTexture(LoadObject<UTexture2D>(nullptr,Path,nullptr,LOAD_NoWarn));
    }
    SkillIcon->SetVisibility(SkillNumber>0?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    const auto* BoundSkill=State.IsValid()?State->Skills.FindByPredicate([this](const auto& S){return S.Number==SkillNumber;}):nullptr;
    if (BoundSkill)
    {
        if (!SkillTooltip) SkillTooltip=CreateWidget<UCelestSkillTooltipWidget>(GetOwningPlayer());
        SkillTooltip->Configure(*BoundSkill,State->Progress.Level,State->Progress.Skillpoints,State->Skills);
        SetToolTip(SkillTooltip);
    }
    else
    {
        SetToolTip(nullptr);
        const FText Tooltip=InstanceId.IsEmpty()?FText::GetEmpty():FText::FromString(TEXT("Item X\nTestgegenstand · nicht stapelbar\nKeine Benutzungsfunktion"));
        if (!GetToolTipText().EqualTo(Tooltip)) SetToolTipText(Tooltip);
    }
}
FReply UCelestItemSlotWidget::NativeOnMouseButtonDown(const FGeometry&,const FPointerEvent& Event)
{
    if (InstanceId.IsEmpty() && SkillNumber==0) return FReply::Unhandled();
    if (Bar>=0 && State.IsValid() && State->Progress.ToolbarSettings.bIsLocked) return FReply::Handled();
    return UWidgetBlueprintLibrary::DetectDragIfPressed(Event,this,EKeys::LeftMouseButton).NativeReply;
}
void UCelestItemSlotWidget::NativeOnDragDetected(const FGeometry&,const FPointerEvent&,UDragDropOperation*& Operation)
{
    if ((InstanceId.IsEmpty() && SkillNumber==0) || (Bar>=0 && State.IsValid() && State->Progress.ToolbarSettings.bIsLocked)) return;
    auto* Drag=NewObject<UCelestItemDragOperation>(); Drag->InstanceId=InstanceId; Drag->SkillNumber=SkillNumber;
    Drag->SourceBar=Bar; Drag->SourceIndex=Index; Drag->SourceController=Cast<ACelestPlayerController>(GetOwningPlayer());
    if (Bar>=0 && Drag->SourceController.IsValid()) Drag->SourceController->BeginToolbarDrag();
    auto* Visual=CreateWidget<UCelestItemSlotWidget>(GetOwningPlayer()); Visual->TakeWidget();
    Visual->Label->SetText(FText::FromString(SkillNumber>0?TEXT(""):TEXT("X"))); Visual->SetRenderOpacity(.8f);
    if (SkillNumber>0) { Visual->SkillIcon->SetBrush(SkillIcon->GetBrush()); Visual->SkillIcon->SetVisibility(ESlateVisibility::HitTestInvisible); }
    Drag->DefaultDragVisual=Visual; Drag->Pivot=EDragPivot::CenterCenter; Operation=Drag;
}
bool UCelestItemSlotWidget::NativeOnDrop(const FGeometry&,const FDragDropEvent&,UDragDropOperation* Operation)
{
    auto* Drag=Cast<UCelestItemDragOperation>(Operation); auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer());
    if (!Drag || !PC) return false;
    // An invalid target consumes the drop but never clears the source.
    if (Bar>=0) { if (Drag->SkillNumber>0) PC->RequestToolbarSkill(Drag->SkillNumber,Bar,Index); else PC->RequestToolbarItem(Drag->InstanceId,Bar,Index); }
    return true;
}

void UCelestItemDragOperation::Drop_Implementation(const FPointerEvent& Event)
{ Super::Drop_Implementation(Event); if (SourceController.IsValid()) SourceController->EndToolbarDrag(); }
void UCelestItemDragOperation::DragCancelled_Implementation(const FPointerEvent& Event)
{ Super::DragCancelled_Implementation(Event); if (SourceController.IsValid()) SourceController->EndToolbarDrag(); }
void UCelestToolbarClearZone::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    auto* Area=WidgetTree->ConstructWidget<UBorder>(); Area->SetBrushColor(FLinearColor::Transparent); Area->SetPadding(FMargin(0)); WidgetTree->RootWidget=Area;
}
bool UCelestToolbarClearZone::NativeOnDrop(const FGeometry&,const FDragDropEvent&,UDragDropOperation* Operation)
{
    auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer()); return PC && PC->RequestRemoveToolbarBinding(Cast<UCelestItemDragOperation>(Operation));
}
