#include "CelestCharacterCreationWidget.h"
#include "CelestClassIdentity.h"
#include "CelestChoiceButton.h"
#include "Components/Button.h"
#include "CelestUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/UniformGridPanel.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/EditableTextBox.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBoxSlot.h"

namespace
{
struct FCelestCreationClass { FString Key, Race, Name, Role, Description, Weapon; bool bDefined; };
#include "CelestCreationCatalog.inl"
const FCelestCreationClass* ClassInfo(const FString& Key)
{ return CreationClasses.FindByPredicate([&](const auto& C) { return C.Key == Key; }); }
FLinearColor Gold() { return CelestUi::Color(TEXT("D8B77D")); }
FButtonStyle ChoiceStyle(bool Selected)
{
    auto Style = CelestUi::Button(false);
    Style.SetNormal(CelestUi::Rounded(CelestUi::Color(Selected ? TEXT("243747") : TEXT("111F2D")), 7,
        Selected ? Gold() : CelestUi::Color(TEXT("344858")), Selected ? 2 : 1));
    Style.SetNormalPadding(FMargin(12)); Style.SetPressedPadding(FMargin(12));
    return Style;
}
}

void UCelestCharacterCreationWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    auto Text = [&](const FString& Value, int32 Size, bool Bold, FLinearColor Color)
    {
        auto* T = WidgetTree->ConstructWidget<UTextBlock>(); T->SetText(FText::FromString(Value));
        T->SetFont(CelestUi::Font(Size, Bold)); T->SetColorAndOpacity(Color); T->SetAutoWrapText(true); return T;
    };
    auto* Layout = WidgetTree->ConstructWidget<UHorizontalBox>(); WidgetTree->RootWidget = Layout;
    auto* LeftSize = WidgetTree->ConstructWidget<USizeBox>(); LeftSize->SetWidthOverride(686);
    Layout->AddChildToHorizontalBox(LeftSize);
    auto* Left = WidgetTree->ConstructWidget<UBorder>(); Left->SetPadding(FMargin(28));
    Left->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("101F30")), 0, FLinearColor::Transparent, 0)); LeftSize->AddChild(Left);
    auto* Main = WidgetTree->ConstructWidget<UVerticalBox>(); Left->AddChild(Main);
    Main->AddChildToVerticalBox(Text(TEXT("Charaktererstellung"), 26, true, Gold()))->SetPadding(FMargin(0, 0, 0, 26));
    auto* Body = WidgetTree->ConstructWidget<UHorizontalBox>();
    Main->AddChildToVerticalBox(Body)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* RacesSize = WidgetTree->ConstructWidget<USizeBox>(); RacesSize->SetWidthOverride(150);
    Body->AddChildToHorizontalBox(RacesSize)->SetPadding(FMargin(0, 0, 20, 0));
    auto* Races = WidgetTree->ConstructWidget<UVerticalBox>(); RacesSize->AddChild(Races);
    auto RaceSpace = [&](float Weight)
    {
        auto* Gap = WidgetTree->ConstructWidget<USpacer>();
        auto* Slot = Races->AddChildToVerticalBox(Gap);
        FSlateChildSize Fill(ESlateSizeRule::Fill); Fill.Value = Weight; Slot->SetSize(Fill);
    };
    RaceSpace(0.5f);
    const TArray<TPair<FString, UTexture2D*>> Icons = {{TEXT("Human"), HumanIcon}, {TEXT("Aurora"), AuroraIcon}, {TEXT("Umbra"), UmbraIcon}};
    for (const auto& Race : Icons)
    {
        auto* Button = WidgetTree->ConstructWidget<UCelestChoiceButton>(UCelestChoiceButton::StaticClass(), *FString::Printf(TEXT("Race_%s"), *Race.Key));
        Button->InitializeChoice(Race.Key); Button->ChoiceClicked.AddUObject(this, &UCelestCharacterCreationWidget::PickRace);
        auto* Contents = WidgetTree->ConstructWidget<UVerticalBox>(); Button->AddChild(Contents);
        auto* IconSize = WidgetTree->ConstructWidget<USizeBox>(); IconSize->SetWidthOverride(108); IconSize->SetHeightOverride(108);
        auto* Image = WidgetTree->ConstructWidget<UImage>(); Image->SetBrushFromTexture(Race.Value); IconSize->AddChild(Image);
        Contents->AddChildToVerticalBox(IconSize)->SetHorizontalAlignment(HAlign_Center);
        auto* Label = Text(Race.Key, 12, true, CelestUi::Ink()); Label->SetJustification(ETextJustify::Center);
        Contents->AddChildToVerticalBox(Label)->SetPadding(FMargin(0, 5, 0, 0));
        Races->AddChildToVerticalBox(Button); RaceButtons.Add(Button);
        RaceSpace(Race.Key == TEXT("Umbra") ? 0.5f : 1.f);
    }
    auto* ClassesSize = WidgetTree->ConstructWidget<USizeBox>(); ClassesSize->SetWidthOverride(460);
    Body->AddChildToHorizontalBox(ClassesSize);
    auto* ClassesColumn = WidgetTree->ConstructWidget<UVerticalBox>(); ClassesSize->AddChild(ClassesColumn);
    ClassesColumn->AddChildToVerticalBox(Text(TEXT("KLASSEN"), 12, true, Gold()))->SetPadding(FMargin(0, 0, 0, 12));
    ClassHint = Text(TEXT("Wähle links eine Rasse."), 12, false, CelestUi::Muted());
    ClassesColumn->AddChildToVerticalBox(ClassHint)->SetPadding(FMargin(0, 0, 0, 12));
    ClassGrid = WidgetTree->ConstructWidget<UUniformGridPanel>(UUniformGridPanel::StaticClass(), TEXT("CreationClassGrid")); ClassGrid->SetSlotPadding(FMargin(0, 0, 10, 12));
    ClassesColumn->AddChildToVerticalBox(ClassGrid)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Stage = WidgetTree->ConstructWidget<UCanvasPanel>();
    Layout->AddChildToHorizontalBox(Stage)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* Background = WidgetTree->ConstructWidget<UBorder>(); Background->SetPadding(FMargin(0));
    Background->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("0C1926")), 0, FLinearColor::Transparent, 0));
    Background->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* BackgroundSlot = Stage->AddChildToCanvas(Background);
    BackgroundSlot->SetAnchors(FAnchors(0, 0, 1, 1)); BackgroundSlot->SetOffsets(FMargin(0));
    PreviewHint = Text(TEXT(""), 15, false, CelestUi::Muted()); Background->AddChild(PreviewHint);
    auto* DetailColumn = WidgetTree->ConstructWidget<UVerticalBox>();
    DetailColumn->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* DetailSlot = Stage->AddChildToCanvas(DetailColumn);
    DetailSlot->SetAnchors(FAnchors(0, 1, 1, 1)); DetailSlot->SetAlignment(FVector2D(0, 1));
    DetailSlot->SetOffsets(FMargin(40, -110, 40, 0)); DetailSlot->SetAutoSize(true); DetailSlot->SetZOrder(10);
    DetailTitle = Text(TEXT(""), 26, true, Gold()); DetailColumn->AddChildToVerticalBox(DetailTitle)->SetPadding(FMargin(0, 0, 0, 6));
    DetailRole = Text(TEXT(""), 12, true, CelestUi::Accent()); DetailColumn->AddChildToVerticalBox(DetailRole)->SetPadding(FMargin(0, 0, 0, 12));
    DetailDescription = Text(TEXT(""), 14, false, CelestUi::Ink()); DetailDescription->SetWrapTextAt(700); DetailColumn->AddChildToVerticalBox(DetailDescription)->SetPadding(FMargin(0, 0, 0, 10));
    DetailWeapon = Text(TEXT(""), 11, false, CelestUi::Muted()); DetailColumn->AddChildToVerticalBox(DetailWeapon);
    auto* Footer = WidgetTree->ConstructWidget<UHorizontalBox>(); Main->AddChildToVerticalBox(Footer)->SetPadding(FMargin(0, 24, 0, 0));
    auto* BackSize = WidgetTree->ConstructWidget<USizeBox>(); BackSize->SetWidthOverride(150);
    Footer->AddChildToHorizontalBox(BackSize)->SetVerticalAlignment(VAlign_Bottom);
    auto* BackRow = WidgetTree->ConstructWidget<UHorizontalBox>(); BackSize->AddChild(BackRow);
    // Navigation is a plain arrow: no scaled Action Button frame or oversized padding.
    BackButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("CreationBackButton"));
    FSlateBrush ArrowBrush; ArrowBrush.DrawAs = ESlateBrushDrawType::Image;
    ArrowBrush.SetResourceObject(BackIcon); ArrowBrush.ImageSize = FVector2D(64, 64); ArrowBrush.TintColor = Gold();
    auto HoverArrow = ArrowBrush; HoverArrow.TintColor = CelestUi::Accent();
    auto PressedArrow = ArrowBrush; PressedArrow.TintColor = CelestUi::Ink();
    auto DisabledArrow = ArrowBrush; DisabledArrow.TintColor = Gold().CopyWithNewOpacity(0.4f);
    FButtonStyle ArrowStyle; ArrowStyle.SetNormal(ArrowBrush); ArrowStyle.SetHovered(HoverArrow);
    ArrowStyle.SetPressed(PressedArrow); ArrowStyle.SetDisabled(DisabledArrow);
    ArrowStyle.SetNormalPadding(FMargin(0)); ArrowStyle.SetPressedPadding(FMargin(0)); BackButton->SetStyle(ArrowStyle);
    BackButton->SetToolTipText(FText::FromString(TEXT("Zurück zur Auswahl")));
    BackButton->OnClicked.AddDynamic(this, &UCelestCharacterCreationWidget::GoBack);
    auto* ArrowSize = WidgetTree->ConstructWidget<USizeBox>(); ArrowSize->SetWidthOverride(64); ArrowSize->SetHeightOverride(64);
    BackRow->AddChildToHorizontalBox(ArrowSize); ArrowSize->AddChild(BackButton);
    auto* NameSize = WidgetTree->ConstructWidget<USizeBox>(); NameSize->SetWidthOverride(450);
    auto* NameSlot = Footer->AddChildToHorizontalBox(NameSize); NameSlot->SetPadding(FMargin(20, 0, 0, 0)); NameSlot->SetVerticalAlignment(VAlign_Bottom);
    auto* NameColumn = WidgetTree->ConstructWidget<UVerticalBox>(); NameSize->AddChild(NameColumn);
    NameColumn->AddChildToVerticalBox(Text(TEXT("Charaktername"), 14, true, CelestUi::Ink()))->SetPadding(FMargin(0, 0, 0, 6));
    NameInput = WidgetTree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(), TEXT("CreationNameInput")); NameInput->SetWidgetStyle(CelestUi::Input()); NameInput->SetHintText(FText::FromString(TEXT("3–32 Zeichen"))); NameInput->OnTextChanged.AddDynamic(this, &UCelestCharacterCreationWidget::NameChanged); auto* NameHeight = WidgetTree->ConstructWidget<USizeBox>(); NameHeight->SetMinDesiredHeight(48); NameHeight->AddChild(NameInput); NameColumn->AddChildToVerticalBox(NameHeight);
    SubmitButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("CreationSubmitButton"));
    SubmitButton->SetStyle(CelestUi::Button(true));
    SubmitButton->AddChild(Text(TEXT("Charakter erstellen"), 13, true, CelestUi::Color(TEXT("082621"))));
    SubmitButton->OnClicked.AddDynamic(this, &UCelestCharacterCreationWidget::Submit);
    auto* SubmitSize = WidgetTree->ConstructWidget<USizeBox>(); SubmitSize->SetWidthOverride(260); SubmitSize->SetHeightOverride(50); SubmitSize->AddChild(SubmitButton);
    auto* SubmitSlot = Stage->AddChildToCanvas(SubmitSize);
    SubmitSlot->SetAnchors(FAnchors(1, 1)); SubmitSlot->SetAlignment(FVector2D(1, 1));
    SubmitSlot->SetPosition(FVector2D(-40, -28)); SubmitSlot->SetAutoSize(true); SubmitSlot->SetZOrder(20);
    RefreshChoices();
}

void UCelestCharacterCreationWidget::Configure(const TArray<FString>& AllowedClasses, bool bEnabled, bool bHasCapacity)
{
    const bool bChanged = Allowed != AllowedClasses; Allowed = AllowedClasses; bInteractionEnabled = bEnabled; bCapacity = bHasCapacity;
    if (!NameInput) return;
    if (bChanged) RefreshChoices();
    for (const auto& B : RaceButtons) B->SetIsEnabled(bEnabled);
    for (const auto& B : ClassButtons) { const auto* Info = ClassInfo(B->ChoiceKey); B->SetIsEnabled(bEnabled && Info && Info->bDefined && Allowed.Contains(B->ChoiceKey)); }
    NameInput->SetIsEnabled(bEnabled); BackButton->SetIsEnabled(bEnabled); NameChanged(NameInput->GetText());
}
void UCelestCharacterCreationWidget::ClearDraft()
{ SelectedRace.Reset(); SelectedClass.Reset(); if (NameInput) { NameInput->SetText(FText::GetEmpty()); RefreshChoices(); } }
void UCelestCharacterCreationWidget::PickRace(const FString& Key)
{
    if (!bInteractionEnabled || (Key != TEXT("Human") && Key != TEXT("Aurora") && Key != TEXT("Umbra"))) return;
    if (SelectedRace != Key) { SelectedRace = Key; SelectedClass.Reset(); RefreshChoices(); }
}
void UCelestCharacterCreationWidget::PickClass(const FString& Key)
{
    const auto* Info = ClassInfo(Key);
    if (!bInteractionEnabled || !Info || !Info->bDefined || Info->Race != SelectedRace || !Allowed.Contains(Key)) return;
    SelectedClass = Key; RefreshDetails();
}
void UCelestCharacterCreationWidget::RefreshChoices()
{
    ClassGrid->ClearChildren(); ClassButtons.Reset();
    for (const auto& B : RaceButtons) B->SetStyle(ChoiceStyle(B->ChoiceKey == SelectedRace));
    int32 Count = 0;
    for (const auto& Info : CreationClasses)
    {
        if (Info.Race != SelectedRace || !Allowed.Contains(Info.Key)) continue;
        const FName WidgetName = MakeUniqueObjectName(WidgetTree, UCelestChoiceButton::StaticClass(), *FString::Printf(TEXT("Class_%s"), *Info.Key));
        auto* B = WidgetTree->ConstructWidget<UCelestChoiceButton>(UCelestChoiceButton::StaticClass(), WidgetName);
        B->InitializeChoice(Info.Key); B->ChoiceClicked.AddUObject(this, &UCelestCharacterCreationWidget::PickClass);
        B->SetIsEnabled(bInteractionEnabled && Info.bDefined);
        auto* Size = WidgetTree->ConstructWidget<USizeBox>(); Size->SetWidthOverride(426); Size->SetMinDesiredHeight(84); B->AddChild(Size);
        auto* Row = WidgetTree->ConstructWidget<UHorizontalBox>(); Size->AddChild(Row);
        auto* Monogram = WidgetTree->ConstructWidget<UTextBlock>(); Monogram->SetText(FText::FromString(Info.Name.Left(2).ToUpper()));
        Monogram->SetFont(CelestUi::Font(26, true)); Monogram->SetColorAndOpacity(Gold());
        auto* MonogramSize = WidgetTree->ConstructWidget<USizeBox>(); MonogramSize->SetWidthOverride(76); MonogramSize->AddChild(Monogram);
        Cast<USizeBoxSlot>(Monogram->Slot)->SetVerticalAlignment(VAlign_Center);
        Row->AddChildToHorizontalBox(MonogramSize)->SetPadding(FMargin(8, 0, 12, 0));
        auto* Column = WidgetTree->ConstructWidget<UVerticalBox>();
        auto* ColumnSlot = Row->AddChildToHorizontalBox(Column); ColumnSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); ColumnSlot->SetVerticalAlignment(VAlign_Center);
        auto Add = [&](const FString& Value, int32 FontSize, FLinearColor Color, bool Bold)
        {
            auto* T = WidgetTree->ConstructWidget<UTextBlock>(); T->SetText(FText::FromString(Value)); T->SetFont(CelestUi::Font(FontSize, Bold)); T->SetColorAndOpacity(Color); T->SetAutoWrapText(true); Column->AddChildToVerticalBox(T)->SetPadding(FMargin(0, 5));
        };
        Add(Info.Name, 18, CelestUi::Ink(), true);
        Add(Info.bDefined ? (Info.Role.IsEmpty() ? TEXT("Klasse entdecken") : Info.Role) : TEXT("Noch nicht verfügbar"), 11, CelestUi::Muted(), false);
        ClassGrid->AddChildToUniformGrid(B, Count, 0); ClassButtons.Add(B); ++Count;
    }
    // Keep five row tracks for every race; empty tracks are layout only, never buttons.
    for (int32 Row = Count; Row < 5; ++Row)
    {
        auto* EmptyRow = WidgetTree->ConstructWidget<USpacer>();
        EmptyRow->SetSize(FVector2D(450, 108));
        EmptyRow->SetVisibility(ESlateVisibility::Hidden);
        ClassGrid->AddChildToUniformGrid(EmptyRow, Row, 0);
    }
    ClassHint->SetText(FText::FromString(TEXT("Für diese Rasse sind derzeit keine Klassen verfügbar.")));
    ClassHint->SetVisibility(!SelectedRace.IsEmpty() && !Count ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
    if (const auto* Info = ClassInfo(SelectedClass); !Info || Info->Race != SelectedRace || !Allowed.Contains(SelectedClass)) SelectedClass.Reset();
    RefreshDetails();
}
void UCelestCharacterCreationWidget::RefreshDetails()
{
    const auto* Info = ClassInfo(SelectedClass);
    for (const auto& B : ClassButtons) B->SetStyle(ChoiceStyle(B->ChoiceKey == SelectedClass));
    PreviewHint->SetText(FText::GetEmpty());
    DetailTitle->SetText(FText::FromString(Info ? Info->Name : TEXT("")));
    DetailRole->SetText(FText::FromString(Info ? SelectedRace + (Info->Role.IsEmpty() ? TEXT("") : TEXT("  ·  ") + Info->Role) : TEXT("")));
    // Temporary presentation copy for judging the layout; no class rules or balancing change.
    const FString Description = SelectedClass == TEXT("Gladiator")
        ? TEXT("Der Gladiator sucht die Nähe des Gegners. Mit wuchtigen Hieben und ungebrochener Entschlossenheit hält er den Druck aufrecht. Wo andere zurückweichen, eröffnet er seinen Verbündeten neue Chancen und stellt sich selbst den härtesten Kämpfen.")
        : Info ? Info->Description : TEXT("");
    DetailDescription->SetText(FText::FromString(Description));
    DetailWeapon->SetText(FText::FromString(Info ? Info->Weapon : TEXT("")));
    NameChanged(NameInput->GetText());
}
void UCelestCharacterCreationWidget::NameChanged(const FText& Text)
{
    if (!SubmitButton) return;
    const auto Name = Text.ToString().TrimStartAndEnd(); const auto* Info = ClassInfo(SelectedClass);
    SubmitButton->SetIsEnabled(bInteractionEnabled && bCapacity && Info && Info->bDefined && Info->Race == SelectedRace && Allowed.Contains(SelectedClass) && Name.Len() >= 3 && Name.Len() <= 32);
}
void UCelestCharacterCreationWidget::Submit()
{
    NameChanged(NameInput->GetText()); if (!SubmitButton->GetIsEnabled()) return;
    bInteractionEnabled = false; SubmitButton->SetIsEnabled(false);
    Submitted.Broadcast(NameInput->GetText().ToString().TrimStartAndEnd(), SelectedClass);
}
void UCelestCharacterCreationWidget::GoBack() { if (bInteractionEnabled) Back.Broadcast(); }
FString UCelestCharacterCreationWidget::ClassDisplayName(const FString& Key)
{ return CelestClasses::DisplayName(Key); }
