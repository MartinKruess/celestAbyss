#include "CelestInventoryWidget.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestSlotLayout.h"
#include "CelestItemSlotWidget.h"
#include "CelestInventoryTypes.h"
#include "CelestCloseButton.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/ButtonSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Engine/Texture2D.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"

void UCelestInventoryWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized(); SetIsFocusable(true);
    SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    auto* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(); WidgetTree->RootWidget = Canvas;
    auto* Panel = WidgetTree->ConstructWidget<UBorder>(); Panel->SetBrush(CelestUi::Panel()); Panel->SetPadding(FMargin(16));
    auto* Anchor = Canvas->AddChildToCanvas(Panel); AnchorSlot=Anchor; Anchor->SetAnchors(FAnchors(1,.5f));
    Anchor->SetAlignment({1,.5f}); Anchor->SetPosition({-32,-24}); Anchor->SetAutoSize(true);
    auto* Column = WidgetTree->ConstructWidget<UVerticalBox>(); BodyColumn=Column; Panel->AddChild(Column);
    auto* Header = WidgetTree->ConstructWidget<UHorizontalBox>(); Column->AddChildToVerticalBox(Header)->SetPadding(FMargin(0,0,0,12));
    auto* Title = WidgetTree->ConstructWidget<UTextBlock>(); TitleLabel=Title; Title->SetText(FText::FromString(TEXT("Inventar")));
    Title->SetFont(CelestUi::EventFont(18)); Title->SetColorAndOpacity(CelestUi::Ink());
    auto* TitleSlot = Header->AddChildToHorizontalBox(Title); TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); TitleSlot->SetVerticalAlignment(VAlign_Center);
    auto* CloseSize = WidgetTree->ConstructWidget<USizeBox>(); CloseSize->SetWidthOverride(28); CloseSize->SetHeightOverride(28); Header->AddChildToHorizontalBox(CloseSize)->SetVerticalAlignment(VAlign_Center);
    auto* CloseButton = WidgetTree->ConstructWidget<UCelestCloseButton>(UCelestCloseButton::StaticClass(), TEXT("InventoryClose")); CloseSize->AddChild(CloseButton);
    WindowCloseButton=CloseButton;
    CloseButton->SetToolTipText(FText::FromString(TEXT("Inventar schließen (I)")));
    CloseButton->OnClicked.AddUniqueDynamic(this, &UCelestInventoryWidget::Close);
    auto* ControlRow=WidgetTree->ConstructWidget<UHorizontalBox>();
    Column->AddChildToVerticalBox(ControlRow)->SetPadding(FMargin(3,0,3,10));
    auto* Controls=WidgetTree->ConstructWidget<UHorizontalBox>();
    auto* ControlSlot=ControlRow->AddChildToHorizontalBox(Controls); ControlSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); ControlSlot->SetHorizontalAlignment(HAlign_Right); ControlSlot->SetVerticalAlignment(VAlign_Center);
    AllButton=WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("InventoryAllFilter"));
    AllButton->SetStyle(CelestUi::Button(false)); AllButton->SetToolTipText(FText::FromString(TEXT("Alle Gegenstände anzeigen.")));
    auto* AllText=WidgetTree->ConstructWidget<UTextBlock>(); AllText->SetText(FText::FromString(TEXT("ALL"))); AllText->SetFont(CelestUi::CompactFont(10,true)); AllText->SetColorAndOpacity(CelestUi::Ink());
    auto* AllTextSlot=Cast<UButtonSlot>(AllButton->AddChild(AllText)); AllTextSlot->SetPadding(FMargin(0)); AllTextSlot->SetHorizontalAlignment(HAlign_Center); AllTextSlot->SetVerticalAlignment(VAlign_Center);
    auto* AllFrame=WidgetTree->ConstructWidget<USizeBox>(); AllFrame->SetWidthOverride(28); AllFrame->SetHeightOverride(28); AllFrame->AddChild(AllButton);
    Controls->AddChildToHorizontalBox(AllFrame); AllButton->OnClicked.AddUniqueDynamic(this,&UCelestInventoryWidget::ShowAll);
    auto Action=[&](const TCHAR* Name,const TCHAR* IconPath,const TCHAR* Tooltip)
    {
        auto* Button=WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(),Name);
        auto Style=CelestUi::Button(false); Style.SetNormalPadding(FMargin(2)); Style.SetPressedPadding(FMargin(2,3,2,1));
        Button->SetStyle(Style); Button->SetToolTipText(FText::FromString(Tooltip));
        auto* Icon=WidgetTree->ConstructWidget<UImage>(); Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
        const bool Equipment=FString(Name)==TEXT("InventoryEquipmentFilter"), Material=FString(Name)==TEXT("InventoryMaterialFilter");
        const bool Filter=Equipment || Material;
        if(Filter) { Style.SetNormalPadding(FMargin(0)); Style.SetPressedPadding(FMargin(0)); Button->SetStyle(Style); }
        const TCHAR* Artwork=Equipment?TEXT("/Game/UI/Icons/ClassEmblems/T_Class_equipment.T_Class_equipment"):Material?TEXT("/Game/UI/Icons/ClassEmblems/T_Class_materials.T_Class_materials"):nullptr;
        auto* Texture=Artwork?LoadObject<UTexture2D>(nullptr,Artwork,nullptr,LOAD_NoWarn):nullptr;
        const bool HasArtwork=Texture!=nullptr;
        if(!Texture) Texture=LoadObject<UTexture2D>(nullptr,IconPath,nullptr,LOAD_NoWarn);
        Icon->SetBrushFromTexture(Texture); Icon->SetDesiredSizeOverride(HasArtwork?FVector2D(28,28):FVector2D(20,20)); Icon->SetColorAndOpacity(HasArtwork?FLinearColor::White:CelestUi::Ink());
        auto* Face=WidgetTree->ConstructWidget<UOverlay>();
        auto* ImageSlot=Face->AddChildToOverlay(Icon); ImageSlot->SetHorizontalAlignment(HasArtwork?HAlign_Fill:HAlign_Center); ImageSlot->SetVerticalAlignment(HasArtwork?VAlign_Fill:VAlign_Center);
        if(Filter)
        {
            // Draw the active outline over opaque artwork so it remains visible at zero padding.
            auto* Outline=WidgetTree->ConstructWidget<UBorder>(); Outline->SetPadding(FMargin(0));
            Outline->SetBrush(CelestUi::Rounded(FLinearColor::Transparent,6,CelestUi::Color(TEXT("D8B77D")),1.5f));
            Outline->SetVisibility(ESlateVisibility::Hidden);
            auto* OutlineSlot=Face->AddChildToOverlay(Outline); OutlineSlot->SetHorizontalAlignment(HAlign_Fill); OutlineSlot->SetVerticalAlignment(VAlign_Fill);
            if(Equipment) EquipmentOutline=Outline; else MaterialOutline=Outline;
        }
        auto* IconSlot=Cast<UButtonSlot>(Button->AddChild(Face)); IconSlot->SetPadding(FMargin(0)); IconSlot->SetHorizontalAlignment(HAlign_Fill); IconSlot->SetVerticalAlignment(VAlign_Fill);
        auto* Frame=WidgetTree->ConstructWidget<USizeBox>(); Frame->SetWidthOverride(28); Frame->SetHeightOverride(28); Frame->AddChild(Button);
        Controls->AddChildToHorizontalBox(Frame)->SetPadding(FMargin(6,0,0,0)); return Button;
    };
    EquipmentButton=Action(TEXT("InventoryEquipmentFilter"),TEXT("/Game/UI/Icons/T_LucideSwords.T_LucideSwords"),TEXT("Ausrüstung: Nur Ausrüstung anzeigen. Erneut klicken: alle Gegenstände."));
    EquipmentButton->OnClicked.AddUniqueDynamic(this,&UCelestInventoryWidget::ToggleEquipment);
    MaterialButton=Action(TEXT("InventoryMaterialFilter"),TEXT("/Game/UI/Icons/T_LucideLayers.T_LucideLayers"),TEXT("Materialien: Nur Crafting-Materialien anzeigen. Erneut klicken: alle Gegenstände."));
    MaterialButton->OnClicked.AddUniqueDynamic(this,&UCelestInventoryWidget::ToggleMaterials);
    CompactButton=Action(TEXT("InventoryCompact"),TEXT("/Game/UI/Icons/T_LucideArrowUpToLine.T_LucideArrowUpToLine"),TEXT("Aufräumen: Gleiche Items bis zur Stackgrenze zusammenführen und freie Plätze schließen. Schnellleisten folgen dem verbleibenden Stapel."));
    CompactButton->OnClicked.AddUniqueDynamic(this,&UCelestInventoryWidget::CompactInventory);
    auto* Grid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), TEXT("InventoryGrid"));
    Grid->SetSlotPadding(FMargin(3));
    Column->AddChildToVerticalBox(Grid);
    for (int32 Index = 0; Index < FCelestInventoryState::Capacity; ++Index)
    {
        auto* Cell = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),*FString::Printf(TEXT("InventorySlot_%02d"),Index));
        Cell->SetWidthOverride(56); Cell->SetHeightOverride(56);
        auto* ItemSlot=CreateWidget<UCelestItemSlotWidget>(GetOwningPlayer()); ItemSlot->TakeWidget(); ItemSlot->Configure(-1,Index); Cell->AddChild(ItemSlot); ItemSlots.Add(ItemSlot);
        Grid->AddChildToUniformGrid(Cell,Index / FCelestInventoryState::Columns,Index % FCelestInventoryState::Columns);
    }
    auto* DividerSize = WidgetTree->ConstructWidget<USizeBox>(); DividerSize->SetHeightOverride(1);
    Column->AddChildToVerticalBox(DividerSize)->SetPadding(FMargin(3,16,3,12));
    auto* Divider = WidgetTree->ConstructWidget<UBorder>(); Divider->SetPadding(FMargin(0));
    Divider->SetBrushColor(CelestUi::Color(TEXT("344D60"))); DividerSize->AddChild(Divider);
    auto* Footer = WidgetTree->ConstructWidget<UHorizontalBox>();
    Column->AddChildToVerticalBox(Footer)->SetPadding(FMargin(3,0));
    CapacityLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("InventoryCapacity"));
    CapacityLabel->SetFont(CelestUi::Font()); CapacityLabel->SetColorAndOpacity(CelestUi::Muted());
    auto* CountSlot = Footer->AddChildToHorizontalBox(CapacityLabel); CountSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    CountSlot->SetVerticalAlignment(VAlign_Center);
    auto* Currency = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("InventoryCurrency"));
    CurrencyLabel=Currency;
    Currency->SetText(FText::FromString(TEXT("Währung: 0"))); Currency->SetFont(CelestUi::Font());
    Currency->SetColorAndOpacity(CelestUi::Color(TEXT("D8B77D"))); Currency->SetJustification(ETextJustify::Right);
    Footer->AddChildToHorizontalBox(Currency)->SetVerticalAlignment(VAlign_Center);
    RefreshFooter();
}
void UCelestInventoryWidget::NativeConstruct()
{
    Super::NativeConstruct();
    auto* PC = GetOwningPlayer(); State = PC ? PC->GetPlayerState<ACelestPlayerState>() : nullptr;
    if (State.IsValid()) Changed = State->StatsChanged.AddUObject(this, &UCelestInventoryWidget::RefreshFooter);
    RefreshFooter();
}
void UCelestInventoryWidget::NativeDestruct()
{
    if (State.IsValid()) State->StatsChanged.Remove(Changed);
    Changed.Reset(); State.Reset(); Super::NativeDestruct();
}
void UCelestInventoryWidget::RefreshFooter()
{
    if (!CapacityLabel) return;
    const bool Ready=State.IsValid() && State->bCharacterLoaded;
    if(CurrencyLabel)CurrencyLabel->SetText(FText::FromString(FString::Printf(TEXT("Gold: %lld"),Ready?(bStorageMode?State->Progress.Inventory.StorageGold:State->Progress.Inventory.Gold):0LL)));
    CapacityLabel->SetText(FText::FromString(Ready
        ? FString::Printf(TEXT("%d / %d Plätze"),(bStorageMode?State->Progress.Inventory.StorageEntries:State->Progress.Inventory.Entries).Num(),FCelestInventoryState::Capacity)
        : TEXT("— / 64 Plätze")));
    TArray<int32> Visible;
    if (Ready) { auto View=State->Progress.Inventory;if(bStorageMode)View.Entries=View.StorageEntries;Visible=View.VisibleSlots(ActiveCategory,bFiltered); }
    for(int32 Index=0;Index<ItemSlots.Num();++Index)
        ItemSlots[Index]->Configure(bStorageMode?-2:-1,Visible.IsValidIndex(Index)?Visible[Index]:-1);
    auto FilterStyle=[](bool Active)
    {
        auto Style=CelestUi::Button(false);
        if(Active) Style.SetNormal(CelestUi::Rounded(CelestUi::Color(TEXT("28445B")),6,CelestUi::Color(TEXT("D8B77D")),1.5f));
        Style.SetNormalPadding(FMargin(0)); Style.SetPressedPadding(FMargin(0)); return Style;
    };
    AllButton->SetStyle(FilterStyle(!bFiltered));
    EquipmentButton->SetStyle(FilterStyle(bFiltered && ActiveCategory==ECelestItemCategory::Equipment));
    MaterialButton->SetStyle(FilterStyle(bFiltered && ActiveCategory==ECelestItemCategory::Material));
    EquipmentOutline->SetVisibility(bFiltered && ActiveCategory==ECelestItemCategory::Equipment?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden);
    MaterialOutline->SetVisibility(bFiltered && ActiveCategory==ECelestItemCategory::Material?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden);
    FCelestInventoryState Packed=Ready?State->Progress.Inventory:FCelestInventoryState();
    CompactButton->SetIsEnabled(Ready && (bStorageMode?Packed.CompactStorage():Packed.Compact()));
    AllButton->SetIsEnabled(Ready); EquipmentButton->SetIsEnabled(Ready); MaterialButton->SetIsEnabled(Ready);
}
void UCelestInventoryWidget::ShowAll()
{
    bFiltered=false; RefreshFooter();
}
void UCelestInventoryWidget::ToggleEquipment()
{
    bFiltered=!(bFiltered && ActiveCategory==ECelestItemCategory::Equipment);
    ActiveCategory=ECelestItemCategory::Equipment; RefreshFooter();
}
void UCelestInventoryWidget::ToggleMaterials()
{
    bFiltered=!(bFiltered && ActiveCategory==ECelestItemCategory::Material);
    ActiveCategory=ECelestItemCategory::Material; RefreshFooter();
}
void UCelestInventoryWidget::CompactInventory()
{
    if (auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer())) { if(bStorageMode)PC->ServerCompactStorage();else PC->ServerCompactInventory(); }
}
void UCelestInventoryWidget::Close()
{
    if (auto* PC = Cast<ACelestPlayerController>(GetOwningPlayer())) {if(bStorageMode)PC->CloseStorage();else PC->ToggleInventory();}
}

void UCelestInventoryWidget::SetStorageMode()
{
    bStorageMode=true;
    if(TitleLabel)TitleLabel->SetText(FText::FromString(TEXT("Lager")));
    if(WindowCloseButton)WindowCloseButton->SetToolTipText(FText::FromString(TEXT("Lager schließen")));
    if(CompactButton)CompactButton->SetToolTipText(FText::FromString(TEXT("Lager aufräumen: Gleiche Items bis zur Stackgrenze zusammenführen und freie Plätze schließen.")));
    if(AnchorSlot){AnchorSlot->SetAnchors(FAnchors(0,.5f));AnchorSlot->SetAlignment({0,.5f});AnchorSlot->SetPosition({32,-24});}
    RefreshFooter();
}
