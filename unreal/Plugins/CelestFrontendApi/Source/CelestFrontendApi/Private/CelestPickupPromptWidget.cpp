#include "CelestPickupPromptWidget.h"
#include "CelestPlayerController.h"
#include "CelestWorldPickup.h"
#include "CelestResourceNode.h"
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
    FString Prompt;
    if(const auto* Resource=PC?PC->FindGatherResource():nullptr)Prompt=FString::Printf(TEXT("F · %s sammeln"),*Resource->ResourceName());
    else if(Nearby)
    {
        if(!Nearby->DefinitionId.IsEmpty())Prompt=FString::Printf(TEXT("F · %s × %d aufheben"),Nearby->DefinitionId.Contains(TEXT("heal"))?TEXT("Heiltrank"):TEXT("Manatrank"),Nearby->Amount);
        else Prompt=Nearby->bExperienceReward?TEXT("F · Y-Box · 350.000 Erfahrungspunkte"):TEXT("F · X-Box · 500 Skillpunkte");
    }
    else if(PC&&PC->FindNearbyStorage())Prompt=TEXT("F · Persönliches Lager öffnen");
    else if(PC&&PC->FindNearbyMerchant())Prompt=TEXT("F · Testhaendler oeffnen");
    Label->SetText(FText::FromString(Prompt));
    Label->SetColorAndOpacity(CelestUi::Ink());
}
