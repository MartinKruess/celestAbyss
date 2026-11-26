#include "CelestQuantityWidget.h"
#include "CelestPlayerController.h"
#include "CelestCloseButton.h"
#include "CelestInventoryTypes.h"
#include "CelestUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/EditableTextBox.h"
#include "Components/Button.h"
#include "InputCoreTypes.h"
void UCelestQuantityWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();SetIsFocusable(true);
    auto* Canvas=WidgetTree->ConstructWidget<UCanvasPanel>();WidgetTree->RootWidget=Canvas;
    auto* Panel=WidgetTree->ConstructWidget<UBorder>();Panel->SetBrush(CelestUi::Panel());Panel->SetPadding(FMargin(16));
    auto* Anchor=Canvas->AddChildToCanvas(Panel);Anchor->SetAnchors(FAnchors(.5f,.5f));Anchor->SetAlignment({.5f,.5f});Anchor->SetAutoSize(true);
    auto* Size=WidgetTree->ConstructWidget<USizeBox>();Size->SetWidthOverride(360);Panel->AddChild(Size);
    auto* Column=WidgetTree->ConstructWidget<UVerticalBox>();Size->AddChild(Column);
    auto* Header=WidgetTree->ConstructWidget<UHorizontalBox>();Column->AddChildToVerticalBox(Header);
    TitleLabel=WidgetTree->ConstructWidget<UTextBlock>();TitleLabel->SetFont(CelestUi::EventFont(18));TitleLabel->SetColorAndOpacity(CelestUi::Ink());Header->AddChildToHorizontalBox(TitleLabel)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* CloseSize=WidgetTree->ConstructWidget<USizeBox>();CloseSize->SetWidthOverride(28);CloseSize->SetHeightOverride(28);Header->AddChildToHorizontalBox(CloseSize)->SetVerticalAlignment(VAlign_Center);
    auto* X=WidgetTree->ConstructWidget<UCelestCloseButton>();CloseSize->AddChild(X);X->OnClicked.AddUniqueDynamic(this,&UCelestQuantityWidget::Cancel);
    RangeLabel=WidgetTree->ConstructWidget<UTextBlock>();RangeLabel->SetFont(CelestUi::Font(14));RangeLabel->SetColorAndOpacity(CelestUi::Muted());RangeLabel->SetAutoWrapText(true);Column->AddChildToVerticalBox(RangeLabel)->SetPadding(FMargin(0,12,0,8));
    auto* Fields=WidgetTree->ConstructWidget<UHorizontalBox>();
    Column->AddChildToVerticalBox(Fields);
    auto CurrencyField=[&](const TCHAR* Caption,FName Name,UVerticalBox*& Field,UTextBlock*& Label)
    {
        Field=WidgetTree->ConstructWidget<UVerticalBox>();
        Fields->AddChildToHorizontalBox(Field)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        Label=WidgetTree->ConstructWidget<UTextBlock>();
        Label->SetText(FText::FromString(Caption));
        Label->SetFont(CelestUi::CompactFont(13));
        Label->SetColorAndOpacity(CelestUi::Muted());
        Field->AddChildToVerticalBox(Label)->SetPadding(FMargin(0,0,0,4));
        auto* Input=WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(),Name);
        Input->SetWidgetStyle(CelestUi::Input());
        Field->AddChildToVerticalBox(Input);
        return Input;
    };
    UVerticalBox* GoldColumn;
    UTextBlock* GoldCaption;
    Amount=CurrencyField(TEXT("Gold"),TEXT("ItemQuantity"),GoldColumn,GoldCaption);
    GoldLabel=GoldCaption;
    GoldLabel->SetVisibility(ESlateVisibility::Collapsed);
    Amount->SetHintText(FText::FromString(TEXT("Menge")));
    UVerticalBox* SilverField;
    UTextBlock* SilverCaption;
    SilverAmount=CurrencyField(TEXT("Silber"),TEXT("SilverQuantity"),SilverField,SilverCaption);
    SilverColumn=SilverField;
    CastChecked<UHorizontalBoxSlot>(SilverColumn->Slot)->SetPadding(FMargin(8,0,0,0));
    SilverColumn->SetVisibility(ESlateVisibility::Collapsed);
    ErrorLabel=WidgetTree->ConstructWidget<UTextBlock>();ErrorLabel->SetFont(CelestUi::Font(14));ErrorLabel->SetColorAndOpacity(CelestUi::Error());Column->AddChildToVerticalBox(ErrorLabel);
    auto* Button=WidgetTree->ConstructWidget<UButton>();Button->SetStyle(CelestUi::Button(true));auto* Label=WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),TEXT("QuantityConfirmLabel"));Label->SetText(FText::FromString(TEXT("OK")));Label->SetFont(CelestUi::Font(14));Label->SetColorAndOpacity(CelestUi::Color(TEXT("0A1725")));Button->AddChild(Label);Column->AddChildToVerticalBox(Button)->SetPadding(FMargin(0,10,0,0));Button->OnClicked.AddUniqueDynamic(this,&UCelestQuantityWidget::Confirm);
}
FReply UCelestQuantityWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event)
{
    if(Event.GetKey()==EKeys::Enter){if(!Event.IsRepeat())Confirm();return FReply::Handled();}
    return Super::NativeOnPreviewKeyDown(Geometry,Event);
}
void UCelestQuantityWidget::Configure(const FString& Id,ECelestQuantityAction Action,int32 Maximum,int32 Revision,int32 TargetSlot,const FString& Name)
{
    InstanceId=Id;Operation=Action;Limit=Maximum;ExpectedRevision=Revision;DestinationSlot=TargetSlot;
    TitleLabel->SetText(FText::FromString(Action==ECelestQuantityAction::Deposit?TEXT("Menge einlagern"):Action==ECelestQuantityAction::Withdraw?TEXT("Menge entnehmen"):TEXT("Stapel aufteilen")));
    RangeLabel->SetText(FText::FromString(FString::Printf(TEXT("%s\nMenge: 1 bis %d"),*Name,Maximum)));Amount->SetText(FText::FromString(TEXT("1")));
}
void UCelestQuantityWidget::ConfigureMoney(bool bDeposit,int64 Gold,int32 Silver,int32 Revision)
{
    Operation=bDeposit ? ECelestQuantityAction::DepositMoney : ECelestQuantityAction::WithdrawMoney;
    Limit=Gold;
    SilverLimit=Silver;
    ExpectedRevision=Revision;
    TitleLabel->SetText(FText::FromString(bDeposit ? TEXT("Münzen einlagern") : TEXT("Münzen entnehmen")));
    RangeLabel->SetText(FText::FromString(FString::Printf(TEXT("Verfügbar: %lld Gold, %d Silber"),Gold,Silver)));
    GoldLabel->SetVisibility(ESlateVisibility::HitTestInvisible);
    SilverColumn->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Amount->SetHintText(FText::FromString(TEXT("0")));
    SilverAmount->SetHintText(FText::FromString(TEXT("0")));
}
void UCelestQuantityWidget::FocusAmount(){if(Amount)Amount->SetKeyboardFocus();}
void UCelestQuantityWidget::Confirm()
{
    const bool bMoney=Operation==ECelestQuantityAction::DepositMoney || Operation==ECelestQuantityAction::WithdrawMoney;
    auto ParseQuantity=[](const UEditableTextBox* Input,int32 MaxDigits,bool bAllowEmpty,int64& Value)
    {
        const FString Text=Input->GetText().ToString().TrimStartAndEnd();
        if (Text.IsEmpty()) return bAllowEmpty;
        if (Text.Len()>MaxDigits) return false;
        for (TCHAR Digit:Text) if (Digit<'0' || Digit>'9') return false;
        return LexTryParseString(Value,*Text);
    };
    int64 Count=0;
    int32 Silver=0;
    if (bMoney)
    {
        int64 EnteredSilver=0;
        if (!ParseQuantity(Amount,16,true,Count) || !ParseQuantity(SilverAmount,16,true,EnteredSilver))
        {
            ErrorLabel->SetText(FText::FromString(TEXT("Bitte ganze Münzbeträge eingeben.")));
            return;
        }
        Count+=EnteredSilver/FCelestInventoryState::SilverPerGold;
        Silver=EnteredSilver%FCelestInventoryState::SilverPerGold;
        if ((Count==0 && Silver==0) || Count>Limit || (Count==Limit && Silver>SilverLimit))
        {
            ErrorLabel->SetText(FText::FromString(TEXT("Bitte einen Betrag innerhalb des verfügbaren Guthabens eingeben.")));
            return;
        }
    }
    else if (!ParseQuantity(Amount,7,false,Count) || Count<1 || Count>Limit)
    {
        ErrorLabel->SetText(FText::FromString(FString::Printf(TEXT("Bitte eine ganze Zahl von 1 bis %lld eingeben."),Limit)));
        return;
    }
    if(auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer()))
    {
        if (bMoney) PC->ServerTransferGold(Operation==ECelestQuantityAction::DepositMoney,Count,Silver,ExpectedRevision);
        else if(Operation==ECelestQuantityAction::Deposit||Operation==ECelestQuantityAction::Withdraw)PC->ServerTransferItem(InstanceId,Operation==ECelestQuantityAction::Deposit,static_cast<int32>(Count),ExpectedRevision);
        else PC->ServerSplitStack(InstanceId,Operation==ECelestQuantityAction::SplitStorage,static_cast<int32>(Count),DestinationSlot,ExpectedRevision);
        PC->CloseQuantity();
    }
}
void UCelestQuantityWidget::Cancel(){if(auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer()))PC->CloseQuantity();}
