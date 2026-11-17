#include "CelestStorageWidget.h"
#include "CelestPlayerController.h"
#include "CelestUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "Components/EditableTextBox.h"

void UCelestStorageWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();SetStorageMode();
    auto* Row=WidgetTree->ConstructWidget<UHorizontalBox>();BodyColumn->AddChildToVerticalBox(Row)->SetPadding(FMargin(3,12,3,0));
    GoldAmount=WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(),TEXT("StorageGoldAmount"));
    GoldAmount->SetWidgetStyle(CelestUi::Input());
    GoldAmount->SetText(FText::FromString(TEXT("50")));GoldAmount->SetHintText(FText::FromString(TEXT("Goldbetrag")));
    Row->AddChildToHorizontalBox(GoldAmount)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto Button=[&](const TCHAR* Text)
    {
        auto* B=WidgetTree->ConstructWidget<UButton>();auto Style=CelestUi::Button(false);Style.SetNormalPadding(FMargin(10,8));Style.SetPressedPadding(FMargin(10,9,10,7));B->SetStyle(Style);
        auto* T=WidgetTree->ConstructWidget<UTextBlock>();T->SetText(FText::FromString(Text));T->SetFont(CelestUi::Font(14));T->SetColorAndOpacity(CelestUi::Ink());B->AddChild(T);Row->AddChildToHorizontalBox(B)->SetPadding(FMargin(8,0,0,0));return B;
    };
    Button(TEXT("Einlagern"))->OnClicked.AddUniqueDynamic(this,&UCelestStorageWidget::Deposit);
    Button(TEXT("Entnehmen"))->OnClicked.AddUniqueDynamic(this,&UCelestStorageWidget::Withdraw);
}
void UCelestStorageWidget::Transfer(bool bDeposit)
{
    const FString Text=GoldAmount->GetText().ToString().TrimStartAndEnd();int64 Value;
    if(Text.IsEmpty()||Text.Len()>16)return;
    for(TCHAR C:Text)if(C<'0'||C>'9')return;
    if(!LexTryParseString(Value,*Text)||Value<=0||Value>9007199254740991LL)return;
    if(auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer()))PC->RequestGoldTransfer(bDeposit,Value);
}
void UCelestStorageWidget::Deposit(){Transfer(true);}
void UCelestStorageWidget::Withdraw(){Transfer(false);}
