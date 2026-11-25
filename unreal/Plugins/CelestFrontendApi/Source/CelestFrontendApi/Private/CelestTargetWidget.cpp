#include "CelestTargetWidget.h"
#include "CelestBuffTooltip.h"
#include "CelestCreature.h"
#include "CelestPlayerState.h"
#include "CelestSkillIcons.h"
#include "CelestUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Border.h"
#include "Components/SizeBox.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Components/ProgressBar.h"
#include "Components/WrapBox.h"
#include "Components/Image.h"
#include "GameFramework/GameStateBase.h"
#include "Engine/World.h"

namespace
{
struct FDebuffGroup
{
    const FCelestCreatureDebuff* Longest;
    TArray<const FCelestCreatureDebuff*,TInlineAllocator<4>> Effects;
};

FString NumberText(double Value)
{
    FNumberFormattingOptions Format;
    Format.SetMaximumFractionalDigits(2);
    return FText::AsNumber(Value, &Format).ToString();
}

void AppendEffectRows(TArray<TPair<FString,FString>>& Rows, const FCelestCreatureDebuff& Effect,
                      double Now, double GroupEnd)
{
    static const TMap<FName, const TCHAR*> Stats{
        {TEXT("physicalAttack"),TEXT("Physischer Angriff")}, {TEXT("magicalAttack"),TEXT("Magischer Angriff")},
        {TEXT("physicalDefense"),TEXT("Physische Verteidigung")}, {TEXT("magicalDefense"),TEXT("Magische Verteidigung")},
        {TEXT("attackSpeed"),TEXT("Angriffstempo")}, {TEXT("movementSpeed"),TEXT("Bewegungstempo")},
        {TEXT("accuracy"),TEXT("Genauigkeit")}
    };
    static const TMap<FName, const TCHAR*> Controls{
        {TEXT("freeze"),TEXT("Eingefroren")}, {TEXT("root"),TEXT("Bewegung blockiert")},
        {TEXT("stun"),TEXT("Betäubt")}, {TEXT("dazed"),TEXT("Benommen")},
        {TEXT("paralysis"),TEXT("Gelähmt")}, {TEXT("spellSuppression"),TEXT("Zauber unterdrückt")},
        {TEXT("taunt"),TEXT("Zum Angriff auf die Quelle gezwungen")}
    };
    const FString Time = Effect.Until < GroupEnd ? TEXT(" · ") + UCelestBuffTooltip::FormatRemaining(Effect.Until-Now) : FString();
    const auto Add = [&Rows, &Time](const TCHAR* Label, const FString& Value)
    {
        Rows.Emplace(FString(Label)+Time, Value);
    };
    if (Effect.DamagePerTick > 0.)
        Add(Effect.Status==TEXT("poison") ? TEXT("Vergiftung · Grundschaden pro Tick") : TEXT("Grundschaden pro Tick"),
            NumberText(Effect.DamagePerTick));
    const auto Stat = Stats.Find(Effect.Stat);
    if (Stat && Effect.Value>0. && (Effect.Kind==TEXT("stat") || Effect.Kind==TEXT("flatStat")))
        Add(*Stat, Effect.Kind==TEXT("stat") ? TEXT("−")+NumberText(Effect.Value*100.)+TEXT(" %") : TEXT("−")+NumberText(Effect.Value));
    if (Effect.AttackSlow>0.)
        Add(TEXT("Angriffstempo"), TEXT("−")+NumberText(Effect.AttackSlow*100.)+TEXT(" %"));
    if (Effect.MovementSlow>0.)
        Add(TEXT("Bewegungstempo"), TEXT("−")+NumberText(Effect.MovementSlow*100.)+TEXT(" %"));
    if (const auto Control = Controls.Find(Effect.Kind))
        Add(*Control, FString());
    if (Effect.Kind==TEXT("lightVulnerability") || Effect.Kind==TEXT("electricVulnerability"))
        Add(Effect.Kind==TEXT("lightVulnerability") ? TEXT("Mehr erlittener Lichtschaden") : TEXT("Mehr erlittener Blitzschaden"),
            NumberText(Effect.Value*100.)+TEXT(" %"));
    if (Effect.Kind==TEXT("reduction"))
        Add(TEXT("Schadensreduktion"), TEXT("+")+NumberText(Effect.Value*100.)+TEXT(" %"));
    if (Effect.Kind==TEXT("replay"))
        Add(TEXT("Wiederholter Schaden bei Ablauf"), NumberText(Effect.Value*100.)+TEXT(" %"));
    if (Effect.Status==TEXT("curse"))
        Add(TEXT("Verflucht"), FString());
}
}

void UCelestTargetWidget::NativeOnInitialized()
{
    Super::NativeOnInitialized();
    auto* Canvas=WidgetTree->ConstructWidget<UCanvasPanel>();Canvas->SetVisibility(ESlateVisibility::SelfHitTestInvisible);WidgetTree->RootWidget=Canvas;
    auto* Size=WidgetTree->ConstructWidget<USizeBox>(); Size->SetWidthOverride(320);
    auto* Anchor=Canvas->AddChildToCanvas(Size); Anchor->SetAnchors(FAnchors(.5f,0));
    Anchor->SetAlignment({.5f,0}); Anchor->SetPosition({0,24}); Anchor->SetAutoSize(true);
    auto* Panel=WidgetTree->ConstructWidget<UBorder>(); Panel->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("101F30")),8,CelestUi::Stamina()));
    Panel->SetPadding(FMargin(12,8)); Size->AddChild(Panel);
    auto* Column=WidgetTree->ConstructWidget<UVerticalBox>(); Panel->AddChild(Column);
    NameLabel=WidgetTree->ConstructWidget<UTextBlock>(); NameLabel->SetFont(CelestUi::HeadingFont(14));
    NameLabel->SetColorAndOpacity(CelestUi::Ink()); NameLabel->SetJustification(ETextJustify::Center);
    Column->AddChildToVerticalBox(NameLabel)->SetPadding(FMargin(0,0,0,6));
    auto* BarSize=WidgetTree->ConstructWidget<USizeBox>(); BarSize->SetHeightOverride(22); Column->AddChildToVerticalBox(BarSize);
    auto* Overlay=WidgetTree->ConstructWidget<UOverlay>(); BarSize->AddChild(Overlay);
    HealthBar=WidgetTree->ConstructWidget<UProgressBar>();
    FProgressBarStyle Style; Style.SetBackgroundImage(CelestUi::Rounded(CelestUi::Color(TEXT("07111C")),3,FLinearColor::Transparent,0));
    Style.SetFillImage(CelestUi::Rounded(FLinearColor::White,3,FLinearColor::Transparent,0)); HealthBar->SetWidgetStyle(Style);
    HealthBar->SetFillColorAndOpacity(CelestUi::Color(TEXT("BE3D53")));
    auto* BarSlot=Overlay->AddChildToOverlay(HealthBar); BarSlot->SetHorizontalAlignment(HAlign_Fill); BarSlot->SetVerticalAlignment(VAlign_Fill);
    HealthLabel=WidgetTree->ConstructWidget<UTextBlock>(); HealthLabel->SetFont(CelestUi::CompactFont(12)); HealthLabel->SetColorAndOpacity(CelestUi::Ink());
    auto* TextSlot=Overlay->AddChildToOverlay(HealthLabel); TextSlot->SetHorizontalAlignment(HAlign_Center); TextSlot->SetVerticalAlignment(VAlign_Center);
    DebuffRow=WidgetTree->ConstructWidget<UWrapBox>();DebuffRow->SetInnerSlotPadding(FVector2D(4,4));DebuffRow->SetExplicitWrapSize(true);DebuffRow->SetWrapSize(296);
    Column->AddChildToVerticalBox(DebuffRow)->SetPadding(FMargin(0,5,0,0));
    Refresh();
}
void UCelestTargetWidget::BindTarget(ACelestCreature* Target)
{
    if(ObservedTarget.IsValid()) ObservedTarget->Changed.Remove(ChangedHandle);
    ObservedTarget=Target;DebuffLayout.Empty();if(DebuffRow)DebuffRow->ClearChildren();DebuffTimes.Reset();DebuffCards.Reset();
    if(Target) ChangedHandle=Target->Changed.AddUObject(this,&UCelestTargetWidget::Refresh);
    Refresh();
}
void UCelestTargetWidget::Refresh()
{
    auto* Target=ObservedTarget.Get();
    SetVisibility(Target?ESlateVisibility::SelfHitTestInvisible:ESlateVisibility::Collapsed);
    if(!Target || !HealthBar) return;
    NameLabel->SetText(FText::FromString(FString::Printf(TEXT("Ziel %d · Level %d"),Target->TargetNumber,Target->Level)));
    HealthBar->SetPercent(Target->Health/Target->MaxHealth);
    FNumberFormattingOptions Format; Format.SetMaximumFractionalDigits(0); Format.SetRoundingMode(ERoundingMode::ToNegativeInfinity);
    HealthLabel->SetText(FText::FromString(FText::AsNumber(Target->Health,&Format).ToString()+TEXT(" / ")+FText::AsNumber(Target->MaxHealth,&Format).ToString()));
    RefreshDebuffs();
}
void UCelestTargetWidget::NativeTick(const FGeometry& Geometry,float Seconds)
{
    Super::NativeTick(Geometry,Seconds);NextDebuffRefresh-=Seconds;
    if(NextDebuffRefresh<=0){NextDebuffRefresh=.1;RefreshDebuffs();}
}
void UCelestTargetWidget::RefreshDebuffs()
{
    const auto* Target=ObservedTarget.Get();if(!Target||!DebuffRow)return;
    const double Now=GetWorld()->GetGameState()?GetWorld()->GetGameState()->GetServerWorldTimeSeconds():GetWorld()->GetTimeSeconds();
    TArray<FDebuffGroup> Sorted;
    for(const auto& D:Target->Debuffs)if(D.Until>Now)
    {
        auto* Group=Sorted.FindByPredicate([&](const auto& V){
            return V.Longest->Number==D.Number && V.Longest->SourceActor==D.SourceActor && V.Longest->SourceName==D.SourceName;});
        if(!Group) Group=&Sorted.Add_GetRef({&D,{}});
        Group->Effects.Add(&D);
        if(Group->Longest->Until<D.Until) Group->Longest=&D;
    }
    Sorted.Sort([](const auto& A,const auto& B){
        const auto* L=A.Longest;const auto* R=B.Longest;
        return L->Until!=R->Until?L->Until<R->Until:L->Number!=R->Number?L->Number<R->Number:L->SourceName<R->SourceName;});
    FString Layout;
    for(const auto& Group:Sorted)
    {
        const auto* D=Group.Longest;
        Layout+=FString::Printf(TEXT("%d:%u:%s;"),D->Number,D->SourceActor?D->SourceActor->GetUniqueID():0,*D->SourceName);
    }
    if(Layout!=DebuffLayout)
    {
        DebuffLayout=Layout;DebuffRow->ClearChildren();DebuffTimes.Reset();DebuffCards.Reset();
        for(const auto& Group:Sorted)
        {
            const auto* D=Group.Longest;
            auto* Size=WidgetTree->ConstructWidget<USizeBox>();Size->SetWidthOverride(32);Size->SetHeightOverride(36);
            auto* Frame=WidgetTree->ConstructWidget<UBorder>();
            const bool Own=GetOwningPlayer()&&D->Source==GetOwningPlayer()->GetPlayerState<ACelestPlayerState>();
            Frame->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("101F30")),3,Own?CelestUi::Experience():CelestUi::Muted()));Frame->SetPadding(FMargin(2));Size->AddChild(Frame);
            DebuffCards.Add(UCelestBuffTooltip::Attach(*WidgetTree,*Frame,D->Number));
            auto* Overlay=WidgetTree->ConstructWidget<UOverlay>();Frame->AddChild(Overlay);
            auto* Image=WidgetTree->ConstructWidget<UImage>();Image->SetBrushFromTexture(CelestSkillIcon(D->Number));
            Image->SetVisibility(ESlateVisibility::HitTestInvisible);auto* P=Overlay->AddChildToOverlay(Image);P->SetHorizontalAlignment(HAlign_Fill);P->SetVerticalAlignment(VAlign_Fill);
            auto* Text=WidgetTree->ConstructWidget<UTextBlock>();Text->SetFont(CelestUi::CompactFont(11,true));Text->SetShadowOffset({1,1});Text->SetShadowColorAndOpacity(FLinearColor::Black);Text->SetVisibility(ESlateVisibility::HitTestInvisible);
            auto* TimerSlot=Overlay->AddChildToOverlay(Text);TimerSlot->SetHorizontalAlignment(HAlign_Center);TimerSlot->SetVerticalAlignment(VAlign_Bottom);DebuffTimes.Add(Text);
            DebuffRow->AddChildToWrapBox(Size);
        }
    }
    const auto* State=GetOwningPlayer()?GetOwningPlayer()->GetPlayerState<ACelestPlayerState>():nullptr;
    for(int32 I=0;I<Sorted.Num();++I)
    {
        const auto& Group=Sorted[I];
        const auto* D=Group.Longest;
        const double Remaining=D->Until-Now;
        DebuffTimes[I]->SetText(FText::AsNumber(FMath::CeilToInt(Remaining)));
        const auto* Skill=State?State->Skills.FindByPredicate([&](const auto& V){return V.Number==D->Number;}):nullptr;
        TArray<TPair<FString,FString>> Rows;
        for(const auto* Effect:Group.Effects) AppendEffectRows(Rows,*Effect,Now,D->Until);
        FString Name=Skill && !Skill->Name.IsEmpty() ? Skill->Name :
            FString::Printf(TEXT("Skill %d"),D->Number);
        DebuffCards[I]->Update(Name,TEXT("Debuff"),FString(),Remaining,Rows);
    }
    DebuffRow->SetVisibility(Sorted.IsEmpty()?ESlateVisibility::Collapsed:ESlateVisibility::SelfHitTestInvisible);
}
void UCelestTargetWidget::NativeDestruct()
{
    if(ObservedTarget.IsValid()) ObservedTarget->Changed.Remove(ChangedHandle);
    Super::NativeDestruct();
}
