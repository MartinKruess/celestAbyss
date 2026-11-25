#include "CelestBuffTooltip.h"
#include "CelestSkillIcons.h"
#include "CelestUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

namespace
{
constexpr float CardWidth = 320;

UTextBlock* MakeText(UWidgetTree& Tree, int32 Size, FLinearColor Color, bool bBold = false)
{
    auto* Text = Tree.ConstructWidget<UTextBlock>();
    Text->SetFont(CelestUi::CompactFont(Size, bBold));
    Text->SetColorAndOpacity(Color);
    return Text;
}

void SetTextIfChanged(UTextBlock& Widget, const FString& Text)
{
    if (Widget.GetText().ToString() != Text)
        Widget.SetText(FText::FromString(Text));
}
}

UCelestBuffTooltip* UCelestBuffTooltip::Attach(UWidgetTree& Tree, UWidget& Icon, int32 SkillNumber)
{
    auto* Tip = Tree.ConstructWidget<UCelestBuffTooltip>();
    Tip->SetPadding(FMargin(15));
    Tip->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("12161D")), 12, CelestUi::Color(TEXT("292E38"))));
    auto* Width = Tree.ConstructWidget<USizeBox>();
    Width->SetWidthOverride(CardWidth);
    Tip->AddChild(Width);
    auto* Card = Tree.ConstructWidget<UVerticalBox>();
    Width->AddChild(Card);
    auto* Header = Tree.ConstructWidget<UHorizontalBox>();
    Card->AddChildToVerticalBox(Header);

    auto* IconSize = Tree.ConstructWidget<USizeBox>();
    IconSize->SetWidthOverride(44);
    IconSize->SetHeightOverride(44);
    Header->AddChildToHorizontalBox(IconSize)->SetVerticalAlignment(VAlign_Center);
    auto* Frame = Tree.ConstructWidget<UBorder>();
    Frame->SetPadding(FMargin(2));
    Frame->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("0B1018")), 8, CelestUi::Color(TEXT("323946"))));
    IconSize->AddChild(Frame);
    auto* Art = Tree.ConstructWidget<UImage>();
    Art->SetBrushFromTexture(CelestSkillIcon(FMath::Abs(SkillNumber)));
    Frame->AddChild(Art);

    const auto Gold = CelestUi::Color(TEXT("FFDA83"));
    auto* Identity = Tree.ConstructWidget<UVerticalBox>();
    auto* IdentitySlot = Header->AddChildToHorizontalBox(Identity);
    IdentitySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    IdentitySlot->SetVerticalAlignment(VAlign_Center);
    IdentitySlot->SetPadding(FMargin(8, 0, 10, 0));
    Tip->Title = MakeText(Tree, 16, Gold, true);
    Tip->Title->SetWrapTextAt(188);
    Identity->AddChildToVerticalBox(Tip->Title);
    Tip->Category = MakeText(Tree, 12, CelestUi::Muted());
    Identity->AddChildToVerticalBox(Tip->Category)->SetPadding(FMargin(0, 2, 0, 0));
    Tip->Timer = MakeText(Tree, 14, Gold, true);
    Header->AddChildToHorizontalBox(Tip->Timer)->SetVerticalAlignment(VAlign_Center);

    auto* DividerSize = Tree.ConstructWidget<USizeBox>();
    DividerSize->SetHeightOverride(1);
    auto* DividerLine = Tree.ConstructWidget<UBorder>();
    DividerLine->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("685738")), 0, FLinearColor::Transparent, 0));
    DividerSize->AddChild(DividerLine);
    Card->AddChildToVerticalBox(DividerSize)->SetPadding(FMargin(0, 14, 0, 0));
    Tip->Divider = DividerSize;
    Tip->Description = MakeText(Tree, 13, CelestUi::Ink());
    // Slate must know the wrap width during its desired-size pass before it places the rows below.
    Tip->Description->SetWrapTextAt(CardWidth);
    Card->AddChildToVerticalBox(Tip->Description)->SetPadding(FMargin(0, 12, 0, 0));
    Tip->Rows = Tree.ConstructWidget<UVerticalBox>();
    Card->AddChildToVerticalBox(Tip->Rows)->SetPadding(FMargin(0, 8, 0, 0));
    Icon.SetToolTip(Tip);
    return Tip;
}

FString UCelestBuffTooltip::FormatRemaining(double Seconds)
{
    const int32 Total = FMath::CeilToInt(FMath::Clamp(Seconds, 0., double(MAX_int32 - 1)));
    return FString::Printf(TEXT("%02d:%02d"), Total / 60, Total % 60);
}

void UCelestBuffTooltip::Update(const FString& Name, const FString& Kind, const FString& Summary,
                                double Remaining, const TArray<TPair<FString,FString>>& Values)
{
    SetTextIfChanged(*Title, Name);
    SetTextIfChanged(*Category, Kind);
    SetTextIfChanged(*Timer, Remaining == MAX_dbl ? TEXT("∞") : FormatRemaining(Remaining));
    SetTextIfChanged(*Description, Summary);
    Description->SetVisibility(Summary.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    Rows->SetVisibility(Values.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    Divider->SetVisibility(Summary.IsEmpty() && Values.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
    if (Values == DisplayedValues)
        return;

    DisplayedValues = Values;
    Rows->ClearChildren();
    auto& Tree = *GetTypedOuter<UWidgetTree>();
    for (const auto& [Label, RawValue] : DisplayedValues)
    {
        const bool bPositive = RawValue.StartsWith(TEXT("+"));
        const bool bNegative = RawValue.StartsWith(TEXT("-")) || RawValue.StartsWith(TEXT("−"));
        const auto Color = bPositive ? CelestUi::Color(TEXT("83ECA0")) :
            bNegative ? CelestUi::Color(TEXT("FF8989")) : CelestUi::Ink();
        auto* Line = MakeText(Tree, 13, Color);
        Line->SetWrapTextAt(CardWidth);
        FString Value = RawValue;
        if (Value.StartsWith(TEXT("-")))
            Value[0] = TEXT('−');
        if (bPositive || bNegative)
            Line->SetText(FText::FromString(Value + TEXT(" ") + Label));
        else if (!Value.IsEmpty())
            Line->SetText(FText::FromString(Label + TEXT(" ") + Value));
        else
            Line->SetText(FText::FromString(Label));
        Rows->AddChildToVerticalBox(Line)->SetPadding(FMargin(0, 4, 0, 0));
    }
}
