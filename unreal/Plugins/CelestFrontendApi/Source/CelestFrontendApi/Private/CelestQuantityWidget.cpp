#include "CelestQuantityWidget.h"
#include "CelestPlayerController.h"
#include "CelestCloseButton.h"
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
    Amount=WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(),TEXT("ItemQuantity"));Amount->SetWidgetStyle(CelestUi::Input());Amount->SetHintText(FText::FromString(TEXT("Menge")));Column->AddChildToVerticalBox(Amount);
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
    RangeLabel->SetText(FText::FromString(FString::Printf(TEXT("%s\nMenge: 1 bis %d"),*Name,Limit)));Amount->SetText(FText::FromString(TEXT("1")));
}
void UCelestQuantityWidget::FocusAmount(){if(Amount)Amount->SetKeyboardFocus();}
void UCelestQuantityWidget::Confirm()
{
    const FString Text=Amount->GetText().ToString().TrimStartAndEnd();int32 Count=0;bool Valid=!Text.IsEmpty()&&Text.Len()<=7;
    for(TCHAR C:Text)Valid&=C>='0'&&C<='9';
    if(!Valid||!LexTryParseString(Count,*Text)||Count<1||Count>Limit){ErrorLabel->SetText(FText::FromString(FString::Printf(TEXT("Bitte eine ganze Zahl von 1 bis %d eingeben."),Limit)));return;}
    if(auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer()))
    {
        if(Operation==ECelestQuantityAction::Deposit||Operation==ECelestQuantityAction::Withdraw)PC->ServerTransferItem(InstanceId,Operation==ECelestQuantityAction::Deposit,Count,ExpectedRevision);
        else PC->ServerSplitStack(InstanceId,Operation==ECelestQuantityAction::SplitStorage,Count,DestinationSlot,ExpectedRevision);
        PC->CloseQuantity();
    }
}
void UCelestQuantityWidget::Cancel(){if(auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer()))PC->CloseQuantity();}
