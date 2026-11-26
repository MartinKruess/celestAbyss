#include "CelestFrontendWidget.h"
#include "CelestFrontendFlowSubsystem.h"
#include "CelestFrontendApiSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "CelestCharacterSelectionWidget.h"
#include "Components/EditableTextBox.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "CelestUiStyle.h"
#include "CelestCharacterCreationWidget.h"
#include "CelestLoginWidget.h"

void UCelestFrontendWidget::NativeOnInitialized()
{
    SetIsFocusable(true);
    Super::NativeOnInitialized();
    auto* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(); WidgetTree->RootWidget = Canvas;
    auto* Backdrop = WidgetTree->ConstructWidget<UBorder>();
    Backdrop->SetBrushColor(FLinearColor(0.003f, 0.009f, 0.018f, 0.78f));
    Backdrop->SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* BackdropSlot = Canvas->AddChildToCanvas(Backdrop);
    BackdropSlot->SetAnchors(FAnchors(0, 0, 1, 1)); BackdropSlot->SetOffsets(FMargin(0));
    auto* Size = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("FrontendPanelSize")); Size->SetWidthOverride(520);
    auto* PanelSlot = Canvas->AddChildToCanvas(Size); PanelSlot->SetAnchors(FAnchors(0.5f)); PanelSlot->SetAlignment(FVector2D(0.5f)); PanelSlot->SetAutoSize(true);
    auto* Border = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("FrontendPanelBorder")); Border->SetPadding(FMargin(36)); Border->SetBrush(CelestUi::Panel()); Size->AddChild(Border);
    auto* Main = WidgetTree->ConstructWidget<UVerticalBox>(); Border->AddChild(Main);
    Pages = WidgetTree->ConstructWidget<UWidgetSwitcher>(); Main->AddChildToVerticalBox(Pages)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
    auto* LoginClass = LoadClass<UCelestLoginWidget>(nullptr, TEXT("/Game/UI/WBP_Login.WBP_Login_C"));
    if (LoginClass) Pages->AddChild(CreateWidget<UCelestLoginWidget>(GetOwningPlayer(), LoginClass));
    else { auto* Missing = WidgetTree->ConstructWidget<UTextBlock>(); Missing->SetText(FText::FromString(TEXT("WBP_Login fehlt."))); Pages->AddChild(Missing); }
    Selection = CreateWidget<UCelestCharacterSelectionWidget>(GetOwningPlayer()); Pages->AddChild(Selection);
    Selection->Selected.AddUObject(this, &UCelestFrontendWidget::Selected);
    Selection->Enter.AddUObject(this, &UCelestFrontendWidget::Enter);
    Selection->Create.AddUObject(this, &UCelestFrontendWidget::OpenCreation);
    Selection->Reload.AddUObject(this, &UCelestFrontendWidget::Reload);
    Selection->Delete.AddUObject(this, &UCelestFrontendWidget::Delete);
    Selection->CancelDelete.AddUObject(this, &UCelestFrontendWidget::CancelDelete);
    Selection->Logout.AddUObject(this, &UCelestFrontendWidget::Logout);
    Status = WidgetTree->ConstructWidget<UTextBlock>(); Status->SetAutoWrapText(true);
    Status->SetFont(CelestUi::Font(11)); Status->SetColorAndOpacity(CelestUi::Muted());
    Main->AddChildToVerticalBox(Status)->SetPadding(FMargin(0, 12, 0, 0));
    auto* CreationClass = LoadClass<UCelestCharacterCreationWidget>(nullptr, TEXT("/Game/UI/WBP_CharacterCreation.WBP_CharacterCreation_C"));
    Creation = CreateWidget<UCelestCharacterCreationWidget>(GetOwningPlayer(), CreationClass ? CreationClass : UCelestCharacterCreationWidget::StaticClass());
    Pages->AddChild(Creation);
    Creation->Submitted.AddUObject(this, &UCelestFrontendWidget::SubmitCreation);
    Creation->Back.AddUObject(this, &UCelestFrontendWidget::BackToSelection);
}
void UCelestFrontendWidget::NativeConstruct()
{
    Super::NativeConstruct();
    auto* Flow = GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>();
    if (!Flow) return;
    FlowHandle = Flow->Changed.AddUObject(this, &UCelestFrontendWidget::Refresh); Refresh();
    CreatedHandle = Flow->CharacterCreated.AddUObject(this, &UCelestFrontendWidget::CreationCompleted);
    auto* Api = GetGameInstance()->GetSubsystem<UCelestFrontendApiSubsystem>();
    if (Api && Api->CanResumeSession() && !Flow->IsBusy()) Flow->RefreshCharacters();
}
void UCelestFrontendWidget::NativeDestruct()
{
    if (auto* Flow = GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>())
    { Flow->Changed.Remove(FlowHandle); Flow->CharacterCreated.Remove(CreatedHandle); }
    Super::NativeDestruct();
}
void UCelestFrontendWidget::Refresh()
{
    auto* Flow = GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>(); if (!Flow || !Pages) return;
    if (Flow->GetStep() == ECelestFrontendStep::Login)
    {
        bCreating = false; Creation->ClearDraft();
        if (auto* Login = Cast<UCelestLoginWidget>(Pages->GetWidgetAtIndex(0)))
            Login->RefreshSessionState();
    }
    const bool bFullscreen = Flow->GetStep() != ECelestFrontendStep::Login;
    Pages->SetActiveWidgetIndex(Flow->GetStep() == ECelestFrontendStep::Login ? 0 : bCreating ? 2 : 1);
    Status->SetVisibility(Flow->GetStatus().IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
    if (auto* Size = Cast<USizeBox>(WidgetTree->FindWidget(TEXT("FrontendPanelSize"))))
    {
        auto* FrameSlot = Cast<UCanvasPanelSlot>(Size->Slot);
        FrameSlot->SetAnchors(bFullscreen ? FAnchors(0, 0, 1, 1) : FAnchors(0.5f));
        FrameSlot->SetAlignment(bFullscreen ? FVector2D::ZeroVector : FVector2D(0.5f));
        FrameSlot->SetAutoSize(!bFullscreen); FrameSlot->SetOffsets(FMargin(0));
        if (bFullscreen) Size->ClearWidthOverride();
        else Size->SetWidthOverride(Flow->GetStep() == ECelestFrontendStep::Login ? 520 : 640);
    }
    if (auto* Border = Cast<UBorder>(WidgetTree->FindWidget(TEXT("FrontendPanelBorder"))))
    {
        Border->SetPadding(FMargin(bFullscreen ? 0 : 36));
        Border->SetBrush(bFullscreen ? CelestUi::Rounded(CelestUi::Color(TEXT("101F30")), 0, FLinearColor::Transparent, 0) : CelestUi::Panel());
    }
    Status->SetText(FText::FromString(Flow->GetStatus()));
    const bool bReady = !Flow->IsBusy() && Flow->GetStep() == ECelestFrontendStep::Characters;
    const auto* Api = GetGameInstance()->GetSubsystem<UCelestFrontendApiSubsystem>();
    const bool bCapacity = Api && Flow->GetCharacters().Num() < Api->GetAccount().MaxCharacters;
    if (DeleteCandidate != Flow->GetSelectedId() || Flow->IsBusy()) DeleteCandidate.Reset();
    Selection->Configure(Flow->GetCharacters(), Flow->GetSelectedId(), bReady,
        bCapacity && !Flow->GetClasses().IsEmpty(), !DeleteCandidate.IsEmpty());
    Creation->Configure(Flow->GetClasses(), bReady, bCapacity);
}
void UCelestFrontendWidget::Selected(const FString& Id)
{ GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>()->SelectCharacter(Id); }

void UCelestFrontendWidget::OpenCreation()
{
    auto* Flow = GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>();
    if (Flow->IsBusy() || Flow->GetStep() != ECelestFrontendStep::Characters) return;
    bCreating = true; DeleteCandidate.Reset(); Refresh();
}
void UCelestFrontendWidget::BackToSelection() { bCreating = false; Refresh(); }
void UCelestFrontendWidget::SubmitCreation(const FString& Name, const FString& ClassKey)
{
    auto* Flow = GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>();
    if (!bCreating || Flow->IsBusy() || !Flow->GetClasses().Contains(ClassKey)) return;
    Flow->CreateCharacter(Name, ClassKey);
}
void UCelestFrontendWidget::CreationCompleted(const FString& CharacterId)
{
    if (!bCreating || CharacterId.IsEmpty()) return;
    bCreating = false; Creation->ClearDraft(); Refresh();
}
void UCelestFrontendWidget::Delete()
{
    auto* Flow = GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>();
    if (!DeleteCandidate.IsEmpty() && DeleteCandidate == Flow->GetSelectedId()) { Flow->ConfirmDeleteSelected(); DeleteCandidate.Reset(); }
    else { DeleteCandidate = Flow->GetSelectedId(); Refresh(); }
}
void UCelestFrontendWidget::CancelDelete() { DeleteCandidate.Reset(); Refresh(); }
void UCelestFrontendWidget::Enter() { GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>()->EnterSelectedCharacter(); }
void UCelestFrontendWidget::Reload() { GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>()->RefreshCharacters(); }
void UCelestFrontendWidget::Logout() { GetGameInstance()->GetSubsystem<UCelestFrontendFlowSubsystem>()->Logout(); }
