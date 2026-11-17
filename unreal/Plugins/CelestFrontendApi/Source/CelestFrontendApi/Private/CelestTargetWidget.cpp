#include "CelestTargetWidget.h"
#include "CelestCreature.h"
#include "CelestPlayerState.h"
#include "CelestSkillIcons.h"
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
#include "Components/WrapBox.h"
#include "Components/Image.h"
#include "GameFramework/GameStateBase.h"
#include "Engine/World.h"

void UCelestTargetWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    auto* Canvas=WidgetTree->ConstructWidget<UCanvasPanel>();Canvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);WidgetTree->RootWidget=Canvas;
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
    DebuffRow=WidgetTree->ConstructWidget<UWrapBox>();DebuffRow->SetInnerSlotPadding(FVector2D(4,4));DebuffRow->SetExplicitWrapSize(true);DebuffRow->SetWrapSize(296);
    Column->AddChildToVerticalBox(DebuffRow)->SetPadding(FMargin(0,5,0,0));
    Refresh();
}
void UCelestTargetWidget::BindTarget(ACelestCreature* Target)
{
    if(ObservedTarget.IsValid()) ObservedTarget->Changed.Remove(ChangedHandle);
    ObservedTarget=Target;DebuffLayout.Empty();if(DebuffRow)DebuffRow->ClearChildren();DebuffTimes.Reset();
    if(Target) ChangedHandle=Target->Changed.AddUObject(this,&UCelestTargetWidget::Refresh);
    Refresh();
}
void UCelestTargetWidget::Refresh()
{
    auto* Target=ObservedTarget.Get();
    SetVisibility(Target?ESlateVisibility::SelfHitTestInvisible:ESlateVisibility::Collapsed);
    if(!Target || !HealthBar) return;
    NameLabel->SetText(FText::FromString(FString::Printf(TEXT("Ziel %d · Level %d"),Target->TargetNumber,Target->Level)));
    HealthBar->SetPercent(Target->Health/Target->MaxHealth);
    FNumberFormattingOptions Format; Format.SetMaximumFractionalDigits(0); Format.SetRoundingMode(ERoundingMode::ToNegativeInfinity);
    HealthLabel->SetText(FText::FromString(FText::AsNumber(Target->Health,&Format).ToString()+TEXT(" / ")+FText::AsNumber(Target->MaxHealth,&Format).ToString()));
    RefreshDebuffs();
}
void UCelestTargetWidget::NativeTick(const FGeometry& Geometry,float Seconds)
{
    Super::NativeTick(Geometry,Seconds);NextDebuffRefresh-=Seconds;
    if(NextDebuffRefresh<=0){NextDebuffRefresh=.1;RefreshDebuffs();}
}
void UCelestTargetWidget::RefreshDebuffs()
{
    const auto* Target=ObservedTarget.Get();if(!Target||!DebuffRow)return;
    const double Now=GetWorld()->GetGameState()?GetWorld()->GetGameState()->GetServerWorldTimeSeconds():GetWorld()->GetTimeSeconds();
    TArray<const FCelestCreatureDebuff*> Sorted;
    for(const auto& D:Target->Debuffs)if(D.Until>Now)
    {
        auto* Existing=Sorted.FindByPredicate([&](const auto* V){return V->Number==D.Number&&V->SourceActor==D.SourceActor;});
        if(!Existing)Sorted.Add(&D);else if((*Existing)->Until<D.Until)*Existing=&D;
    }
    Sorted.Sort([](const auto& A,const auto& B){return A.Until!=B.Until?A.Until<B.Until:A.Number!=B.Number?A.Number<B.Number:A.SourceName<B.SourceName;});
    FString Layout;for(const auto* D:Sorted)Layout+=FString::Printf(TEXT("%d:%s:%.4f;"),D->Number,*D->SourceName,D->Until);
    if(Layout!=DebuffLayout)
    {
        DebuffLayout=Layout;DebuffRow->ClearChildren();DebuffTimes.Reset();
        for(const auto* D:Sorted)
        {
            auto* Size=WidgetTree->ConstructWidget<USizeBox>();Size->SetWidthOverride(32);Size->SetHeightOverride(36);
            auto* Frame=WidgetTree->ConstructWidget<UBorder>();
            const bool Own=GetOwningPlayer()&&D->Source==GetOwningPlayer()->GetPlayerState<ACelestPlayerState>();
            Frame->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("101F30")),3,Own?CelestUi::Experience():CelestUi::Muted()));Frame->SetPadding(FMargin(2));Size->AddChild(Frame);
            FString SkillName=FString::Printf(TEXT("Skill %d"),D->Number);
            if(const auto* State=GetOwningPlayer()?GetOwningPlayer()->GetPlayerState<ACelestPlayerState>():nullptr)
                if(const auto* S=State->Skills.FindByPredicate([&](const auto& V){return V.Number==D->Number;}))SkillName=S->Name;
            Frame->SetToolTipText(FText::FromString(SkillName+TEXT("\nQuelle: ")+D->SourceName));
            auto* Overlay=WidgetTree->ConstructWidget<UOverlay>();Frame->AddChild(Overlay);
            auto* Image=WidgetTree->ConstructWidget<UImage>();Image->SetBrushFromTexture(CelestSkillIcon(D->Number));
            Image->SetVisibility(ESlateVisibility::HitTestInvisible);auto* P=Overlay->AddChildToOverlay(Image);P->SetHorizontalAlignment(HAlign_Fill);P->SetVerticalAlignment(VAlign_Fill);
            auto* Text=WidgetTree->ConstructWidget<UTextBlock>();Text->SetFont(CelestUi::CompactFont(11,true));Text->SetShadowOffset({1,1});Text->SetShadowColorAndOpacity(FLinearColor::Black);Text->SetVisibility(ESlateVisibility::HitTestInvisible);
            auto* TimerSlot=Overlay->AddChildToOverlay(Text);TimerSlot->SetHorizontalAlignment(HAlign_Center);TimerSlot->SetVerticalAlignment(VAlign_Bottom);DebuffTimes.Add(Text);
            DebuffRow->AddChildToWrapBox(Size);
        }
    }
    for(int32 I=0;I<Sorted.Num()&&I<DebuffTimes.Num();++I)DebuffTimes[I]->SetText(FText::AsNumber(FMath::CeilToInt(Sorted[I]->Until-Now)));
    DebuffRow->SetVisibility(Sorted.IsEmpty()?ESlateVisibility::Collapsed:ESlateVisibility::SelfHitTestInvisible);
}
void UCelestTargetWidget::NativeDestruct()
{
    if(ObservedTarget.IsValid()) ObservedTarget->Changed.Remove(ChangedHandle);
    Super::NativeDestruct();
}
