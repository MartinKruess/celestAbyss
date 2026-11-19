#pragma once
#include "CelestInventoryTypes.h"
#include "CelestUiStyle.h"
#include "CelestItemIcons.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"

inline FString CelestItemDisplayName(const FCelestItemDefinition& Item)
{
    FString Name=Item.Name;
    if(Item.Key==TEXT("test-small-heal-potion")||Item.Key==TEXT("test-small-mana-potion"))Name.RemoveFromEnd(TEXT(" (Test)"));
    return Name;
}
inline FString CelestItemKind(const FCelestItemDefinition& Item,ECelestItemCategory Category)
{
    if(Item.bQuestItem)return TEXT("Questgegenstand");
    if(Item.Health>0||Item.Mana>0)return TEXT("Verbrauchsgegenstand");
    if(Item.Key.StartsWith(TEXT("pet-card-")))return TEXT("Begleiterkarte");
    if(Item.Key.StartsWith(TEXT("binding-stone-")))return TEXT("Zähmreagenz");
    return Category==ECelestItemCategory::Material?TEXT("Material"):Category==ECelestItemCategory::Equipment?TEXT("Ausrüstung"):TEXT("Gegenstand");
}
inline FString CelestItemDescription(const FCelestItemDefinition& Item)
{
    if(Item.Health>0)return TEXT("Ein Trank zur Wiederherstellung von Leben.");
    if(Item.Mana>0)return TEXT("Ein Trank zur Wiederherstellung von Mana.");
    if(Item.Key==TEXT("poison-mushroom"))return TEXT("Ein giftiger Pilz.");
    if(Item.Key==TEXT("iron-ore"))return TEXT("Unverarbeitetes Eisenerz.");
    if(Item.Key==TEXT("healing-herb"))return TEXT("Ein frisch gesammeltes Heilkraut.");
    if(Item.Key==TEXT("berries"))return TEXT("Frisch gesammelte Beeren.");
    if(Item.Key==TEXT("test-pet-meat"))return TEXT("Ein Stück Fleisch.");
    return {};
}
inline FString CelestItemEffect(const FCelestItemDefinition& Item)
{
    FString Effect;
    if(Item.Health>0)Effect+=FString::Printf(TEXT("Stellt %.0f Leben wieder her"),Item.Health);
    if(Item.Mana>0){if(!Effect.IsEmpty())Effect+=TEXT("\n");Effect+=FString::Printf(TEXT("Stellt %.0f Mana wieder her"),Item.Mana);}
    if(Item.CooldownSeconds>0){if(!Effect.IsEmpty())Effect+=TEXT("\n");Effect+=FString::Printf(TEXT("Abklingzeit: %.0f Sekunden"),Item.CooldownSeconds);}
    return Effect;
}
inline FString CelestItemSale(const FCelestItemDefinition& Item)
{
    return Item.bSellable&&!Item.bQuestItem&&Item.SellPrice>0
        ?FString::Printf(TEXT("%lld Gold"),Item.SellPrice):TEXT("Nicht verkaufbar");
}
inline FText CelestItemInfo(const FCelestItemDefinition& Item,int32 Amount,const TCHAR* Help)
{
    FString Text=FString::Printf(TEXT("%s\nMenge: %d"),*CelestItemDisplayName(Item),Amount);
    if(Item.MinimumLevel>1)Text+=FString::Printf(TEXT("\nVoraussetzung: Stufe %d"),Item.MinimumLevel);
    if(Item.bQuestItem)Text+=TEXT("\nQuestgegenstand");
    const FString Effect=CelestItemEffect(Item);if(!Effect.IsEmpty())Text+=TEXT("\n")+Effect;
    Text+=TEXT("\nVerkaufswert: ")+CelestItemSale(Item);
    if(Help&&*Help)Text+=FString(TEXT("\n\n"))+Help;
    return FText::FromString(Text);
}
inline UWidget* MakeCelestGoldCoin(UObject* Outer)
{
    auto* Size=NewObject<USizeBox>(Outer);Size->SetWidthOverride(16);Size->SetHeightOverride(16);
    Size->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* Rim=NewObject<UBorder>(Outer);Rim->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("D8A52C")),8,CelestUi::Color(TEXT("FFE8A0")),1));
    Rim->SetPadding(FMargin(3));Size->AddChild(Rim);
    auto* Face=NewObject<UBorder>(Outer);Face->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("EBC557")),5,CelestUi::Color(TEXT("A67919")),1));
    Face->SetPadding(FMargin(0));Rim->AddChild(Face);
    return Size;
}
inline UWidget* MakeCelestItemInfoBox(UObject* Outer,const FCelestItemDefinition& Item,int32 Amount,
    ECelestItemCategory Category,const TCHAR* Help,bool bDetailed=false,const FString& Identification=FString{},const FString& DescriptionOverride=FString{})
{
    auto* Frame=NewObject<UBorder>(Outer);
    if(bDetailed)Frame->SetBrushColor(FLinearColor::Transparent);else Frame->SetBrush(CelestUi::Panel());
    Frame->SetPadding(FMargin(14));Frame->SetVisibility(ESlateVisibility::HitTestInvisible);
    const float Width=bDetailed?352.f:282.f;
    auto* Size=NewObject<USizeBox>(Frame);Size->SetWidthOverride(Width);Frame->AddChild(Size);
    auto* Body=NewObject<UVerticalBox>(Frame);Size->AddChild(Body);
    auto AddText=[&](const FString& Text,int32 FontSize,FLinearColor Color,bool bBold=false)
    {
        auto* Label=NewObject<UTextBlock>(Frame);Label->SetText(FText::FromString(Text));
        Label->SetFont(CelestUi::CompactFont(FontSize,bBold));Label->SetColorAndOpacity(Color);Label->SetWrapTextAt(Width);
        Body->AddChildToVerticalBox(Label)->SetPadding(FMargin(0,0,0,6));return Label;
    };
    auto* Header=NewObject<UHorizontalBox>(Frame);Body->AddChildToVerticalBox(Header)->SetPadding(FMargin(0,0,28,10));
    FSlateBrush Icon;
    if(CelestItemIconBrush(Item.Thumbnail,Icon,Item.ThumbnailRegion))
    {
        auto* Image=NewObject<UImage>(Frame);Image->SetBrush(Icon);
        auto* IconSize=NewObject<USizeBox>(Frame);IconSize->SetWidthOverride(bDetailed?64:40);IconSize->SetHeightOverride(bDetailed?64:40);IconSize->AddChild(Image);
        Header->AddChildToHorizontalBox(IconSize)->SetPadding(FMargin(0,0,12,0));
    }
    auto* Name=NewObject<UTextBlock>(Frame);Name->SetText(FText::FromString(CelestItemDisplayName(Item)));
    Name->SetFont(CelestUi::HeadingFont(bDetailed?19:16));Name->SetColorAndOpacity(CelestUi::Accent());Name->SetAutoWrapText(true);
    auto* NameSlot=Header->AddChildToHorizontalBox(Name);NameSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));NameSlot->SetVerticalAlignment(VAlign_Center);
    AddText(Identification.IsEmpty()?CelestItemKind(Item,Category):Identification,12,CelestUi::Muted());
    auto* Summary=NewObject<UHorizontalBox>(Frame);Body->AddChildToVerticalBox(Summary)->SetPadding(FMargin(0,0,0,6));
    const bool CanSell=Item.bSellable&&!Item.bQuestItem&&Item.SellPrice>0;
    if(CanSell)Summary->AddChildToHorizontalBox(MakeCelestGoldCoin(Frame))->SetVerticalAlignment(VAlign_Center);
    auto* Price=NewObject<UTextBlock>(Frame);Price->SetText(FText::FromString(CanSell?FString::Printf(TEXT("%lld"),Item.SellPrice):TEXT("Nicht verkaufbar")));
    Price->SetFont(CelestUi::CompactFont(13));Price->SetColorAndOpacity(CanSell?CelestUi::Stamina():CelestUi::Muted());
    auto* PriceSlot=Summary->AddChildToHorizontalBox(Price);PriceSlot->SetPadding(FMargin(CanSell?5:0,0,16,0));PriceSlot->SetVerticalAlignment(VAlign_Center);
    auto* Quantity=NewObject<UTextBlock>(Frame,TEXT("ItemAmount"));Quantity->SetText(FText::FromString(FString::Printf(TEXT("Menge: %d"),Amount)));
    Quantity->SetFont(CelestUi::CompactFont(13));Quantity->SetColorAndOpacity(CelestUi::Ink());
    auto* QuantitySlot=Summary->AddChildToHorizontalBox(Quantity);QuantitySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));QuantitySlot->SetHorizontalAlignment(HAlign_Right);QuantitySlot->SetVerticalAlignment(VAlign_Center);
    if(Item.MinimumLevel>1)AddText(FString::Printf(TEXT("Voraussetzung: Stufe %d"),Item.MinimumLevel),13,CelestUi::Muted());
    auto Section=[&](const TCHAR* Title,const FString& Text)
    {if(!Text.IsEmpty()){AddText(Title,14,CelestUi::Accent(),true);AddText(Text,13,CelestUi::Ink());}};
    if(bDetailed)Section(TEXT("Beschreibung"),DescriptionOverride.IsEmpty()?CelestItemDescription(Item):DescriptionOverride);
    const FString Effect=CelestItemEffect(Item);
    if(bDetailed)Section(TEXT("Wirkung"),Effect);else if(!Effect.IsEmpty())AddText(Effect,13,CelestUi::Ink());
    if(Help&&*Help)Section(TEXT("Verwendung"),Help);
    return Frame;
}
inline void UpdateCelestItemAmount(UWidget* Info,int32 Amount)
{
    if(auto* Label=Info?FindObject<UTextBlock>(Info,TEXT("ItemAmount")):nullptr)
        Label->SetText(FText::FromString(FString::Printf(TEXT("Menge: %d"),Amount)));
}
