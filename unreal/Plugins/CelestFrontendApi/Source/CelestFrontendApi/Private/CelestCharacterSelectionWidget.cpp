#include "CelestCharacterSelectionWidget.h"
#include "CelestClassIdentity.h"
#include "CelestCharacterCreationWidget.h"
#include "CelestChoiceButton.h"
#include "CelestUiStyle.h"
#include "CelestClassEmblems.h"
#include "Components/Image.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/ScrollBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"

void UCelestCharacterSelectionWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    auto Text = [&](const FString& Value, int32 Size, FLinearColor Color, bool Bold = false)
    {
        auto* T = WidgetTree->ConstructWidget<UTextBlock>(); T->SetText(FText::FromString(Value));
        T->SetFont(CelestUi::Font(Size, Bold)); T->SetColorAndOpacity(Color); T->SetAutoWrapText(true); return T;
    };
    auto* Frame = WidgetTree->ConstructWidget<UBorder>(); Frame->SetPadding(FMargin(36));
    Frame->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("101F30")), 0, FLinearColor::Transparent, 0)); WidgetTree->RootWidget = Frame;
    auto* Main = WidgetTree->ConstructWidget<UVerticalBox>(); Frame->AddChild(Main);
    auto* Header = WidgetTree->ConstructWidget<UHorizontalBox>(); Main->AddChildToVerticalBox(Header)->SetPadding(FMargin(0, 0, 0, 28));
    Header->AddChildToHorizontalBox(Text(TEXT("Charakterauswahl"), 28, CelestUi::Color(TEXT("D8B77D")), true))->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto Button = [&](UHorizontalBox* Row, const TCHAR* Name, const TCHAR* Label, bool Primary = false)
    {
        auto* B = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), Name); B->SetStyle(CelestUi::Button(Primary));
        B->AddChild(Text(Label, 13, Primary ? CelestUi::Color(TEXT("082621")) : CelestUi::Ink(), true));
        Row->AddChildToHorizontalBox(B)->SetPadding(FMargin(0, 0, 12, 0)); return B;
    };
    ReloadButton = Button(Header, TEXT("SelectionReloadButton"), TEXT("Aktualisieren")); ReloadButton->OnClicked.AddDynamic(this, &UCelestCharacterSelectionWidget::ReloadClicked);
    Empty = Text(TEXT("Noch keine Spielfigur vorhanden. Erstelle deinen ersten Charakter."), 18, CelestUi::Muted());
    Main->AddChildToVerticalBox(Empty)->SetPadding(FMargin(0, 24));
    auto* Scroll = WidgetTree->ConstructWidget<UScrollBox>(); Scroll->SetOrientation(Orient_Horizontal);
    Main->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    Cards = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("SelectionCards")); Scroll->AddChild(Cards);
    auto* Footer = WidgetTree->ConstructWidget<UHorizontalBox>(); Main->AddChildToVerticalBox(Footer)->SetPadding(FMargin(0, 28, 0, 0));
    LogoutButton = Button(Footer, TEXT("SelectionLogoutButton"), TEXT("Zurück zum Login")); LogoutButton->OnClicked.AddDynamic(this, &UCelestCharacterSelectionWidget::LogoutClicked);
    DeleteButton = Button(Footer, TEXT("SelectionDeleteButton"), TEXT("Charakter löschen …")); DeleteButton->OnClicked.AddDynamic(this, &UCelestCharacterSelectionWidget::DeleteClicked);
    CancelButton = Button(Footer, TEXT("SelectionCancelButton"), TEXT("Abbrechen")); CancelButton->OnClicked.AddDynamic(this, &UCelestCharacterSelectionWidget::CancelClicked);
    Footer->AddChildToHorizontalBox(WidgetTree->ConstructWidget<USpacer>())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    EnterButton = Button(Footer, TEXT("SelectionEnterButton"), TEXT("Welt betreten"), true); EnterButton->OnClicked.AddDynamic(this, &UCelestCharacterSelectionWidget::EnterClicked);
    CreateButton = Button(Footer, TEXT("SelectionCreateButton"), TEXT("Charakter erstellen")); CreateButton->OnClicked.AddDynamic(this, &UCelestCharacterSelectionWidget::CreateClicked);
    Configure({}, TEXT(""), false, false, false);
}
void UCelestCharacterSelectionWidget::Configure(const TArray<FCelestCharacterSummary>& Characters, const FString& SelectedId, bool bReady, bool bCapacity, bool bConfirmDelete)
{
    bEnabled = bReady; ValidIds.Reset(); Cards->ClearChildren();
    Empty->SetVisibility(Characters.IsEmpty() ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    for (const auto& C : Characters)
    {
        ValidIds.Add(C.CharacterId);
        auto* Card = WidgetTree->ConstructWidget<UCelestChoiceButton>(UCelestChoiceButton::StaticClass(), MakeUniqueObjectName(WidgetTree, UCelestChoiceButton::StaticClass(), TEXT("CharacterCard")));
        Card->InitializeChoice(C.CharacterId); Card->ChoiceClicked.AddUObject(this, &UCelestCharacterSelectionWidget::Pick); Card->SetIsEnabled(bReady);
        auto Style = CelestUi::Button(false); const bool bSelected = C.CharacterId == SelectedId;
        Style.SetNormal(CelestUi::Rounded(CelestUi::Color(bSelected ? TEXT("243747") : TEXT("111F2D")), 7,
            CelestUi::Color(bSelected ? TEXT("D8B77D") : TEXT("344858")), bSelected ? 2 : 1)); Card->SetStyle(Style);
        auto* Size = WidgetTree->ConstructWidget<USizeBox>(); Size->SetWidthOverride(250); Size->SetMinDesiredHeight(360); Card->AddChild(Size);
        auto* Column = WidgetTree->ConstructWidget<UVerticalBox>(); Size->AddChild(Column);
        auto Add = [&](const FString& Value, int32 Font, FLinearColor Color, bool Bold)
        {
            auto* T = WidgetTree->ConstructWidget<UTextBlock>(); T->SetText(FText::FromString(Value)); T->SetFont(CelestUi::Font(Font, Bold));
            T->SetColorAndOpacity(Color); T->SetAutoWrapText(true); T->SetJustification(ETextJustify::Center);
            Column->AddChildToVerticalBox(T)->SetPadding(FMargin(0, 5));
        };
        auto* Preview = WidgetTree->ConstructWidget<UBorder>(); Preview->SetPadding(FMargin(20));
        Preview->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("0C1926")), 5, FLinearColor::Transparent, 0));
        Preview->SetVisibility(ESlateVisibility::HitTestInvisible);
        Column->AddChildToVerticalBox(Preview)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        Add(C.CharacterName, 20, CelestUi::Ink(), true);
        Add(FString::Printf(TEXT("Level %d"), C.Level), 13, CelestUi::Color(TEXT("D8B77D")), false);
        Add(CelestClasses::DisplayName(C.ClassKey,C.bAdvancedClass), 16, CelestUi::Accent(), true);
        Add(C.Race, 12, CelestUi::Muted(), false);
        if(auto* Texture=CelestClassEmblem(C.ClassKey))
        {
            auto* Emblem=WidgetTree->ConstructWidget<UImage>(); Emblem->SetBrushFromTexture(Texture); Emblem->SetDesiredSizeOverride({56,56}); Emblem->SetVisibility(ESlateVisibility::HitTestInvisible);
            auto* EmblemSlot=Column->AddChildToVerticalBox(Emblem); EmblemSlot->SetHorizontalAlignment(HAlign_Center); EmblemSlot->SetPadding(FMargin(0,8,0,4));
        }
        Cards->AddChildToHorizontalBox(Card)->SetPadding(FMargin(0, 0, 20, 8));
    }
    const bool bSelection = ValidIds.Contains(SelectedId);
    EnterButton->SetIsEnabled(bReady && bSelection); DeleteButton->SetIsEnabled(bReady && bSelection);
    CreateButton->SetIsEnabled(bReady && bCapacity); ReloadButton->SetIsEnabled(bReady); LogoutButton->SetIsEnabled(bReady);
    CancelButton->SetIsEnabled(bReady); CancelButton->SetVisibility(bConfirmDelete ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    Cast<UTextBlock>(DeleteButton->GetChildAt(0))->SetText(FText::FromString(bConfirmDelete ? TEXT("Endgültig löschen") : TEXT("Charakter löschen …")));
}
void UCelestCharacterSelectionWidget::Pick(const FString& Key) { if (bEnabled && ValidIds.Contains(Key)) Selected.Broadcast(Key); }
void UCelestCharacterSelectionWidget::EnterClicked() { if (EnterButton->GetIsEnabled()) Enter.Broadcast(); }
void UCelestCharacterSelectionWidget::CreateClicked() { if (CreateButton->GetIsEnabled()) Create.Broadcast(); }
void UCelestCharacterSelectionWidget::ReloadClicked() { if (ReloadButton->GetIsEnabled()) Reload.Broadcast(); }
void UCelestCharacterSelectionWidget::DeleteClicked() { if (DeleteButton->GetIsEnabled()) Delete.Broadcast(); }
void UCelestCharacterSelectionWidget::CancelClicked() { if (CancelButton->GetIsEnabled()) CancelDelete.Broadcast(); }
void UCelestCharacterSelectionWidget::LogoutClicked() { if (LogoutButton->GetIsEnabled()) Logout.Broadcast(); }
