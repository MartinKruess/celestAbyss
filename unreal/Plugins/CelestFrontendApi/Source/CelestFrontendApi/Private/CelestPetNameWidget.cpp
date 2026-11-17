#include "CelestPetNameWidget.h"
#include "CelestPlayerController.h"
#include "CelestCompanionState.h"
#include "CelestUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"
#include "Components/Button.h"
#include "InputCoreTypes.h"

void UCelestPetNameWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    SetIsFocusable(true);
    auto* Canvas=WidgetTree->ConstructWidget<UCanvasPanel>();
    WidgetTree->RootWidget=Canvas;
    auto* Size=WidgetTree->ConstructWidget<USizeBox>();
    Size->SetWidthOverride(400);
    auto* Anchor=Canvas->AddChildToCanvas(Size);
    Anchor->SetAnchors(FAnchors(.5f));
    Anchor->SetAlignment({.5f,.5f});
    Anchor->SetAutoSize(true);
    auto* Panel=WidgetTree->ConstructWidget<UBorder>();
    Panel->SetBrush(CelestUi::Panel());
    Panel->SetPadding(FMargin(22));
    Size->AddChild(Panel);
    auto* Column=WidgetTree->ConstructWidget<UVerticalBox>();
    Panel->AddChild(Column);
    const auto Text=[&](const TCHAR* Value)
    {
        auto* Label=WidgetTree->ConstructWidget<UTextBlock>();
        Label->SetFont(CelestUi::Font(14));
        Label->SetColorAndOpacity(CelestUi::Ink());
        Label->SetText(FText::FromString(Value));
        Label->SetAutoWrapText(true);
        Column->AddChildToVerticalBox(Label)->SetPadding(FMargin(0,0,0,10));
        return Label;
    };
    Text(TEXT("Dein neuer Begleiter"))->SetFont(CelestUi::EventFont(18));
    Text(TEXT("Name · 3–20 Zeichen\nBuchstaben, Ziffern, _ und -"));
    NameInput=WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(),TEXT("PetNameInput"));
    NameInput->SetWidgetStyle(CelestUi::Input());
    NameInput->OnTextChanged.AddDynamic(this,&UCelestPetNameWidget::NameChanged);
    Column->AddChildToVerticalBox(NameInput);
    ErrorLabel=Text(TEXT(""));
    ErrorLabel->SetColorAndOpacity(CelestUi::Error());
    ConfirmButton=WidgetTree->ConstructWidget<UButton>();
    ConfirmButton->SetStyle(CelestUi::Button(true));
    auto* Label=WidgetTree->ConstructWidget<UTextBlock>();
    Label->SetText(FText::FromString(TEXT("Bestätigen")));
    Label->SetFont(CelestUi::Font(14));
    Label->SetColorAndOpacity(CelestUi::Color(TEXT("0A1725")));
    ConfirmButton->AddChild(Label);
    Column->AddChildToVerticalBox(ConfirmButton);
    ConfirmButton->OnClicked.AddDynamic(this,&UCelestPetNameWidget::Confirm);
}

void UCelestPetNameWidget::Configure(const FString& Id,const FString& Original)
{
    PetId=Id;
    NameInput->SetText(FText::FromString(Original));
}

void UCelestPetNameWidget::NameChanged(const FText& Text)
{
    if (Text.ToString().Len()>20) { NameInput->SetText(FText::FromString(Text.ToString().Left(20))); return; }
    ErrorLabel->SetText(FText::GetEmpty());
}

void UCelestPetNameWidget::FocusName() { NameInput->SetKeyboardFocus(); }

void UCelestPetNameWidget::ShowError(const FString& Message)
{
    ErrorLabel->SetText(FText::FromString(Message));
    ConfirmButton->SetIsEnabled(true);
    NameInput->SetIsReadOnly(false);
    FocusName();
}

void UCelestPetNameWidget::Confirm()
{
    if (!ConfirmButton->GetIsEnabled()) return;
    const FString Name=NameInput->GetText().ToString();
    if (!CelestCompanions::IsValidName(Name))
    {
        ShowError(TEXT("Bitte 3–20 Buchstaben, Ziffern, _ oder - eingeben."));
        return;
    }
    if (auto* PC=GetOwningPlayer<ACelestPlayerController>())
    {
        ConfirmButton->SetIsEnabled(false);
        NameInput->SetIsReadOnly(true);
        PC->ServerNameCaughtCompanion(PetId,Name);
    }
}

FReply UCelestPetNameWidget::NativeOnPreviewKeyDown(const FGeometry& Geometry,const FKeyEvent& Event)
{
    if (Event.GetKey()==EKeys::Enter) { if (!Event.IsRepeat()) Confirm(); return FReply::Handled(); }
    if (Event.GetKey()==EKeys::Escape) return FReply::Handled();
    return Super::NativeOnPreviewKeyDown(Geometry,Event);
}
