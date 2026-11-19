#include "CelestMerchantWidget.h"
#include "CelestMerchant.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestItemIcons.h"
#include "CelestCompanionPortrait.h"
#include "CelestUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/Button.h"

void UCelestMerchantRow::NativeOnInitialized()
{
    Super::NativeOnInitialized();auto* Row=WidgetTree->ConstructWidget<UHorizontalBox>();WidgetTree->RootWidget=Row;
    auto* Size=WidgetTree->ConstructWidget<USizeBox>();Size->SetWidthOverride(40);Size->SetHeightOverride(40);Row->AddChildToHorizontalBox(Size)->SetPadding(FMargin(0,0,8,0));
    Icon=WidgetTree->ConstructWidget<UImage>();Size->AddChild(Icon);
    Label=WidgetTree->ConstructWidget<UTextBlock>();Label->SetFont(CelestUi::CompactFont(12));Label->SetColorAndOpacity(CelestUi::Ink());
    auto* TextPosition=Row->AddChildToHorizontalBox(Label);TextPosition->SetSize(FSlateChildSize(ESlateSizeRule::Fill));TextPosition->SetVerticalAlignment(VAlign_Center);
    auto Button=[&](const TCHAR* Caption){auto* B=WidgetTree->ConstructWidget<UButton>();B->SetStyle(CelestUi::Button(false));auto* T=WidgetTree->ConstructWidget<UTextBlock>();T->SetText(FText::FromString(Caption));T->SetFont(CelestUi::CompactFont(12));T->SetColorAndOpacity(CelestUi::Ink());B->AddChild(T);Row->AddChildToHorizontalBox(B)->SetPadding(FMargin(4,0));return B;};
    One=Button(TEXT("1 verkaufen"));All=Button(TEXT("Stapel verkaufen"));One->OnClicked.AddDynamic(this,&UCelestMerchantRow::SellOne);All->OnClicked.AddDynamic(this,&UCelestMerchantRow::SellAll);
}
void UCelestMerchantRow::Configure(const FCelestInventoryEntry& Entry,const FCelestItemDefinition& D,int32 Revision)
{
    Id=Entry.InstanceId;Count=Entry.Amount;ExpectedRevision=Revision;
    const bool Allowed=D.bSellable&&!D.bQuestItem&&D.SellPrice>0;
    Label->SetText(FText::FromString(FString::Printf(TEXT("%s × %d\n%s"),*D.Name,Count,Allowed?*FString::Printf(TEXT("%lld Gold / Stueck"),D.SellPrice):D.bQuestItem?TEXT("Questgegenstand · unverkaeuflich"):TEXT("Nicht verkaufbar"))));
    One->SetIsEnabled(Allowed);All->SetIsEnabled(Allowed);FSlateBrush Brush;
    if(CelestItemIconBrush(D.Thumbnail,Brush,D.ThumbnailRegion))Icon->SetBrush(Brush);else Icon->SetVisibility(ESlateVisibility::Collapsed);
}
void UCelestMerchantRow::SellOne(){if(auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer()))PC->ServerSellItem(Id,1,ExpectedRevision);}
void UCelestMerchantRow::SellAll(){if(auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer()))PC->ServerSellItem(Id,Count,ExpectedRevision);}
void UCelestMerchantWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    auto* Canvas=WidgetTree->ConstructWidget<UCanvasPanel>();Canvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);WidgetTree->RootWidget=Canvas;
    auto* Size=WidgetTree->ConstructWidget<USizeBox>();Size->SetWidthOverride(690);
    auto* Position=Canvas->AddChildToCanvas(Size);Position->SetAnchors(FAnchors(.5,.5));Position->SetAlignment({.5,.5});Position->SetAutoSize(true);
    auto* Panel=WidgetTree->ConstructWidget<UBorder>();Panel->SetBrush(CelestUi::Panel());Panel->SetPadding(FMargin(18));Size->AddChild(Panel);
    auto* Column=WidgetTree->ConstructWidget<UVerticalBox>();Panel->AddChild(Column);
    auto* Title=WidgetTree->ConstructWidget<UTextBlock>();Title->SetText(FText::FromString(TEXT("Testhaendler · Verkaufen")));Title->SetFont(CelestUi::HeadingFont(20));Title->SetColorAndOpacity(CelestUi::Ink());Column->AddChildToVerticalBox(Title)->SetPadding(FMargin(0,0,0,12));
    Gold=WidgetTree->ConstructWidget<UTextBlock>();Gold->SetFont(CelestUi::CompactFont(14));Gold->SetColorAndOpacity(CelestUi::Stamina());Column->AddChildToVerticalBox(Gold)->SetPadding(FMargin(0,0,0,10));
    auto* Buy=WidgetTree->ConstructWidget<UButton>();Buy->SetStyle(CelestUi::Button(false));
    auto* BuyText=WidgetTree->ConstructWidget<UTextBlock>();BuyText->SetText(FText::FromString(TEXT("Fleisch · 10 Gold · 1 kaufen")));
    BuyText->SetFont(CelestUi::CompactFont(14));BuyText->SetColorAndOpacity(CelestUi::Ink());Buy->AddChild(BuyText);
    Buy->OnClicked.AddDynamic(this,&UCelestMerchantWidget::BuyMeat);Column->AddChildToVerticalBox(Buy)->SetPadding(FMargin(0,0,0,10));
    auto* Height=WidgetTree->ConstructWidget<USizeBox>();Height->SetMaxDesiredHeight(480);Column->AddChildToVerticalBox(Height);
    auto* Scroll=WidgetTree->ConstructWidget<UScrollBox>();Height->AddChild(Scroll);Items=WidgetTree->ConstructWidget<UVerticalBox>();Scroll->AddChild(Items);
    auto* Button=WidgetTree->ConstructWidget<UButton>();Button->SetStyle(CelestUi::Button(false));auto* Caption=WidgetTree->ConstructWidget<UTextBlock>();Caption->SetText(FText::FromString(TEXT("Schliessen")));Caption->SetFont(CelestUi::CompactFont(14));Caption->SetColorAndOpacity(CelestUi::Ink());Button->AddChild(Caption);Button->OnClicked.AddDynamic(this,&UCelestMerchantWidget::Close);Column->AddChildToVerticalBox(Button)->SetPadding(FMargin(0,12,0,0));
}
void UCelestMerchantWidget::NativeTick(const FGeometry& Geometry,float Seconds)
{
    Super::NativeTick(Geometry,Seconds);auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer());const auto* S=PC?PC->GetPlayerState<ACelestPlayerState>():nullptr;
    if(!PC||!S||!S->bCharacterLoaded||S->Health.Current<=0||!PC->IsMerchantNearby()){Close();return;}
    const auto& Bag=S->Progress.Inventory;if(LastRevision==Bag.Revision)return;LastRevision=Bag.Revision;
    Gold->SetText(FText::FromString(FString::Printf(TEXT("Gold: %lld"),Bag.Gold)));Items->ClearChildren();
    auto Entries=Bag.Entries;Entries.Sort([](const auto& A,const auto& B){return A.Slot<B.Slot;});
    for(const auto& E:Entries)if(const auto* D=Bag.Definition(E.DefinitionId))
    {
        const auto* Pet=S->Progress.Companions.FindByPredicate([&](const auto& Entry){return Entry.Id==E.InstanceId;});
        const auto View=Pet?CelestCompanions::PortraitCard(*D,*Pet):*D;
        auto* Row=CreateWidget<UCelestMerchantRow>(PC);Row->Configure(E,View,Bag.Revision);Items->AddChildToVerticalBox(Row)->SetPadding(FMargin(0,3));
    }
    if(Entries.IsEmpty()){auto* Empty=WidgetTree->ConstructWidget<UTextBlock>();Empty->SetText(FText::FromString(TEXT("Dein Inventar ist leer.")));Empty->SetColorAndOpacity(CelestUi::Ink());Items->AddChildToVerticalBox(Empty);}
}
void UCelestMerchantWidget::Close(){if(auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer()))PC->CloseMerchant();}
void UCelestMerchantWidget::BuyMeat()
{if(auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer()))if(const auto* S=PC->GetPlayerState<ACelestPlayerState>())PC->ServerBuyPetMeat(1,S->Progress.Inventory.Revision);}
