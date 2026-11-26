#include "CelestStorageWidget.h"
#include "CelestPlayerController.h"
#include "CelestUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"

void UCelestStorageWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    SetStorageMode();

    auto AddArrow=[&](const TCHAR* Arrow,const TCHAR* Tooltip)
    {
        auto* Size=WidgetTree->ConstructWidget<USizeBox>();
        Size->SetWidthOverride(24);
        Size->SetHeightOverride(22);
        auto* Slot=GoldCurrencyGroup->AddChildToHorizontalBox(Size);
        Slot->SetPadding(FMargin(5,0,0,0));
        Slot->SetVerticalAlignment(VAlign_Center);
        auto* Button=WidgetTree->ConstructWidget<UButton>();
        auto Style=CelestUi::Button(false);
        Style.SetNormalPadding(FMargin(0)).SetPressedPadding(FMargin(0));
        Button->SetStyle(Style);
        Button->SetToolTipText(FText::FromString(Tooltip));
        Size->AddChild(Button);
        auto* Label=WidgetTree->ConstructWidget<UTextBlock>();
        Label->SetText(FText::FromString(Arrow));
        Label->SetFont(CelestUi::CompactFont(15,true));
        Label->SetColorAndOpacity(CelestUi::Ink());
        Button->AddChild(Label);
        return Button;
    };
    AddArrow(TEXT("←"),TEXT("Gold oder Silber einlagern"))->OnClicked.AddUniqueDynamic(this,&UCelestStorageWidget::Deposit);
    AddArrow(TEXT("→"),TEXT("Gold oder Silber entnehmen"))->OnClicked.AddUniqueDynamic(this,&UCelestStorageWidget::Withdraw);
}

void UCelestStorageWidget::Deposit()
{
    if (auto* PC=GetOwningPlayer<ACelestPlayerController>()) PC->RequestGoldTransferAmount(true);
}

void UCelestStorageWidget::Withdraw()
{
    if (auto* PC=GetOwningPlayer<ACelestPlayerController>()) PC->RequestGoldTransferAmount(false);
}
