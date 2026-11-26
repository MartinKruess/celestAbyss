#include "CelestGameMenu.h"
#include "CelestFrontendFlowSubsystem.h"
#include "CelestPlayerController.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Input/Events.h"
void UCelestGameMenu::NativeOnInitialized()
{
    SetIsFocusable(true);
    Super::NativeOnInitialized();
    auto* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(); WidgetTree->RootWidget = Canvas;
    auto* Box = WidgetTree->ConstructWidget<USizeBox>(); Box->SetWidthOverride(520);
    auto* PanelSlot = Canvas->AddChildToCanvas(Box); PanelSlot->SetAnchors(FAnchors(0.5f)); PanelSlot->SetAlignment(FVector2D(0.5f)); PanelSlot->SetAutoSize(true);
    auto* Border = WidgetTree->ConstructWidget<UBorder>(); Border->SetPadding(FMargin(24)); Border->SetBrushColor(FLinearColor(0.025f, 0.04f, 0.065f, 1)); Box->AddChild(Border);
    auto* Column = WidgetTree->ConstructWidget<UVerticalBox>(); Border->AddChild(Column);
    auto Add = [this, Column](const FString& Label)
    {
        auto* Button = WidgetTree->ConstructWidget<UButton>(); auto* Text = WidgetTree->ConstructWidget<UTextBlock>();
        Text->SetText(FText::FromString(Label)); Text->SetColorAndOpacity(FSlateColor(FLinearColor::Black)); Button->AddChild(Text);
        Column->AddChildToVerticalBox(Button)->SetPadding(FMargin(0, 8)); return Button;
    };
    Add(TEXT("Weiter spielen"))->OnClicked.AddDynamic(this, &UCelestGameMenu::Resume);
    Add(TEXT("Charakterauswahl"))->OnClicked.AddDynamic(this, &UCelestGameMenu::Characters);
    Add(TEXT("Abmelden"))->OnClicked.AddDynamic(this, &UCelestGameMenu::Logout);
    Add(TEXT("Beenden"))->OnClicked.AddDynamic(this, &UCelestGameMenu::Quit);
    Status = WidgetTree->ConstructWidget<UTextBlock>(); Status->SetAutoWrapText(true); Column->AddChildToVerticalBox(Status);
}
void UCelestGameMenu::NativeConstruct()
{
    Super::NativeConstruct();
    if (auto* Flow = GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>()) FlowHandle = Flow->Changed.AddUObject(this, &UCelestGameMenu::RefreshStatus);
    RefreshStatus();
}
void UCelestGameMenu::NativeDestruct()
{
    if (auto* Flow = GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>()) Flow->Changed.Remove(FlowHandle);
    Super::NativeDestruct();
}
FReply UCelestGameMenu::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent)
{
    if (KeyEvent.GetKey() == EKeys::Escape && !KeyEvent.IsControlDown() && !KeyEvent.IsAltDown() &&
        !KeyEvent.IsShiftDown() && !KeyEvent.IsCommandDown())
    {
        if (!KeyEvent.IsRepeat())
            Resume();
        return FReply::Handled();
    }
    return Super::NativeOnPreviewKeyDown(Geometry, KeyEvent);
}
void UCelestGameMenu::RefreshStatus()
{
    if (auto* Flow = GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>()) Status->SetText(FText::FromString(Flow->GetStatus()));
}
void UCelestGameMenu::Resume() { if (auto* PC = Cast<ACelestPlayerController>(GetOwningPlayer())) PC->ToggleMenu(); }
void UCelestGameMenu::Characters() { if (auto* PC = Cast<ACelestPlayerController>(GetOwningPlayer())) PC->SaveAndLeave(false); }
void UCelestGameMenu::Logout() { if (auto* PC = Cast<ACelestPlayerController>(GetOwningPlayer())) PC->SaveAndLeave(true); }
void UCelestGameMenu::Quit() { if (auto* PC = Cast<ACelestPlayerController>(GetOwningPlayer())) PC->QuitGame(); }
