#pragma once
#include "CelestUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"

// Shared empty-slot layout for the toolbar and inventory.
inline USizeBox* MakeCelestSlot(UWidgetTree* Tree, FName Name, float Size, const FString& Key = TEXT(""))
{
    auto* Box = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), Name);
    Box->SetWidthOverride(Size); Box->SetHeightOverride(Size);
    auto* Border = Tree->ConstructWidget<UBorder>(); Border->SetPadding(FMargin(5));
    Border->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("142737")),4,CelestUi::Color(TEXT("3C5363")))); Box->AddChild(Border);
    auto* Content = Tree->ConstructWidget<UOverlay>(); Border->AddChild(Content);
    if (!Key.IsEmpty())
    {
        auto* Hint = Tree->ConstructWidget<UTextBlock>(); Hint->SetText(FText::FromString(Key));
        Hint->SetFont(CelestUi::CompactFont(10)); Hint->SetColorAndOpacity(CelestUi::Muted());
        auto* HintSlot = Content->AddChildToOverlay(Hint); HintSlot->SetHorizontalAlignment(HAlign_Left); HintSlot->SetVerticalAlignment(VAlign_Top);
    }
    return Box;
}
