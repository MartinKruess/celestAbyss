#include "CelestDeathScreen.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

void UCelestDeathScreen::NativeOnInitialized()
{
    Super::NativeOnInitialized();SetIsFocusable(true);
    auto* Canvas=WidgetTree->ConstructWidget<UCanvasPanel>();WidgetTree->RootWidget=Canvas;
    auto* Shade=WidgetTree->ConstructWidget<UBorder>();Shade->SetBrushColor(FLinearColor(0,0,0,.4f));
    auto* Full=Canvas->AddChildToCanvas(Shade);Full->SetAnchors(FAnchors(0,0,1,1));Full->SetOffsets(FMargin(0));
    auto* Box=WidgetTree->ConstructWidget<USizeBox>();Box->SetWidthOverride(460);
    auto* PanelSlot=Canvas->AddChildToCanvas(Box);PanelSlot->SetAnchors(FAnchors(.5f));PanelSlot->SetAlignment(FVector2D(.5f));PanelSlot->SetAutoSize(true);
    auto* Border=WidgetTree->ConstructWidget<UBorder>();Border->SetBrushColor(FLinearColor(.025f,.03f,.035f,.96f));Border->SetPadding(FMargin(32));Box->AddChild(Border);
    auto* Column=WidgetTree->ConstructWidget<UVerticalBox>();Border->AddChild(Column);
    auto Text=[&](const FString& Label,int32 Size)
    {
        auto* T=WidgetTree->ConstructWidget<UTextBlock>();T->SetText(FText::FromString(Label));T->SetJustification(ETextJustify::Center);T->SetAutoWrapText(true);
        auto Font=T->GetFont();Font.Size=Size;T->SetFont(Font);Column->AddChildToVerticalBox(T)->SetPadding(FMargin(0,8));return T;
    };
    Text(TEXT("Du bist gestorben"),28);
    Text(TEXT("Kehre zu deinem Wiederbelebungspunkt zurück."),16);
    if(const auto* PS=GetOwningPlayer()->GetPlayerState<ACelestPlayerState>();PS&&PS->DeathExperienceLost>0)
        Text(FString::Printf(TEXT("Verlorene Erfahrung: %lld XP"),PS->DeathExperienceLost),15);
    auto Button=[&](const FString& Label)
    {
        auto* B=WidgetTree->ConstructWidget<UButton>();B->SetBackgroundColor(FLinearColor(.55f,.62f,.62f));
        auto* T=WidgetTree->ConstructWidget<UTextBlock>();T->SetText(FText::FromString(Label));T->SetColorAndOpacity(FSlateColor(FLinearColor::Black));
        B->AddChild(T);auto* S=Column->AddChildToVerticalBox(B);S->SetPadding(FMargin(0,10));return B;
    };
    Button(TEXT("Wiederbeleben"))->OnClicked.AddDynamic(this,&UCelestDeathScreen::Revive);
}
void UCelestDeathScreen::Revive(){if(auto* PC=Cast<ACelestPlayerController>(GetOwningPlayer()))PC->ServerRequestRespawn();}
