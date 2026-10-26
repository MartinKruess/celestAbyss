#include "CelestActionButtonWidget.h"
#include "CelestUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/SizeBoxSlot.h"

TSharedRef<SWidget> UCelestActionButtonWidget::RebuildWidget()
{
    if (!WidgetTree) WidgetTree = NewObject<UWidgetTree>(this, TEXT("WidgetTree"), RF_Transient);
    if (!ActionButton)
    {
        auto* Size = WidgetTree->ConstructWidget<USizeBox>();
        Size->SetWidthOverride(40); Size->SetHeightOverride(40); WidgetTree->RootWidget = Size;
        ActionButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("ActionButton"));
        auto* ButtonSlot = Cast<USizeBoxSlot>(Size->AddChild(ActionButton));
        ButtonSlot->SetHorizontalAlignment(HAlign_Center); ButtonSlot->SetVerticalAlignment(VAlign_Center);
        auto* IconSize = WidgetTree->ConstructWidget<USizeBox>();
        IconSize->SetWidthOverride(20); IconSize->SetHeightOverride(20); ActionButton->AddChild(IconSize);
        ActionIcon = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("ActionIcon"));
        ActionIcon->SetVisibility(ESlateVisibility::HitTestInvisible); IconSize->AddChild(ActionIcon);
        ActionButton->OnClicked.AddUniqueDynamic(this, &UCelestActionButtonWidget::Clicked);
    }
    ApplyAppearance();
    return Super::RebuildWidget();
}

void UCelestActionButtonWidget::ApplyAppearance()
{
    if (!ActionButton || !ActionIcon) return;
    auto Hover = ButtonColor.A > 0 ? ButtonColor : IconColor;
    auto Pressed = Hover;
    Hover.A = ButtonColor.A > 0 ? ButtonColor.A : 0.12f;
    Pressed.A = ButtonColor.A > 0 ? ButtonColor.A : 0.22f;
    if (ButtonColor.A > 0)
    {
        Hover.R = FMath::Lerp(Hover.R, 1.f, .12f); Hover.G = FMath::Lerp(Hover.G, 1.f, .12f); Hover.B = FMath::Lerp(Hover.B, 1.f, .12f);
        Pressed.R *= .8f; Pressed.G *= .8f; Pressed.B *= .8f;
    }
    FButtonStyle Style;
    Style.SetNormal(CelestUi::Rounded(ButtonColor, 3, FLinearColor::Transparent, 0));
    Style.SetHovered(CelestUi::Rounded(Hover, 3, IconColor.CopyWithNewOpacity(.4f), 1));
    Style.SetPressed(CelestUi::Rounded(Pressed, 3, IconColor.CopyWithNewOpacity(.65f), 1));
    Style.SetDisabled(CelestUi::Rounded(ButtonColor.CopyWithNewOpacity(ButtonColor.A * .4f), 3, FLinearColor::Transparent, 0));
    Style.SetNormalPadding(FMargin(10)); Style.SetPressedPadding(FMargin(10));
    ActionButton->SetStyle(Style); ActionButton->SetBackgroundColor(FLinearColor::White);
    ActionIcon->SetBrushFromTexture(Icon); ActionIcon->SetColorAndOpacity(IconColor);
}
void UCelestActionButtonWidget::SynchronizeProperties() { Super::SynchronizeProperties(); ApplyAppearance(); }
void UCelestActionButtonWidget::SetIcon(UTexture2D* Value) { Icon = Value; ApplyAppearance(); }
void UCelestActionButtonWidget::SetIconColor(FLinearColor Value) { IconColor = Value; ApplyAppearance(); }
void UCelestActionButtonWidget::SetButtonColor(FLinearColor Value) { ButtonColor = Value; ApplyAppearance(); }
void UCelestActionButtonWidget::Clicked() { if (GetIsEnabled()) OnClicked.Broadcast(); }
#if WITH_EDITOR
const FText UCelestActionButtonWidget::GetPaletteCategory() { return FText::FromString(TEXT("Celest UI")); }
#endif
