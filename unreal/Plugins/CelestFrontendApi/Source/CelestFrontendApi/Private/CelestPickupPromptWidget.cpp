#include "CelestPickupPromptWidget.h"
#include "CelestPlayerController.h"
#include "CelestWorldPickup.h"
#include "CelestPlayerState.h"
#include "CelestUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
void UCelestPickupPromptWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized(); SetVisibility(ESlateVisibility::HitTestInvisible);
    auto* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(); WidgetTree->RootWidget = Canvas;
    Label = WidgetTree->ConstructWidget<UTextBlock>(); Label->SetFont(CelestUi::Font(14,true));
    Label->SetShadowColorAndOpacity(FLinearColor::Black); Label->SetShadowOffset({1,1});
    auto* Position = Canvas->AddChildToCanvas(Label); Position->SetAnchors(FAnchors(.5f,1));
    Position->SetAlignment({.5f,1}); Position->SetPosition({0,-260}); Position->SetAutoSize(true);
}
void UCelestPickupPromptWidget::NativeTick(const FGeometry& Geometry, float Delta)
{
    Super::NativeTick(Geometry,Delta);
    auto* PC = Cast<ACelestPlayerController>(GetOwningPlayer()); auto* PS = PC ? PC->GetPlayerState<ACelestPlayerState>() : nullptr;
    const auto* Nearby = PC ? PC->FindNearbyPickup() : nullptr;
    Label->SetText(FText::FromString(Nearby ? (Nearby->bExperienceReward?TEXT("F · Y-Box · 350.000 Erfahrungspunkte"):TEXT("F · X-Box · 500 Skillpunkte")) : TEXT("")));
    Label->SetColorAndOpacity(CelestUi::Ink());
}
