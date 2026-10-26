#include "CelestCharacterWidget.h"
#include "CelestPlayerState.h"
#include "CelestPlayerController.h"
#include "CelestCharacterHudLayout.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/ScrollBox.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
namespace
{
    FString N(double Value) { FNumberFormattingOptions Format; Format.SetMaximumFractionalDigits(2); return FText::AsNumber(Value, &Format).ToString(); }
    float Fraction(double Current, double Max) { return Max > 0 ? static_cast<float>(FMath::Clamp(Current / Max, 0.0, 1.0)) : 0; }
}
void UCelestCharacterWidget::NativeOnInitialized()
{
    SetIsFocusable(true);
    Super::NativeOnInitialized();
    if (!Detailed() && !WidgetTree->RootWidget)
    {
        BuildCelestCharacterHud(WidgetTree);
        Title = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("Title")));
        HPText = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("HPText"))); MPText = Cast<UTextBlock>(WidgetTree->FindWidget(TEXT("MPText")));
        HPBar = Cast<UProgressBar>(WidgetTree->FindWidget(TEXT("HPBar"))); MPBar = Cast<UProgressBar>(WidgetTree->FindWidget(TEXT("MPBar")));
    }
    // A Blueprint subclass may supply its own tree and read GetCharacterState in the change event.
    if (WidgetTree->RootWidget)
    {
        if (CloseButton) CloseButton->OnClicked.AddDynamic(this, &UCelestCharacterWidget::Close);
        if (!Detailed())
        {
            // Apply shared typography to the saved HUD Blueprint as well as the native fallback.
            if (Title) Title->SetFont(CelestUi::Font(14));
            if (HPText) HPText->SetFont(CelestUi::Font(11));
            if (MPText) MPText->SetFont(CelestUi::Font(11));
            if (XPText) XPText->SetVisibility(ESlateVisibility::Collapsed);
            if (XPBar) XPBar->SetVisibility(ESlateVisibility::Collapsed);
            SetVisibility(ESlateVisibility::HitTestInvisible);
        }
        return;
    }
    auto* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(); WidgetTree->RootWidget = Canvas;
    auto* Box = WidgetTree->ConstructWidget<USizeBox>(); Box->SetWidthOverride(Detailed() ? 570 : 330);
    if (Detailed()) Box->SetHeightOverride(680);
    auto* PanelSlot = Canvas->AddChildToCanvas(Box); PanelSlot->SetAutoSize(true);
    if (Detailed()) { PanelSlot->SetAnchors(FAnchors(0.5f)); PanelSlot->SetAlignment(FVector2D(0.5f)); }
    else PanelSlot->SetPosition(FVector2D(24, 24));
    auto* Border = WidgetTree->ConstructWidget<UBorder>(); Border->SetPadding(FMargin(18));
    Border->SetBrushColor(FLinearColor(0.025f, 0.04f, 0.065f, 0.94f)); Box->AddChild(Border);
    auto* Column = WidgetTree->ConstructWidget<UVerticalBox>(); Border->AddChild(Column);
    auto Text = [this, Column]() { auto* T = WidgetTree->ConstructWidget<UTextBlock>(); T->SetFont(CelestUi::Font()); T->SetAutoWrapText(true); Column->AddChildToVerticalBox(T)->SetPadding(FMargin(0, 3)); return T; };
    auto Bar = [this, Column](FLinearColor Color) { auto* B = WidgetTree->ConstructWidget<UProgressBar>(); B->SetFillColorAndOpacity(Color); Column->AddChildToVerticalBox(B)->SetPadding(FMargin(0, 2)); return B; };
    Title = Text(); Title->SetFont(CelestUi::HeadingFont()); HPText = Text(); HPBar = Bar(FLinearColor(0.65f, 0.08f, 0.1f));
    MPText = Text(); MPBar = Bar(FLinearColor(0.08f, 0.25f, 0.8f));
    XPText = Text(); XPBar = Bar(FLinearColor(0.6f, 0.45f, 0.1f));
    if (Detailed())
    {
        auto* Scroll = WidgetTree->ConstructWidget<UScrollBox>(); Column->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
        Values = WidgetTree->ConstructWidget<UTextBlock>(); Values->SetFont(CelestUi::Font()); Values->SetAutoWrapText(true); Scroll->AddChild(Values);
        auto* Button = WidgetTree->ConstructWidget<UButton>(); auto* Label = WidgetTree->ConstructWidget<UTextBlock>();
        Label->SetText(FText::FromString(ShowSkills() ? TEXT("Schliessen (K)") : TEXT("Schliessen (C)"))); Label->SetFont(CelestUi::Font()); Label->SetColorAndOpacity(FSlateColor(FLinearColor::Black));
        Button->AddChild(Label); Column->AddChildToVerticalBox(Button)->SetPadding(FMargin(0, 10, 0, 0)); Button->OnClicked.AddDynamic(this, &UCelestCharacterWidget::Close);
    }
    else { XPText->SetVisibility(ESlateVisibility::Collapsed); XPBar->SetVisibility(ESlateVisibility::Collapsed); SetVisibility(ESlateVisibility::HitTestInvisible); }
}
void UCelestCharacterWidget::BindState(ACelestPlayerState* NewState)
{
    if (State.IsValid()) State->StatsChanged.Remove(ChangeHandle);
    State = NewState; ChangeHandle.Reset();
    if (State.IsValid()) ChangeHandle = State->StatsChanged.AddUObject(this, &UCelestCharacterWidget::Refresh);
    Refresh();
}
void UCelestCharacterWidget::NativeConstruct()
{ Super::NativeConstruct(); if (auto* PC = GetOwningPlayer()) BindState(PC->GetPlayerState<ACelestPlayerState>()); }
void UCelestCharacterWidget::NativeDestruct()
{ if (State.IsValid()) State->StatsChanged.Remove(ChangeHandle); ChangeHandle.Reset(); Super::NativeDestruct(); }
void UCelestCharacterWidget::Refresh()
{
    if (Title && HPText && MPText && HPBar && MPBar)
    {
        const bool Ready = State.IsValid() && State->bCharacterLoaded && State->Stats.Revision > 0 && State->Health.bReady && State->Mana.bReady;
        Title->SetText(FText::FromString(Ready ? (Detailed() ? FString::Printf(TEXT("%s | %s | Level %d | SP %d"), *State->Character.CharacterName, *State->Character.ClassKey, State->Progress.Level, State->Progress.Skillpoints) :
            FString::Printf(TEXT("%s  ·  Level %d"), *State->Character.CharacterName, State->Progress.Level)) : TEXT("Charakterwerte werden geladen …")));
        HPText->SetText(FText::FromString(Ready ? (Detailed() ? TEXT("HP  ") : TEXT("")) + N(State->Health.Current) + TEXT(" / ") + N(State->Health.Maximum) : TEXT("— / —")));
        MPText->SetText(FText::FromString(Ready ? (Detailed() ? TEXT("Mana  ") : TEXT("")) + N(State->Mana.Current) + TEXT(" / ") + N(State->Mana.Maximum) : TEXT("— / —")));
        if (XPText) XPText->SetText(FText::FromString(Ready ? TEXT("XP  ") + N(State->Progress.Experience) + TEXT(" / ") + (State->Stats.NeededExperience ? N(State->Stats.NeededExperience) : TEXT("Max")) : TEXT("XP --")));
        HPBar->SetPercent(Ready ? Fraction(State->Health.Current, State->Health.Maximum) : 0);
        MPBar->SetPercent(Ready ? Fraction(State->Mana.Current, State->Mana.Maximum) : 0);
        if (XPBar) XPBar->SetPercent(Ready ? Fraction(State->Progress.Experience, State->Stats.NeededExperience) : 0);
        if (Values)
        {
            FString Content;
            if (Ready)
            {
                if (ShowSkills())
                {
                    Content = FString::Printf(TEXT("SKILLS (%d) | Datenansicht\nLernen und Aktivieren folgen separat.\n\n"), State->Skills.Num());
                    if (!State->bSkillsLoaded) Content += TEXT("Skills werden geladen ...");
                    for (const auto& S : State->Skills)
                    {
                        Content += FString::Printf(TEXT("#%d %s [%s]\nAb Charakterlevel: %s | Max. Stufe: %d | SP erste Stufe: %s\nLernstand: %s\n%s\n\n"), S.Number, *S.Name, *S.Type,
                            S.MinimumCharacterLevel < 0 ? TEXT("offen") : *FString::FromInt(S.MinimumCharacterLevel), S.MaximumLevel,
                            S.FirstPointCost < 0 ? TEXT("offen") : *FString::FromInt(S.FirstPointCost),
                            S.bLearnedLevelKnown ? *FString::FromInt(S.LearnedLevel) : TEXT("noch nicht angebunden"), *S.Description);
                    }
                }
                else
                {
                    for (const auto& V : State->Stats.Values) Content += V.Label + TEXT(": ") + (V.bKnown ? N(V.Value) : TEXT("Basis offen; Zusatz ") + N(V.Value)) + TEXT("\n");
                    for (const auto& Notice : State->Stats.Notices) Content += TEXT("\n") + Notice;
                }
            }
            Values->SetText(FText::FromString(Content));
        }
    }
    OnCharacterValuesChanged();
}
void UCelestCharacterWidget::Close()
{ if (auto* PC = Cast<ACelestPlayerController>(GetOwningPlayer())) { if (ShowSkills()) PC->ToggleSkills(); else PC->ToggleCharacterStats(); } }
ACelestPlayerState* UCelestCharacterWidget::GetCharacterState() const { return State.Get(); }
