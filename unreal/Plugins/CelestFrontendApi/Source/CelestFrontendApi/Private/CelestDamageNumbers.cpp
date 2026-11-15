#include "CelestDamageNumbers.h"
#include "CelestPlayerController.h"
#include "CelestUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "CelestPlayerState.h"
#include "CelestDamagePreviewArea.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

void ACelestPlayerController::ServerVisitDamagePreview_Implementation()
{
    const auto* State=GetPlayerState<ACelestPlayerState>();APawn* PreviewPawn=GetPawn();
    UE_LOG(LogTemp,Display,TEXT("[CelestDamagePreview] request state=%d loaded=%d pawn=%d ended=%d"),State!=nullptr,State&&State->bCharacterLoaded,PreviewPawn!=nullptr,HasEndedGameSession());
    if(!FParse::Param(FCommandLine::Get(),TEXT("CelestInventoryTestPickups"))||!State||!State->bCharacterLoaded||State->Health.Current<=0||!PreviewPawn||HasEndedGameSession())return;
    // A persisted login on the preview platform has no usable return point.
    // Return to the normal map's actual PlayerStart instead of toggling within the platform.
    for(TActorIterator<ACelestDamagePreviewArea> It(GetWorld());It;++It)
    {
        const auto OnPreview=[&](FVector P){return FMath::Abs(P.X-It->GetActorLocation().X)<2000;};
        if(OnPreview(PreviewPawn->GetActorLocation())&&(!DamagePreviewReturn.IsSet()||OnPreview(DamagePreviewReturn.GetValue())))
        {
            for(TActorIterator<APlayerStart> Start(GetWorld());Start;++Start)
            {
                FVector Destination=Start->GetActorLocation();const FRotator Rotation=Start->GetActorRotation();
                if(!OnPreview(Destination)&&GetWorld()->FindTeleportSpot(PreviewPawn,Destination,Rotation)&&PreviewPawn->TeleportTo(Destination,Rotation))
                {DamagePreviewReturn.Reset();ClientInventoryNotice(TEXT("Zurueck auf der normalen Monster-/NPC-Spielflaeche."));return;}
            }
        }
    }
    if(DamagePreviewReturn.IsSet())
    {if(PreviewPawn->TeleportTo(DamagePreviewReturn.GetValue(),PreviewPawn->GetActorRotation()))DamagePreviewReturn.Reset();return;}
    for(TActorIterator<ACelestDamagePreviewArea> It(GetWorld());It;++It)
    {
        const FVector Before=PreviewPawn->GetActorLocation();
        FVector Destination=It->GetActorLocation()+FVector(-1100,-900,120);
        const FRotator Rotation(0,90,0);
        if(GetWorld()->FindTeleportSpot(PreviewPawn,Destination,Rotation)&&PreviewPawn->TeleportTo(Destination,Rotation))
        {DamagePreviewReturn=Before;SetControlRotation(FRotator(-12,90,0));ClientSetRotation(FRotator(-12,90,0),true);ClientInventoryNotice(TEXT("Schadenszahlen-Test: F12 bringt dich wieder zurueck."));}
        else ClientInventoryNotice(TEXT("Testflaechen-Einstieg blockiert."));
        UE_LOG(LogTemp,Display,TEXT("[CelestDamagePreview] visit position=%s destination=%s success=%d"),*PreviewPawn->GetActorLocation().ToString(),*Destination.ToString(),DamagePreviewReturn.IsSet());
        return;
    }
}

void ACelestPlayerController::ClientDamageNumber_Implementation(AActor* Target,FVector Anchor,double Damage,bool bPeriodic,bool bIncoming,bool bCritical,bool bHealing,ECelestDamageFeedback Feedback)
{
    if(!IsLocalController()||!GetLocalPlayer()||!FMath::IsFinite(Damage)||(Feedback==ECelestDamageFeedback::Damage&&Damage<=0)||Anchor.ContainsNaN())return;
    if(!DamageNumbers)
    {
        DamageNumbers=CreateWidget<UCelestDamageNumbers>(this);
        if(!DamageNumbers)return;
        DamageNumbers->AddToPlayerScreen(15);
    }
    DamageNumbers->AddNumber(Target,Anchor,Damage,bPeriodic,bIncoming,bCritical,bHealing,Feedback);
}
void UCelestDamageNumbers::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    Canvas=WidgetTree->ConstructWidget<UCanvasPanel>();WidgetTree->RootWidget=Canvas;
    SetVisibility(ESlateVisibility::HitTestInvisible);
}
void UCelestDamageNumbers::AddNumber(AActor* Target,FVector Anchor,double Damage,bool bPeriodic,bool bIncoming,bool bCritical,bool bHealing,ECelestDamageFeedback Feedback)
{
    const bool bOutcome=Feedback!=ECelestDamageFeedback::Damage;
    if(!Canvas||!FMath::IsFinite(Damage)||(!bOutcome&&Damage<=0)||Anchor.ContainsNaN())return;
    const double Now=GetWorld()->GetTimeSeconds();
    auto* Lane=Lanes.FindByPredicate([&](const auto& L){return L.Target.Get()==Target&&L.bPeriodic==bPeriodic&&L.bIncoming==bIncoming&&L.bHealing==bHealing;});
    if(!Lane){FLane New;New.Target=Target;New.bPeriodic=bPeriodic;New.bIncoming=bIncoming;New.bHealing=bHealing;Lane=&Lanes.Add_GetRef(New);}
    TArray<int32> Free;int32 Oldest=0;
    for(int32 I=0;I<5;++I){if(Now-Lane->Starts[I]>=.2)Free.Add(I);if(Lane->Starts[I]<Lane->Starts[Oldest])Oldest=I;}
    const int32 Point=Free.IsEmpty()?Oldest:Free[FMath::RandHelper(Free.Num())];
    Lane->Starts[Point]=Now;Lane->LastUsed=Now;
    auto* Label=WidgetTree->ConstructWidget<UTextBlock>();
    FNumberFormattingOptions Format;Format.SetUseGrouping(false);Format.SetMaximumFractionalDigits(Damage<1?2:0);
    if(bOutcome)
        Label->SetText(Feedback==ECelestDamageFeedback::Dodged
            ? NSLOCTEXT("CelestDamageNumbers","Dodged","Ausgewichen")
            : NSLOCTEXT("CelestDamageNumbers","Missed","Verfehlt"));
    else
        Label->SetText(bHealing?FText::FromString(TEXT("+")+FText::AsNumber(Damage,&Format).ToString()):FText::AsNumber(Damage,&Format));
    auto Font=CelestUi::CompactFont(22,true);Font.OutlineSettings.OutlineSize=1;Font.OutlineSettings.OutlineColor=FLinearColor::Black;Label->SetFont(Font);
    Label->SetColorAndOpacity(bOutcome?FLinearColor(.8f,.8f,.8f):bHealing?FLinearColor(.2f,1.f,.35f):bIncoming?(bCritical?FLinearColor(.7f,.08f,.08f):FLinearColor(1,.24f,.19f)):bPeriodic?FLinearColor(.62f,.56f,.72f):bCritical?FLinearColor(.9f,.55f,.32f):FLinearColor(1,.92f,.72f));
    Label->SetShadowColorAndOpacity(FLinearColor(0,0,0,.9f));Label->SetShadowOffset({1,1});
    auto* CanvasSlot=Canvas->AddChildToCanvas(Label);CanvasSlot->SetAutoSize(true);CanvasSlot->SetAlignment({.5f,1});
    // Independent trajectories: new hits never move or reset an older number.
    static const FVector2D Points[]={{-36,0},{-18,-14},{0,-3},{20,-17},{38,-1}};
    FNumber N;N.Target=Target;N.Label=Label;N.LastAnchor=Anchor;
    N.RelativeAnchor=Target?Target->GetActorTransform().InverseTransformPosition(Anchor):Anchor;
    N.Offset=Points[Point]+FVector2D(bHealing?115:bIncoming?-115:bPeriodic?95:0,0);N.bIncoming=bIncoming;
    Numbers.Add(N);
    Label->SetVisibility(ESlateVisibility::Hidden); // Project before the first visible frame.
}
void UCelestDamageNumbers::NativeTick(const FGeometry& Geometry,float Delta)
{
    Super::NativeTick(Geometry,Delta);
    for(int32 I=Numbers.Num()-1;I>=0;--I)
    {
        auto& N=Numbers[I];N.Age+=Delta;
        auto* Label=N.Label.Get();
        if(!Label||N.Age>=CelestDamageNumbers::Lifetime)
        {if(Label)Label->RemoveFromParent();Numbers.RemoveAt(I);continue;}
        if(auto* Target=N.Target.Get())N.LastAnchor=Target->GetActorTransform().TransformPosition(N.RelativeAnchor);
        FVector2D Screen;
        const bool Visible=UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(GetOwningPlayer(),N.LastAnchor,Screen,true);
        const FVector2D View=Geometry.GetLocalSize();
        Screen+=N.Offset+FVector2D(0,-N.Age*24);
        const bool Inside=Visible&&Screen.X>24&&Screen.Y>24&&Screen.X<View.X-24&&Screen.Y<View.Y-24;
        Label->SetVisibility(Inside?ESlateVisibility::HitTestInvisible:ESlateVisibility::Hidden);
        Label->SetRenderOpacity(CelestDamageNumbers::Opacity(N.Age));
        if(auto* CanvasSlot=Cast<UCanvasPanelSlot>(Label->Slot))CanvasSlot->SetPosition(Screen);
    }
    const double Now=GetWorld()->GetTimeSeconds();
    Lanes.RemoveAll([&](const auto& L){return Now-L.LastUsed>4;});
}
