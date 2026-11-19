#pragma once
#include "CelestUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/HorizontalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "CelestBuffStrip.h"

// Shared by the editable HUD asset and the native fallback.
inline void BuildCelestCharacterHud(UWidgetTree* Tree)
{
    auto* Canvas = Tree->ConstructWidget<UCanvasPanel>(); Tree->RootWidget = Canvas;
    auto* Width = Tree->ConstructWidget<USizeBox>(); Width->SetWidthOverride(385);
    // Scale the whole HUD together, including pet cards and the attached badges.
    Width->SetRenderTransformPivot(FVector2D::ZeroVector);Width->SetRenderScale(FVector2D(.8f,.8f));
    auto* Anchor = Canvas->AddChildToCanvas(Width); Anchor->SetAutoSize(true); Anchor->SetPosition({24,24});
    auto* Panel = Tree->ConstructWidget<UBorder>(); Panel->SetPadding(FMargin(12,10));
    Panel->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("101F30")).CopyWithNewOpacity(.94f), 7, CelestUi::Color(TEXT("344D60"))));
    auto* HudColumn=Tree->ConstructWidget<UVerticalBox>();Width->AddChild(HudColumn);
    auto* Frame=Tree->ConstructWidget<UOverlay>();HudColumn->AddChildToVerticalBox(Frame);
    Frame->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    auto* PanelSlot=Frame->AddChildToOverlay(Panel); PanelSlot->SetHorizontalAlignment(HAlign_Fill); PanelSlot->SetVerticalAlignment(VAlign_Fill);
    auto* Column = Tree->ConstructWidget<UVerticalBox>(); Panel->AddChild(Column);
    auto* Title = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Title"));
    Title->SetFont(CelestUi::Font(14)); Title->SetColorAndOpacity(CelestUi::Ink());
    Title->SetText(FText::FromString(TEXT("Charakterwerte werden geladen …")));
    Column->AddChildToVerticalBox(Title)->SetPadding(FMargin(1,0,40,8));
    auto AddResource = [&](const TCHAR* BarName, const TCHAR* TextName, FLinearColor Color, float Height)
    {
        auto* Size = Tree->ConstructWidget<USizeBox>(); Size->SetHeightOverride(Height);
        Column->AddChildToVerticalBox(Size)->SetPadding(FMargin(0,0,0,4));
        auto* Overlay = Tree->ConstructWidget<UOverlay>(); Size->AddChild(Overlay);
        auto* Bar = Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), BarName);
        FProgressBarStyle Style;
        Style.SetBackgroundImage(CelestUi::Rounded(CelestUi::Color(TEXT("09131F")), 4, CelestUi::Color(TEXT("496277")), 1));
        Style.SetFillImage(CelestUi::Rounded(FLinearColor::White, 4, FLinearColor::Transparent,0));
        Bar->SetWidgetStyle(Style); Bar->SetFillColorAndOpacity(Color); Bar->SetPercent(0);
        auto* BarSlot = Overlay->AddChildToOverlay(Bar); BarSlot->SetHorizontalAlignment(HAlign_Fill); BarSlot->SetVerticalAlignment(VAlign_Fill);
        auto* Text = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TextName);
        Text->SetText(FText::FromString(TEXT("— / —"))); Text->SetFont(CelestUi::Font(11,true)); Text->SetColorAndOpacity(FLinearColor::White);
        Text->SetShadowColorAndOpacity(FLinearColor(0,0,0,.8f)); Text->SetShadowOffset({0,1});
        auto* TextSlot = Overlay->AddChildToOverlay(Text); TextSlot->SetHorizontalAlignment(HAlign_Center); TextSlot->SetVerticalAlignment(VAlign_Center);
    };
    AddResource(TEXT("HPBar"), TEXT("HPText"), CelestUi::Color(TEXT("BE3B4C")),24);
    AddResource(TEXT("MPBar"), TEXT("MPText"), CelestUi::Color(TEXT("3377C5")),22);
    auto* CompanionCards=Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(),TEXT("HudCompanionCards"));
    Column->AddChildToVerticalBox(CompanionCards)->SetPadding(FMargin(0,4,0,0));
    CompanionCards->SetVisibility(ESlateVisibility::Collapsed);
    auto* Badges=Tree->ConstructWidget<UCanvasPanel>();
    Badges->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* BadgeLayer=Frame->AddChildToOverlay(Badges); BadgeLayer->SetHorizontalAlignment(HAlign_Fill); BadgeLayer->SetVerticalAlignment(VAlign_Fill);
    auto* ClassIcon=Tree->ConstructWidget<UImage>(UImage::StaticClass(),TEXT("ClassEmblem"));
    ClassIcon->SetVisibility(ESlateVisibility::Hidden);
    auto* ClassSlot=Badges->AddChildToCanvas(ClassIcon); ClassSlot->SetAnchors(FAnchors(0,1)); ClassSlot->SetPosition({-20,-24}); ClassSlot->SetSize({48,48});
    auto* LevelFrame=Tree->ConstructWidget<UBorder>(); LevelFrame->SetPadding(FMargin(3));
    LevelFrame->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("09131F")),20,CelestUi::Color(TEXT("D8B77D")),1.2f));
    // Mirror the lower-left emblem center (4, bottom) at (right - 4, top).
    auto* LevelSlot=Badges->AddChildToCanvas(LevelFrame); LevelSlot->SetAnchors(FAnchors(1,0)); LevelSlot->SetPosition({-24,-20}); LevelSlot->SetSize({40,40});
    auto* Level=Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),TEXT("HUDLevel"));
    Level->SetFont(CelestUi::Font(18)); Level->SetColorAndOpacity(CelestUi::Ink()); Level->SetJustification(ETextJustify::Center);
    LevelFrame->SetHorizontalAlignment(HAlign_Center); LevelFrame->SetVerticalAlignment(VAlign_Center); LevelFrame->AddChild(Level);
    auto* Buffs=Tree->ConstructWidget<UCelestBuffStrip>(UCelestBuffStrip::StaticClass(),TEXT("ActiveBuffStrip"));
    HudColumn->AddChildToVerticalBox(Buffs)->SetPadding(FMargin(40,2,0,0));
    Canvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}
