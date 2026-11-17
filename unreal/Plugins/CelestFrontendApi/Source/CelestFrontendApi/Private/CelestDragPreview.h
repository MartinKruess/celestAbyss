#pragma once
#include "CelestUiStyle.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

// A drag image has no inventory binding, player state, tick or refresh lifecycle.
// Copy the source brush, including atlas UVs, and the source stack text exactly once.
inline USizeBox* MakeCelestDragPreview(UObject* Outer,const FSlateBrush& Brush,bool bHasIcon,const FText& Count,float Size=56)
{
    auto* Box=NewObject<USizeBox>(Outer);Box->SetWidthOverride(Size);Box->SetHeightOverride(Size);
    Box->SetVisibility(ESlateVisibility::HitTestInvisible);Box->SetRenderOpacity(.8f);
    auto* Frame=NewObject<UBorder>(Box);Frame->SetPadding(FMargin(5));
    Frame->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("142737")),4,CelestUi::Color(TEXT("3C5363"))));Box->AddChild(Frame);
    auto* Content=NewObject<UOverlay>(Frame);Frame->AddChild(Content);
    auto* Image=NewObject<UImage>(Content);Image->SetBrush(Brush);
    Image->SetVisibility(bHasIcon?ESlateVisibility::HitTestInvisible:ESlateVisibility::Collapsed);
    auto* Picture=Content->AddChildToOverlay(Image);Picture->SetHorizontalAlignment(HAlign_Fill);Picture->SetVerticalAlignment(VAlign_Fill);
    auto* Text=NewObject<UTextBlock>(Content);Text->SetText(Count);Text->SetFont(CelestUi::CompactFont(12,true));Text->SetColorAndOpacity(FLinearColor::White);
    auto* Number=Content->AddChildToOverlay(Text);Number->SetHorizontalAlignment(bHasIcon?HAlign_Right:HAlign_Center);Number->SetVerticalAlignment(bHasIcon?VAlign_Bottom:VAlign_Center);
    return Box;
}
