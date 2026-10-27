#include "CelestTargetWidget.h"
#include "CelestTrainingTarget.h"
#include "CelestUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"

void UCelestTargetWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    auto* Canvas=WidgetTree->ConstructWidget<UCanvasPanel>(); WidgetTree->RootWidget=Canvas;
    auto* Size=WidgetTree->ConstructWidget<USizeBox>(); Size->SetWidthOverride(320);
    auto* Anchor=Canvas->AddChildToCanvas(Size); Anchor->SetAnchors(FAnchors(.5f,0));
    Anchor->SetAlignment({.5f,0}); Anchor->SetPosition({0,24}); Anchor->SetAutoSize(true);
    auto* Panel=WidgetTree->ConstructWidget<UBorder>(); Panel->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("101F30")),8,CelestUi::Stamina()));
    Panel->SetPadding(FMargin(12,8)); Size->AddChild(Panel);
    auto* Column=WidgetTree->ConstructWidget<UVerticalBox>(); Panel->AddChild(Column);
    NameLabel=WidgetTree->ConstructWidget<UTextBlock>(); NameLabel->SetFont(CelestUi::HeadingFont(14));
    NameLabel->SetColorAndOpacity(CelestUi::Ink()); NameLabel->SetJustification(ETextJustify::Center);
    Column->AddChildToVerticalBox(NameLabel)->SetPadding(FMargin(0,0,0,6));
    auto* BarSize=WidgetTree->ConstructWidget<USizeBox>(); BarSize->SetHeightOverride(22); Column->AddChildToVerticalBox(BarSize);
    auto* Overlay=WidgetTree->ConstructWidget<UOverlay>(); BarSize->AddChild(Overlay);
    HealthBar=WidgetTree->ConstructWidget<UProgressBar>();
    FProgressBarStyle Style; Style.SetBackgroundImage(CelestUi::Rounded(CelestUi::Color(TEXT("07111C")),3,FLinearColor::Transparent,0));
    Style.SetFillImage(CelestUi::Rounded(FLinearColor::White,3,FLinearColor::Transparent,0)); HealthBar->SetWidgetStyle(Style);
    HealthBar->SetFillColorAndOpacity(CelestUi::Color(TEXT("BE3D53")));
    auto* BarSlot=Overlay->AddChildToOverlay(HealthBar); BarSlot->SetHorizontalAlignment(HAlign_Fill); BarSlot->SetVerticalAlignment(VAlign_Fill);
    HealthLabel=WidgetTree->ConstructWidget<UTextBlock>(); HealthLabel->SetFont(CelestUi::CompactFont(12)); HealthLabel->SetColorAndOpacity(CelestUi::Ink());
    auto* TextSlot=Overlay->AddChildToOverlay(HealthLabel); TextSlot->SetHorizontalAlignment(HAlign_Center); TextSlot->SetVerticalAlignment(VAlign_Center);
    Refresh();
}
void UCelestTargetWidget::BindTarget(ACelestTrainingTarget* Target)
{
    if(ObservedTarget.IsValid()) ObservedTarget->Changed.Remove(ChangedHandle);
    ObservedTarget=Target;
    if(Target) ChangedHandle=Target->Changed.AddUObject(this,&UCelestTargetWidget::Refresh);
    Refresh();
}
void UCelestTargetWidget::Refresh()
{
    auto* Target=ObservedTarget.Get();
    SetVisibility(Target?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    if(!Target || !HealthBar) return;
    NameLabel->SetText(FText::FromString(FString::Printf(TEXT("Trainingsziel %d"),Target->TargetNumber)));
    HealthBar->SetPercent(Target->Health/ACelestTrainingTarget::MaximumHealth);
    FNumberFormattingOptions Format; Format.SetMaximumFractionalDigits(0); Format.SetRoundingMode(ERoundingMode::ToNegativeInfinity);
    HealthLabel->SetText(FText::FromString(FText::AsNumber(Target->Health,&Format).ToString()+TEXT(" / ")+FText::AsNumber(ACelestTrainingTarget::MaximumHealth,&Format).ToString()));
}
void UCelestTargetWidget::NativeDestruct()
{
    if(ObservedTarget.IsValid()) ObservedTarget->Changed.Remove(ChangedHandle);
    Super::NativeDestruct();
}
