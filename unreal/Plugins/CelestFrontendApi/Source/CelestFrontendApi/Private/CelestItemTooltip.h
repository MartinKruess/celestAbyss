#pragma once
#include "CelestInventoryTypes.h"
#include "CelestUiStyle.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"

inline FText CelestItemInfo(const FCelestItemDefinition& Item,int32 Amount,const TCHAR* Help)
{
    FString Text=FString::Printf(TEXT("%s\nMenge: %d / %d\nAb Level %d"),*Item.Name,Amount,Item.StackLimit,Item.MinimumLevel);
    if(Item.bQuestItem)Text+=TEXT("\nQuestgegenstand");
    if(Item.Health>0)Text+=FString::Printf(TEXT("\nStellt %.0f Leben wieder her"),Item.Health);
    if(Item.Mana>0)Text+=FString::Printf(TEXT("\nStellt %.0f Mana wieder her"),Item.Mana);
    if(Item.CooldownSeconds>0)Text+=FString::Printf(TEXT("\nAbklingzeit: %.0f s"),Item.CooldownSeconds);
    Text+=Item.bSellable&&!Item.bQuestItem&&Item.SellPrice>0?FString::Printf(TEXT("\nVerkaufswert: %lld Gold / Stueck"),Item.SellPrice):TEXT("\nNicht verkaufbar");
    if(Help&&*Help)Text+=FString(TEXT("\n\n"))+Help;
    return FText::FromString(Text);
}
inline UWidget* MakeCelestItemInfoBox(UObject* Outer,const FText& Info)
{
    auto* Frame=NewObject<UBorder>(Outer);Frame->SetBrush(CelestUi::Panel());Frame->SetPadding(FMargin(12));Frame->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* Size=NewObject<USizeBox>(Frame);Size->SetMaxDesiredWidth(350);Frame->AddChild(Size);
    auto* Text=NewObject<UTextBlock>(Size);Text->SetText(Info);Text->SetFont(CelestUi::CompactFont(13));Text->SetColorAndOpacity(CelestUi::Ink());Text->SetWrapTextAt(326);Size->AddChild(Text);
    return Frame;
}
