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
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"

void UCelestInventoryWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized(); SetIsFocusable(true);
    SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    auto* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(); WidgetTree->RootWidget = Canvas;
    auto* Panel = WidgetTree->ConstructWidget<UBorder>(); Panel->SetBrush(CelestUi::Panel()); Panel->SetPadding(FMargin(16));
    auto* Anchor = Canvas->AddChildToCanvas(Panel); Anchor->SetAnchors(FAnchors(1,.5f));
    Anchor->SetAlignment({1,.5f}); Anchor->SetPosition({-32,0}); Anchor->SetAutoSize(true);
    auto* Column = WidgetTree->ConstructWidget<UVerticalBox>(); Panel->AddChild(Column);
    auto* Header = WidgetTree->ConstructWidget<UHorizontalBox>(); Column->AddChildToVerticalBox(Header)->SetPadding(FMargin(0,0,0,12));
    auto* Title = WidgetTree->ConstructWidget<UTextBlock>(); Title->SetText(FText::FromString(TEXT("Inventar")));
    Title->SetFont(CelestUi::HeadingFont()); Title->SetColorAndOpacity(CelestUi::Ink());
    auto* TitleSlot = Header->AddChildToHorizontalBox(Title); TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); TitleSlot->SetVerticalAlignment(VAlign_Center);
    auto* CloseSize = WidgetTree->ConstructWidget<USizeBox>(); CloseSize->SetWidthOverride(28); CloseSize->SetHeightOverride(28); Header->AddChildToHorizontalBox(CloseSize);
    auto* CloseButton = WidgetTree->ConstructWidget<UCelestCloseButton>(UCelestCloseButton::StaticClass(), TEXT("InventoryClose")); CloseSize->AddChild(CloseButton);
    CloseButton->SetToolTipText(FText::FromString(TEXT("Inventar schließen (I)")));
    CloseButton->OnClicked.AddUniqueDynamic(this, &UCelestInventoryWidget::Close);
    auto* Grid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), TEXT("InventoryGrid"));
    Grid->SetSlotPadding(FMargin(3));
    Column->AddChildToVerticalBox(Grid);
    for (int32 Index = 0; Index < FCelestInventoryState::Capacity; ++Index)
    {
        auto* Cell = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(),*FString::Printf(TEXT("InventorySlot_%02d"),Index));
        Cell->SetWidthOverride(56); Cell->SetHeightOverride(56);
        auto* ItemSlot=CreateWidget<UCelestItemSlotWidget>(GetOwningPlayer()); ItemSlot->TakeWidget(); ItemSlot->Configure(-1,Index); Cell->AddChild(ItemSlot);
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
    Currency->SetText(FText::FromString(TEXT("Währung: —"))); Currency->SetFont(CelestUi::Font());
    Currency->SetColorAndOpacity(CelestUi::Color(TEXT("D8B77D"))); Currency->SetJustification(ETextJustify::Right);
    Currency->SetToolTipText(FText::FromString(TEXT("Kein Kontostand verfügbar.")));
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
    CapacityLabel->SetText(FText::FromString(State.IsValid() && State->bCharacterLoaded
        ? FString::Printf(TEXT("%d / %d Plätze"), State->Progress.Inventory.Entries.Num(), FCelestInventoryState::Capacity)
        : TEXT("— / 64 Plätze")));
}
void UCelestInventoryWidget::Close()
{
    if (auto* PC = Cast<ACelestPlayerController>(GetOwningPlayer())) PC->ToggleInventory();
}
