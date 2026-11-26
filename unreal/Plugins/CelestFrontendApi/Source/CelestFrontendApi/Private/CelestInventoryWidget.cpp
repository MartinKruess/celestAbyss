#include "CelestInventoryWidget.h"
#include "CelestCompanionState.h"
#include "CelestCompanionActor.h"
#include "EngineUtils.h"
#include "CelestCombatDamage.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestSlotLayout.h"
#include "CelestItemSlotWidget.h"
#include "CelestInventoryTypes.h"
#include "CelestCloseButton.h"
#include "CelestGoldCoin.h"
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
#include "Components/ScrollBox.h"
#include "Components/ScaleBox.h"
#include "Components/ProgressBar.h"
#include "Components/WidgetSwitcher.h"

namespace
{
    UCelestCloseButton* AddWindowClose(UWidgetTree* Tree, UHorizontalBox* Header, FName Name)
    {
        auto* Frame = Tree->ConstructWidget<USizeBox>();
        Frame->SetWidthOverride(28);
        Frame->SetHeightOverride(28);
        Header->AddChildToHorizontalBox(Frame)->SetVerticalAlignment(VAlign_Center);
        auto* Button = Tree->ConstructWidget<UCelestCloseButton>(UCelestCloseButton::StaticClass(), Name);
        Frame->AddChild(Button);
        return Button;
    }

    FButtonStyle CompanionButtonStyle(bool bSelected)
    {
        auto Style = CelestUi::Button(false);
        Style.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
        if (bSelected)
        {
            const auto Brush = CelestUi::Rounded(CelestUi::Color(TEXT("28445B")), 6,
                CelestUi::Color(TEXT("D8B77D")), 1.5f);
            Style.SetNormal(Brush).SetHovered(Brush).SetPressed(Brush);
        }
        return Style;
    }

    void SelectCompanionTab(UWidgetTree* Tree, const TCHAR* SwitcherName, const TCHAR* TabPrefix, int32 Index)
    {
        auto* Pages = CastChecked<UWidgetSwitcher>(Tree->FindWidget(FName(SwitcherName)));
        Pages->SetActiveWidgetIndex(Index);
        for (int32 Tab = 0; Tab < Pages->GetNumWidgets(); ++Tab)
        {
            const FName Name(*FString::Printf(TEXT("%s%d"), TabPrefix, Tab));
            CastChecked<UButton>(Tree->FindWidget(Name))->SetStyle(CompanionButtonStyle(Tab == Index));
        }
    }
}

void UCelestInventoryWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized(); SetIsFocusable(true);
    SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    auto* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(); WidgetTree->RootWidget = Canvas;
    auto* WindowRow = WidgetTree->ConstructWidget<UHorizontalBox>();
    auto* Panel = WidgetTree->ConstructWidget<UBorder>(); Panel->SetBrush(CelestUi::Panel()); Panel->SetPadding(FMargin(16));
    InventoryPanel=Panel;
    auto* CompanionPanel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("InventoryCompanions"));
    CompanionPanel->SetBrush(CelestUi::Panel());
    CompanionPanel->SetPadding(FMargin(14));
    CompanionPanel->SetVisibility(ESlateVisibility::Collapsed);
    auto* CompanionWindowSlot = WindowRow->AddChildToHorizontalBox(CompanionPanel);
    CompanionWindowSlot->SetVerticalAlignment(VAlign_Bottom);
    CompanionWindowSlot->SetPadding(FMargin(0,0,8,0));
    WindowRow->AddChildToHorizontalBox(Panel);
    auto* WindowScale = WidgetTree->ConstructWidget<UScaleBox>();
    WindowScale->SetStretch(EStretch::UserSpecified);
    WindowScale->SetUserSpecifiedScale(.95f);
    WindowScale->AddChild(WindowRow);
    auto* Anchor = Canvas->AddChildToCanvas(WindowScale); AnchorSlot=Anchor; Anchor->SetAnchors(FAnchors(1,CelestUi::InventoryWindowTopAnchor));
    Anchor->SetAlignment({1,0}); Anchor->SetPosition({-32,0}); Anchor->SetAutoSize(true);
    auto* Column = WidgetTree->ConstructWidget<UVerticalBox>(); Panel->AddChild(Column);
    auto* Header = WidgetTree->ConstructWidget<UHorizontalBox>(); Column->AddChildToVerticalBox(Header)->SetPadding(FMargin(0,0,0,12));
    auto* Title = WidgetTree->ConstructWidget<UTextBlock>(); TitleLabel=Title; Title->SetText(FText::FromString(TEXT("Inventar")));
    Title->SetFont(CelestUi::EventFont(18)); Title->SetColorAndOpacity(CelestUi::Ink());
    auto* TitleSlot = Header->AddChildToHorizontalBox(Title); TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); TitleSlot->SetVerticalAlignment(VAlign_Center);
    auto* CloseButton = AddWindowClose(WidgetTree, Header, TEXT("InventoryClose"));
    WindowCloseButton=CloseButton;
    CloseButton->SetToolTipText(FText::FromString(TEXT("Inventar schließen (I)")));
    CloseButton->OnClicked.AddUniqueDynamic(this, &UCelestInventoryWidget::Close);
    auto* ControlRow=WidgetTree->ConstructWidget<UHorizontalBox>();
    Column->AddChildToVerticalBox(ControlRow)->SetPadding(FMargin(3,0,3,10));
    auto* Controls=WidgetTree->ConstructWidget<UHorizontalBox>();
    auto* ControlSlot=ControlRow->AddChildToHorizontalBox(Controls); ControlSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); ControlSlot->SetHorizontalAlignment(HAlign_Right); ControlSlot->SetVerticalAlignment(VAlign_Center);
    AllButton=WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("InventoryAllFilter"));
    AllButton->SetStyle(CelestUi::Button(false)); AllButton->SetToolTipText(FText::FromString(TEXT("Alle Gegenstände")));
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
    EquipmentButton=Action(TEXT("InventoryEquipmentFilter"),TEXT("/Game/UI/Icons/T_LucideSwords.T_LucideSwords"),TEXT("Ausrüstung"));
    EquipmentButton->OnClicked.AddUniqueDynamic(this,&UCelestInventoryWidget::ToggleEquipment);
    MaterialButton=Action(TEXT("InventoryMaterialFilter"),TEXT("/Game/UI/Icons/T_LucideLayers.T_LucideLayers"),TEXT("Materialien"));
    MaterialButton->OnClicked.AddUniqueDynamic(this,&UCelestInventoryWidget::ToggleMaterials);
    CompactButton=Action(TEXT("InventoryCompact"),TEXT("/Game/UI/Icons/T_LucideArrowUpToLine.T_LucideArrowUpToLine"),TEXT("Aufräumen"));
    CompactButton->OnClicked.AddUniqueDynamic(this,&UCelestInventoryWidget::CompactInventory);
    auto* BagRow = WidgetTree->ConstructWidget<UHorizontalBox>();
    Column->AddChildToVerticalBox(BagRow);
    auto* Actions = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InventorySideActions"));
    auto* ActionsSlot = BagRow->AddChildToHorizontalBox(Actions);
    ActionsSlot->SetVerticalAlignment(VAlign_Bottom);
    ActionsSlot->SetPadding(FMargin(3,0,6,3));
    const TCHAR* ActionNames[] = {TEXT("InventoryCompanionButton"),TEXT("InventoryProfessionButton"),
                                  TEXT("InventoryWorkshopButton"),TEXT("InventoryDeleteButton")};
    const TCHAR* ActionTips[] = {TEXT("Begleiter"),TEXT("Beruf und Herstellungsrezepte"),
                                 TEXT("Aufwerten, Verschmelzen und Stapel teilen"),TEXT("Gegenstände löschen")};
    for (int32 Index=0; Index<UE_ARRAY_COUNT(ActionNames); ++Index)
    {
        auto* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), ActionNames[Index]);
        auto Style = CelestUi::Button(false);
        Style.SetNormalPadding(FMargin(0));
        Style.SetPressedPadding(FMargin(0));
        Button->SetStyle(Style);
        Button->SetToolTipText(FText::FromString(ActionTips[Index]));
        auto* Frame = WidgetTree->ConstructWidget<USizeBox>();
        Frame->SetWidthOverride(28);
        Frame->SetHeightOverride(28);
        Frame->AddChild(Button);
        Actions->AddChildToVerticalBox(Frame)->SetPadding(FMargin(0,Index ? 5 : 0,0,0));
        if (Index==0)
        {
            if (auto* Emblem = LoadObject<UTexture2D>(nullptr,
                TEXT("/Game/UI/Icons/Inventory/T_InventoryBeast.T_InventoryBeast"),nullptr,LOAD_NoWarn))
            {
                auto* Icon = WidgetTree->ConstructWidget<UImage>();
                Icon->SetBrushFromTexture(Emblem);
                Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
                auto* IconSlot = Cast<UButtonSlot>(Button->AddChild(Icon));
                IconSlot->SetPadding(FMargin(1));
                IconSlot->SetHorizontalAlignment(HAlign_Fill);
                IconSlot->SetVerticalAlignment(VAlign_Fill);
            }
            Button->OnClicked.AddUniqueDynamic(this,&UCelestInventoryWidget::ToggleCompanions);
        }
        else
            Button->SetIsEnabled(false);

        if (Index==3)
        {
            auto* Icon = WidgetTree->ConstructWidget<UCanvasPanel>();
            Icon->SetVisibility(ESlateVisibility::HitTestInvisible);
            auto* IconSlot = Cast<UButtonSlot>(Button->AddChild(Icon));
            IconSlot->SetPadding(FMargin(0));
            IconSlot->SetHorizontalAlignment(HAlign_Fill);
            IconSlot->SetVerticalAlignment(VAlign_Fill);
            const auto Stroke = [&](FVector2D Position, FVector2D Size)
            {
                auto* Line = WidgetTree->ConstructWidget<UBorder>();
                Line->SetBrush(CelestUi::Rounded(CelestUi::Muted(),1,FLinearColor::Transparent,0));
                auto* LineSlot = Icon->AddChildToCanvas(Line);
                LineSlot->SetPosition(Position);
                LineSlot->SetSize(Size);
            };
            Stroke({7,8},{14,2});
            Stroke({11,5},{6,2});
            Stroke({9,11},{2,10});
            Stroke({17,11},{2,10});
            Stroke({9,20},{10,2});
        }
    }
    auto* Grid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), TEXT("InventoryGrid"));
    Grid->SetSlotPadding(FMargin(3));
    BagRow->AddChildToHorizontalBox(Grid);
    for (int32 Index = 0; Index < FCelestInventoryState::Capacity; ++Index)
    {
        auto* Cell = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),*FString::Printf(TEXT("InventorySlot_%02d"),Index));
        Cell->SetWidthOverride(56); Cell->SetHeightOverride(56);
        auto* ItemSlot=CreateWidget<UCelestItemSlotWidget>(GetOwningPlayer()); ItemSlot->TakeWidget(); ItemSlot->Configure(-1,Index); Cell->AddChild(ItemSlot); ItemSlots.Add(ItemSlot);
        Grid->AddChildToUniformGrid(Cell,Index / FCelestInventoryState::Columns,Index % FCelestInventoryState::Columns);
    }
    auto* CompanionBody = WidgetTree->ConstructWidget<UVerticalBox>();
    CompanionPanel->AddChild(CompanionBody);
    auto* CompanionHeader = WidgetTree->ConstructWidget<UHorizontalBox>();
    CompanionBody->AddChildToVerticalBox(CompanionHeader)->SetPadding(FMargin(0,0,0,10));
    auto* CompanionTitle = WidgetTree->ConstructWidget<UTextBlock>();
    CompanionTitle->SetText(FText::FromString(TEXT("Begleiterformation")));
    CompanionTitle->SetFont(CelestUi::EventFont(18));
    CompanionTitle->SetColorAndOpacity(CelestUi::Ink());
    auto* CompanionTitleSlot = CompanionHeader->AddChildToHorizontalBox(CompanionTitle);
    CompanionTitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    CompanionTitleSlot->SetVerticalAlignment(VAlign_Center);
    auto* CompanionClose = AddWindowClose(WidgetTree, CompanionHeader, TEXT("CompanionClose"));
    CompanionClose->SetToolTipText(FText::FromString(TEXT("Begleiterfenster schließen")));
    CompanionClose->OnClicked.AddUniqueDynamic(this,&UCelestInventoryWidget::CloseCompanions);
    auto* Formation = WidgetTree->ConstructWidget<UHorizontalBox>();
    CompanionBody->AddChildToVerticalBox(Formation);
    auto* CompanionSlots = WidgetTree->ConstructWidget<UVerticalBox>();
    Formation->AddChildToHorizontalBox(CompanionSlots)->SetPadding(FMargin(0,0,12,0));
    for (int32 Index=0; Index<CelestCompanions::FormationCapacity; ++Index)
    {
        auto* Item=CreateWidget<UCelestItemSlotWidget>(GetOwningPlayer());
        Item->TakeWidget();
        Item->Configure(UCelestItemSlotWidget::CompanionBar,Index,TEXT(""),64.);
        Item->CompanionSelected.BindUObject(this,&UCelestInventoryWidget::SelectCompanionSlot);
        FormationItems.Add(Item);
        auto* FormationSlot=CompanionSlots->AddChildToVerticalBox(Item);
        FormationSlot->SetHorizontalAlignment(HAlign_Left);
        FormationSlot->SetPadding(FMargin(0,Index ? 8 : 0,0,0));
    }
    auto* Extra=MakeCelestSlot(WidgetTree,TEXT("CompanionExtraSlot"),52.);
    auto* ExtraSlot=CompanionSlots->AddChildToVerticalBox(Extra);
    ExtraSlot->SetPadding(FMargin(0,16,0,0));
    ExtraSlot->SetHorizontalAlignment(HAlign_Center);
    auto* ExtraBorder=CastChecked<UBorder>(Extra->GetChildAt(0));
    auto* ExtraContent=CastChecked<UOverlay>(ExtraBorder->GetChildAt(0));
    auto* ExtraLabel=WidgetTree->ConstructWidget<UTextBlock>();
    ExtraLabel->SetText(FText::FromString(TEXT("Extra")));
    ExtraLabel->SetFont(CelestUi::CompactFont(10));
    ExtraLabel->SetColorAndOpacity(CelestUi::Muted());
    auto* ExtraLabelSlot=ExtraContent->AddChildToOverlay(ExtraLabel);
    ExtraLabelSlot->SetHorizontalAlignment(HAlign_Center);
    ExtraLabelSlot->SetVerticalAlignment(VAlign_Center);
    auto* DetailFrame = WidgetTree->ConstructWidget<USizeBox>();
    DetailFrame->SetWidthOverride(382);
    DetailFrame->SetHeightOverride(368);
    Formation->AddChildToHorizontalBox(DetailFrame);
    auto* DetailColumn = WidgetTree->ConstructWidget<UVerticalBox>();
    DetailFrame->AddChild(DetailColumn);
    BuildCompanionDetails(DetailColumn);
    RefreshCompanionDetails();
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
    auto AddCoinGroup=[&](UWidget* Icon,FName LabelName,const TCHAR* Name,const TCHAR* Color)
    {
        auto* Group=WidgetTree->ConstructWidget<UHorizontalBox>();
        Group->SetToolTipText(FText::FromString(Name));
        auto* GroupSlot=Footer->AddChildToHorizontalBox(Group);
        GroupSlot->SetPadding(FMargin(12,0,0,0));
        GroupSlot->SetVerticalAlignment(VAlign_Center);
        Group->AddChildToHorizontalBox(Icon)->SetVerticalAlignment(VAlign_Center);
        auto* Label=WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),LabelName);
        Label->SetFont(CelestUi::Font());
        Label->SetColorAndOpacity(CelestUi::Color(Color));
        auto* LabelSlot=Group->AddChildToHorizontalBox(Label);
        LabelSlot->SetPadding(FMargin(5,0,0,0));
        LabelSlot->SetVerticalAlignment(VAlign_Center);
        return TPair<UHorizontalBox*,UTextBlock*>(Group,Label);
    };
    auto Gold=AddCoinGroup(MakeCelestGoldCoin(this),TEXT("InventoryCurrency"),TEXT("Gold"),TEXT("D8B77D"));
    GoldCurrencyGroup=Gold.Key;
    CurrencyLabel=Gold.Value;
    SilverLabel=AddCoinGroup(MakeCelestCoin(this,TEXT("A2AEBC"),TEXT("EDF3FA"),TEXT("CCD5DF"),TEXT("768697")),
        TEXT("InventorySilver"),TEXT("Silber"),TEXT("CDD9E5")).Value;
    auto Bronze=AddCoinGroup(MakeCelestCoin(this,TEXT("A86C4A"),TEXT("F9C9A0"),TEXT("CF8860"),TEXT("784931")),
        TEXT("InventoryBronze"),TEXT("Bronze"),TEXT("E5A87D"));
    BronzeCurrencyGroup=Bronze.Key;
    BronzeLabel=Bronze.Value;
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
    if (auto* Panel=GetWidgetFromName(TEXT("InventoryCompanions"))) Panel->SetVisibility(ESlateVisibility::Collapsed);
    if (State.IsValid()) State->StatsChanged.Remove(Changed);
    Changed.Reset(); State.Reset(); Super::NativeDestruct();
}
void UCelestInventoryWidget::RefreshFooter()
{
    if (!CapacityLabel) return;
    const bool Ready=State.IsValid() && State->bCharacterLoaded;
    RefreshCompanionDetails();
    if (bStandaloneCompanionFormation) return;
    const auto* Wallet=Ready ? &State->Progress.Inventory : nullptr;
    const int64 Gold=Wallet ? (bStorageMode ? Wallet->StorageGold : Wallet->Gold) : 0;
    const int32 Bronze=Wallet ? Wallet->BronzeRemainder : 0;
    const int32 Silver=bStorageMode && Wallet ? Wallet->StorageSilver : Bronze/FCelestInventoryState::BronzePerSilver;
    CurrencyLabel->SetText(FText::FromString(FString::Printf(TEXT("%lld"),Gold)));
    SilverLabel->SetText(FText::AsNumber(Silver));
    BronzeLabel->SetText(FText::AsNumber(Bronze%FCelestInventoryState::BronzePerSilver));
    CapacityLabel->SetText(FText::FromString(Ready
        ? FString::Printf(TEXT("%d / %d"),(bStorageMode?State->Progress.Inventory.StorageEntries:State->Progress.Inventory.Entries).Num(),FCelestInventoryState::Capacity)
        : TEXT("— / 64")));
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
void UCelestInventoryWidget::ToggleCompanions()
{
    if (bStorageMode)
        return;
    if (auto* Panel=GetWidgetFromName(TEXT("InventoryCompanions")))
        Panel->SetVisibility(Panel->GetVisibility()==ESlateVisibility::Collapsed
            ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}
void UCelestInventoryWidget::SetStandaloneCompanionFormation(bool bStandalone)
{
    if (bStorageMode) return;
    auto* Panel=GetWidgetFromName(TEXT("InventoryCompanions"));
    if (bStandaloneCompanionFormation!=bStandalone)
    {
        bStandaloneCompanionFormation=bStandalone;
        InventoryPanel->SetVisibility(bStandalone ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
        CastChecked<UHorizontalBoxSlot>(Panel->Slot)->SetPadding(FMargin(0,0,bStandalone ? 0 : 8,0));
        for (const auto& Item : FormationItems) Item->SetCompanionEditingEnabled(!bStandalone);
        RefreshFooter();
    }
    if (bStandalone) Panel->SetVisibility(ESlateVisibility::Visible);
}

void UCelestInventoryWidget::CloseCompanions()
{
    if (bStandaloneCompanionFormation)
    {
        if (auto* PC=GetOwningPlayer<ACelestPlayerController>()) PC->CloseCompanionFormation();
        return;
    }
    if (auto* Panel=GetWidgetFromName(TEXT("InventoryCompanions")))
        Panel->SetVisibility(ESlateVisibility::Collapsed);
}
void UCelestInventoryWidget::ShowCompanionInfo() { SelectCompanionPage(0); }
void UCelestInventoryWidget::ShowCompanionAttributes() { SelectCompanionPage(1); }
void UCelestInventoryWidget::ShowCompanionAbilities() { SelectCompanionPage(2); }
void UCelestInventoryWidget::ShowActiveCompanionAbilities() { SelectCompanionAbilityPage(0); }
void UCelestInventoryWidget::ShowPassiveCompanionAbilities() { SelectCompanionAbilityPage(1); }

void UCelestInventoryWidget::BuildCompanionDetails(UVerticalBox* Column)
{
    const auto Text = [this](const TCHAR* Value, int32 Size, bool bHeading = false, FName Name = NAME_None)
    {
        auto* Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
        Label->SetText(FText::FromString(Value));
        Label->SetFont(CelestUi::CompactFont(Size, bHeading));
        Label->SetColorAndOpacity(bHeading ? CelestUi::Ink() : CelestUi::Muted());
        Label->SetAutoWrapText(true);
        return Label;
    };

    auto* Tabs = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("CompanionTabRow"));
    Column->AddChildToVerticalBox(Tabs)->SetPadding(FMargin(0,0,0,6));
    const auto Tab = [this, &Text](UHorizontalBox* Row, FName Name, const TCHAR* Title)
    {
        auto* Button = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name);
        auto* Label = Text(Title, 13, true);
        Label->SetAutoWrapText(false);
        auto* Content = CastChecked<UButtonSlot>(Button->AddChild(Label));
        Content->SetPadding(FMargin(6,4));
        Content->SetHorizontalAlignment(HAlign_Center);
        Content->SetVerticalAlignment(VAlign_Center);
        auto* TabSlot = Row->AddChildToHorizontalBox(Button);
        TabSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        TabSlot->SetPadding(FMargin(2,0));
        return Button;
    };
    Tab(Tabs, TEXT("CompanionTab0"), TEXT("Info"))->OnClicked.AddDynamic(this, &UCelestInventoryWidget::ShowCompanionInfo);
    Tab(Tabs, TEXT("CompanionTab1"), TEXT("Attribute"))->OnClicked.AddDynamic(this, &UCelestInventoryWidget::ShowCompanionAttributes);
    Tab(Tabs, TEXT("CompanionTab2"), TEXT("Fähigkeiten"))->OnClicked.AddDynamic(this, &UCelestInventoryWidget::ShowCompanionAbilities);

    auto* Details = WidgetTree->ConstructWidget<UBorder>();
    Details->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("152A3A")),6,CelestUi::Color(TEXT("344D60"))));
    Details->SetPadding(FMargin(10,9));
    Column->AddChildToVerticalBox(Details)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* ContentColumn = WidgetTree->ConstructWidget<UVerticalBox>();
    Details->AddChild(ContentColumn);
    ContentColumn->AddChildToVerticalBox(Text(TEXT(""), 13, false, TEXT("InventoryCompanionEmpty")));
    auto* Profile = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("InventoryCompanionProfile"));
    ContentColumn->AddChildToVerticalBox(Profile)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

    auto* Pages = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(), TEXT("CompanionPages"));
    Profile->AddChildToVerticalBox(Pages)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    const auto Page = [this, Pages]()
    {
        auto* Body = WidgetTree->ConstructWidget<UVerticalBox>();
        Pages->AddChild(Body);
        return Body;
    };
    const auto Scroll = [this](UVerticalBox* Parent)
    {
        auto* List = WidgetTree->ConstructWidget<UScrollBox>();
        Parent->AddChildToVerticalBox(List)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        return List;
    };
    auto* Info = Page();
    auto* InfoList = Scroll(Info);
    InfoList->AddChild(Text(TEXT(""),16,true,TEXT("CompanionName")));
    auto* Summary = WidgetTree->ConstructWidget<UVerticalBox>();
    InfoList->AddChild(Summary);
    const auto AddProgress = [&](const TCHAR* Label, const TCHAR* Name, FLinearColor Color)
    {
        Summary->AddChildToVerticalBox(Text(TEXT(""),13,false,Label))->SetPadding(FMargin(0,5,0,2));
        auto* Track = WidgetTree->ConstructWidget<USizeBox>();
        Track->SetHeightOverride(9);
        Summary->AddChildToVerticalBox(Track)->SetPadding(FMargin(0,0,0,5));
        auto* Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), Name);
        FProgressBarStyle Style;
        Style.SetBackgroundImage(CelestUi::Rounded(CelestUi::Color(TEXT("09131F")),4,CelestUi::Color(TEXT("496277")),1));
        Style.SetFillImage(CelestUi::Rounded(FLinearColor::White,4,FLinearColor::Transparent,0));
        Bar->SetWidgetStyle(Style);
        Bar->SetFillColorAndOpacity(Color);
        Track->AddChild(Bar);
    };
    Summary->AddChildToVerticalBox(Text(TEXT(""),13,true,TEXT("CompanionLevel")));
    Summary->AddChildToVerticalBox(Text(TEXT(""),13,false,TEXT("CompanionIdentification")));
    AddProgress(TEXT("CompanionExperienceLabel"),TEXT("CompanionExperienceBar"),CelestUi::Experience());
    AddProgress(TEXT("CompanionTrustLabel"),TEXT("CompanionTrustBar"),CelestUi::Color(TEXT("D8B77D")));
    Summary->AddChildToVerticalBox(Text(TEXT(""),13,false,TEXT("CompanionInfo")))->SetPadding(FMargin(0,10,0,0));
    auto* Attributes=Page();
    auto* AttributeList=Scroll(Attributes);
    const auto AddStatGroup=[this,AttributeList,&Text](FName Left,FName Right,float Top)
    {
        auto* Row=WidgetTree->ConstructWidget<UHorizontalBox>();
        AttributeList->AddChild(Row);
        auto* LeftSlot=Row->AddChildToHorizontalBox(Text(TEXT(""),13,false,Left));
        LeftSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        LeftSlot->SetPadding(FMargin(0,Top,8,0));
        auto* RightSlot=Row->AddChildToHorizontalBox(Text(TEXT(""),13,false,Right));
        RightSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        RightSlot->SetPadding(FMargin(0,Top,0,0));
    };
    AddStatGroup(TEXT("CompanionStatsLeft"),TEXT("CompanionStatsRight"),0);
    AddStatGroup(TEXT("CompanionRatingsLeft"),TEXT("CompanionRatingsRight"),10);
    AddStatGroup(TEXT("CompanionBonusLeft"),TEXT("CompanionBonusRight"),10);
    auto* Abilities = Page();
    auto* AbilityTabs = WidgetTree->ConstructWidget<UHorizontalBox>();
    Abilities->AddChildToVerticalBox(AbilityTabs)->SetPadding(FMargin(0,0,0,8));
    Tab(AbilityTabs, TEXT("CompanionAbilityTab0"), TEXT("Aktiv"))->OnClicked.AddDynamic(this, &UCelestInventoryWidget::ShowActiveCompanionAbilities);
    Tab(AbilityTabs, TEXT("CompanionAbilityTab1"), TEXT("Passiv"))->OnClicked.AddDynamic(this, &UCelestInventoryWidget::ShowPassiveCompanionAbilities);
    auto* AbilityPages = WidgetTree->ConstructWidget<UWidgetSwitcher>(UWidgetSwitcher::StaticClass(), TEXT("CompanionAbilityPages"));
    Abilities->AddChildToVerticalBox(AbilityPages)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Active = WidgetTree->ConstructWidget<UScrollBox>();
    AbilityPages->AddChild(Active);
    Active->AddChild(Text(TEXT("Keine aktiven Fähigkeiten."), 13));
    auto* Passive = WidgetTree->ConstructWidget<UScrollBox>();
    AbilityPages->AddChild(Passive);
    Passive->AddChild(Text(TEXT("Keine passiven Fähigkeiten."), 13));
    auto* Points=Abilities->AddChildToVerticalBox(Text(TEXT(""),13,false,TEXT("CompanionSkillpoints")));
    Points->SetHorizontalAlignment(HAlign_Right);
    Points->SetPadding(FMargin(0,8,0,0));
    SelectCompanionPage(0);
    SelectCompanionAbilityPage(0);
}

void UCelestInventoryWidget::SelectCompanionPage(int32 Index)
{
    SelectCompanionTab(WidgetTree, TEXT("CompanionPages"), TEXT("CompanionTab"), Index);
}

void UCelestInventoryWidget::SelectCompanionAbilityPage(int32 Index)
{
    SelectCompanionTab(WidgetTree, TEXT("CompanionAbilityPages"), TEXT("CompanionAbilityTab"), Index);
}

void UCelestInventoryWidget::SelectCompanionSlot(int32 Selected)
{
    SelectedCompanionSlot=Selected;
    if (auto* Player=Cast<ACelestPlayerController>(GetOwningPlayer())) Player->SelectCompanionSlot(Selected);
    RefreshCompanionDetails();
}

void UCelestInventoryWidget::RefreshCompanionDetails()
{
    if (auto* Player=Cast<ACelestPlayerController>(GetOwningPlayer())) SelectedCompanionSlot=Player->GetCompanionSelection();
    const auto* Pet=State.IsValid() ? State->Progress.Companions.FindByPredicate([this](const auto& Entry)
        {return Entry.FormationSlot==SelectedCompanionSlot;}) : nullptr;
    const auto* Data=Pet ? CelestCompanions::Definition(Pet->Variant) : nullptr;
    GetWidgetFromName(TEXT("CompanionTabRow"))->SetVisibility(Data ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    GetWidgetFromName(TEXT("InventoryCompanionProfile"))->SetVisibility(Data ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    auto* Empty=CastChecked<UTextBlock>(GetWidgetFromName(TEXT("InventoryCompanionEmpty")));
    Empty->SetVisibility(Data ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
    Empty->SetText(FText::FromString(TEXT("Dieser Platz ist frei.")));
    for (int32 Index=0; Index<FormationItems.Num(); ++Index)
        FormationItems[Index]->SetCompanionHighlight(Index==SelectedCompanionSlot);
    if (!Data) return;
    CelestCompanions::FSupportBonus Support;
    if (GetWorld())
        for (TActorIterator<ACelestCompanionActor> Active(GetWorld()); Active; ++Active)
            if (Active->GetOwner()==GetOwningPlayer() && Active->IsAlive() && Active->GetHudFormationSlot()==SelectedCompanionSlot)
            {
                Support=Active->SupportBonus();
                break;
            }
    const auto Stats=CelestCompanions::StatsAtLevel(*Data,Pet->Level,Pet->Trust,Support);
    const int32 Bonus=CelestCompanions::TrustAttributeBonus(Pet->Trust);
    const auto Label = [this](const TCHAR* Name,const FString& Value)
    {
        CastChecked<UTextBlock>(GetWidgetFromName(Name))->SetText(FText::FromString(Value));
    };
    const bool bHasNextLevel=Pet->ExperienceToNext>0;
    Label(TEXT("CompanionSkillpoints"),FString::Printf(TEXT("Skillpunkte %d"),Pet->Skillpoints));
    Label(TEXT("CompanionName"),CelestCompanions::DisplayName(*Pet));
    const FString PetType=Pet->Variant==TEXT("world-blue-slime")?FString(CelestCompanions::SlimeFormName(Pet->Evolution)):FString(Data->Type);
    Label(TEXT("CompanionIdentification"),Data->Rarity[0]
        ? FString::Printf(TEXT("Typ %s · Seltenheit %s"),*PetType,Data->Rarity)
        : FString::Printf(TEXT("Typ %s"),*PetType));
    Label(TEXT("CompanionLevel"),FString::Printf(TEXT("Stufe %d"),Pet->Level));
    Label(TEXT("CompanionExperienceLabel"),bHasNextLevel
        ? FString::Printf(TEXT("%s / %s EP"),*FText::AsNumber(Pet->Experience/100.).ToString(),
            *FText::AsNumber(Pet->ExperienceToNext).ToString())
        : FString(TEXT("Maximalstufe")));
    CastChecked<UProgressBar>(GetWidgetFromName(TEXT("CompanionExperienceBar")))->SetPercent(
        bHasNextLevel ? FMath::Clamp(Pet->Experience/(100.*Pet->ExperienceToNext),0.,1.) : 1.);
    Label(TEXT("CompanionTrustLabel"),FString::Printf(TEXT("Vertrauen %d %%"),Pet->Trust));
    CastChecked<UProgressBar>(GetWidgetFromName(TEXT("CompanionTrustBar")))->SetPercent(Pet->Trust/100.f);
    Label(TEXT("CompanionInfo"),Pet->Variant==TEXT("world-blue-slime")?CelestCompanions::SlimeFormDescription(Pet->Evolution):Data->Description);
    FNumberFormattingOptions WholeFormat;
    WholeFormat.SetMaximumFractionalDigits(0);
    FNumberFormattingOptions DecimalFormat;
    DecimalFormat.SetMinimumFractionalDigits(2).SetMaximumFractionalDigits(2);
    const auto Whole=[&](double Value){return FText::AsNumber(Value,&WholeFormat).ToString();};
    const auto Decimal=[&](double Value){return FText::AsNumber(Value,&DecimalFormat).ToString();};
    Label(TEXT("CompanionStatsLeft"),FString::Printf(TEXT("Leben  %s\nPhys. Angriff  %s\nPhys. Abwehr  %s"),
        *Whole(Stats.Health),*Decimal(Stats.PhysicalAttack),*Whole(Stats.PhysicalDefense)));
    Label(TEXT("CompanionStatsRight"),FString::Printf(TEXT("Mana  %s\nMag. Angriff  %s\nMag. Abwehr  %s"),
        *Whole(Stats.Mana),*Decimal(Stats.MagicalAttack),*Whole(Stats.MagicalDefense)));
    Label(TEXT("CompanionRatingsLeft"),FString::Printf(TEXT("Genauigkeit  %s\nBlockwertung  %s\nAttack Speed  %s"),
        *Decimal(Stats.Accuracy),*Decimal(Stats.Block),*Decimal(Stats.AttackSpeed)));
    Label(TEXT("CompanionRatingsRight"),FString::Printf(TEXT("Ausweichen  %s\nKrit-Chance  %s %%"),
        *Decimal(Stats.Dodge),*Decimal(100.*CelestCombat::RatingChance(Stats.Crit,.8))));
    const auto Attribute=[&](const TCHAR* Name,double Buff=0.)
    {
        FString Result=Name;
        if (Bonus>0) Result+=TEXT("  +")+Whole(Bonus);
        if (Buff>0.) Result+=TEXT("  +")+Whole(Buff)+TEXT(" Buff");
        return Result;
    };
    Label(TEXT("CompanionBonusLeft"),Attribute(TEXT("Vitalität"),Support.Vitality)+TEXT("\n")+
        Attribute(TEXT("Stärke"),Support.Strength)+TEXT("\n")+Attribute(TEXT("Geschick"),Support.Dexterity));
    Label(TEXT("CompanionBonusRight"),Attribute(TEXT("Willenskraft"),Support.Wisdom)+TEXT("\n")+
        Attribute(TEXT("Intelligenz"))+TEXT("\n")+Attribute(TEXT("Agilität")));
}
void UCelestInventoryWidget::Close()
{
    if (auto* PC = Cast<ACelestPlayerController>(GetOwningPlayer())) {if(bStorageMode)PC->CloseStorage();else PC->ToggleInventory();}
}

void UCelestInventoryWidget::SetStorageMode()
{
    bStorageMode=true;
    if (auto* Actions=GetWidgetFromName(TEXT("InventorySideActions")))
        Actions->SetVisibility(ESlateVisibility::Collapsed);
    CloseCompanions();
    if(TitleLabel)TitleLabel->SetText(FText::FromString(TEXT("Lager")));
    if(WindowCloseButton)WindowCloseButton->SetToolTipText(FText::FromString(TEXT("Lager schließen")));
    if(CompactButton)CompactButton->SetToolTipText(FText::FromString(TEXT("Aufräumen")));
    BronzeCurrencyGroup->SetVisibility(ESlateVisibility::Collapsed);
    if(AnchorSlot){AnchorSlot->SetAnchors(FAnchors(0,CelestUi::InventoryWindowTopAnchor));AnchorSlot->SetAlignment({0,0});AnchorSlot->SetPosition({32,0});}
    RefreshFooter();
}
