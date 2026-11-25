#include "CelestBuffStrip.h"
#include "CelestPlayerState.h"
#include "CelestSkillIcons.h"
#include "CelestUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/WrapBox.h"
#include "Components/SizeBox.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "GameFramework/GameStateBase.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
void AppendBuffValues(FString& Text, const FCelestSkillSummary& Skill, const FCelestActiveBuff& Buff)
{
    const int32 RankIndex = Buff.Level - 1;
    for (const auto& Column : Skill.TooltipRows)
    {
        if (!Column.Values.IsValidIndex(RankIndex) ||
            (!Column.Key.StartsWith(TEXT("stat.")) && !Column.Key.StartsWith(TEXT("effect.")) && Column.Key != TEXT("exchange")) ||
            Column.Key.EndsWith(TEXT(".skills")) || Column.Key.EndsWith(TEXT(".active")))
            continue;
        FString Value = Column.Values[RankIndex];
        if (Value.IsEmpty() || Value == TEXT("—"))
            continue;
        FString Label = Column.Label;
        if (Skill.Number == 240 && Column.Key == TEXT("effect.1"))
        {
            Label = TEXT("Einfrieren");
            Value = TEXT("+") + Value;
        }
        if (Column.Key.EndsWith(TEXT(".range")) && Buff.RolledDamage > 0)
            Value = TEXT("+") + FText::AsNumber(Buff.RolledDamage).ToString();
        Text += TEXT("\n") + Label + TEXT(" ") + Value;
    }
}
}

FString UCelestBuffStrip::FormatRemaining(double Seconds)
{
    const int32 Total=FMath::CeilToInt(FMath::Clamp(Seconds,0.,double(MAX_int32-1)));
    return FString::Printf(TEXT("%d:%02d"),Total/60,Total%60);
}
UTextBlock* UCelestBuffStrip::AttachTooltip(UWidgetTree& Tree, UWidget& Icon)
{
    auto* Tip = Tree.ConstructWidget<UBorder>();
    Tip->SetPadding(FMargin(12,8));
    Tip->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("0B1826")),4,CelestUi::Color(TEXT("344D60"))));
    auto* Text = Tree.ConstructWidget<UTextBlock>();
    Text->SetFont(CelestUi::CompactFont(13));
    Text->SetColorAndOpacity(CelestUi::Ink());
    Tip->AddChild(Text);
    Icon.SetToolTip(Tip);
    return Text;
}

void UCelestBuffStrip::NativeOnInitialized()
{
    Super::NativeOnInitialized();SetIsFocusable(false);SetVisibility(ESlateVisibility::SelfHitTestInvisible);
    Row=WidgetTree->ConstructWidget<UWrapBox>();WidgetTree->RootWidget=Row;
    Row->SetExplicitWrapSize(true);Row->SetWrapSize(Columns*IconSize+(Columns-1)*IconGap);Row->SetInnerSlotPadding({IconGap,2});
    Row->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
}
void UCelestBuffStrip::BindState(ACelestPlayerState* NewState)
{
    if(State.IsValid())State->StatsChanged.Remove(Changed);
    State=NewState;Changed.Reset();
    if(State.IsValid())Changed=State->StatsChanged.AddUObject(this,&UCelestBuffStrip::Refresh);
    Refresh();
}
void UCelestBuffStrip::NativeDestruct()
{
    if(State.IsValid())State->StatsChanged.Remove(Changed);Changed.Reset();
    if(GetWorld())GetWorld()->GetTimerManager().ClearTimer(CountdownTimer);
    Super::NativeDestruct();
}
void UCelestBuffStrip::Refresh()
{
    if(!Row||!GetWorld())return;
    const double Now=GetWorld()->GetGameState()?GetWorld()->GetGameState()->GetServerWorldTimeSeconds():GetWorld()->GetTimeSeconds();
    TSet<int32> Wanted;
    TArray<int32> WantedOrder;
    TArray<FCelestActiveBuff> Sorted;
    if(State.IsValid()&&State->bCharacterLoaded)
    {
        for(const auto& B:State->ActiveBuffs)
            if(B.Number>0&&FMath::IsFinite(B.Until)&&B.Until>Now)Sorted.Add(B);
        for(const auto& D:State->Debuffs)if(D.Number>0&&D.Until>Now)
        {
            auto* Existing=Sorted.FindByPredicate([&](const auto& B){return B.Number==-D.Number;});
            if(Existing)Existing->Until=FMath::Max(Existing->Until,D.Until);
            else {FCelestActiveBuff B;B.Number=-D.Number;B.Until=D.Until;Sorted.Add(B);}
        }
        Sorted.Sort([](const auto& A,const auto& B){return A.Until==B.Until?A.Number<B.Number:A.Until<B.Until;});
        for(const auto& B:Sorted)
        {
            if(B.Number==0||!FMath::IsFinite(B.Until)||B.Until<=Now||Wanted.Contains(B.Number))continue;
            if(Wanted.Num()>=MaximumIcons)break;
            Wanted.Add(B.Number);
            WantedOrder.Add(B.Number);
            if(!Icons.Contains(B.Number))
            {
                auto* Size=WidgetTree->ConstructWidget<USizeBox>();Size->SetWidthOverride(IconSize);Size->SetHeightOverride(IconSize);
                auto* Frame=WidgetTree->ConstructWidget<UBorder>();Size->AddChild(Frame);Frame->SetPadding(FMargin(1));
                Frame->SetBrush(CelestUi::Rounded(CelestUi::Color(TEXT("101F30")),0,CelestUi::Color(B.Number<0?TEXT("BE3D53"):TEXT("D8B77D")),1));
                Frame->SetVisibility(ESlateVisibility::Visible);
                auto* Icon=WidgetTree->ConstructWidget<UImage>();Icon->SetBrushFromTexture(CelestSkillIcon(FMath::Abs(B.Number)));
                Icon->SetVisibility(ESlateVisibility::HitTestInvisible);Frame->AddChild(Icon);
                Icons.Add(B.Number,Size);Tooltips.Add(B.Number,AttachTooltip(*WidgetTree,*Frame));
            }
            const auto* S=State->Skills.FindByPredicate([&](const auto& V){return V.Number==FMath::Abs(B.Number);});
            const FString Name=S&&!S->Name.IsEmpty()?S->Name:(FString(B.Number<0?TEXT("Debuff "):TEXT("Buff "))+FString::FromInt(FMath::Abs(B.Number)));
            FString Content = Name;
            if (B.Until != MAX_dbl)
                Content += TEXT(" · ") + FormatRemaining(B.Until - Now);
            if (S && B.Number > 0)
                AppendBuffValues(Content, *S, B);
            const FText Text=FText::FromString(Content);
            if(!Tooltips[B.Number]->GetText().EqualTo(Text))Tooltips[B.Number]->SetText(Text);
        }
    }
    TArray<int32> Removed;
    for(const auto& Pair:Icons)if(!Wanted.Contains(Pair.Key)){Row->RemoveChild(Pair.Value);Removed.Add(Pair.Key);}
    for(int32 Number:Removed){Icons.Remove(Number);Tooltips.Remove(Number);}
    // Expiration timestamps keep their order while counting down. Only a real
    // change (cast, refresh, expiry) rearranges the existing icon widgets.
    if(WantedOrder!=DisplayedOrder)
    {
        Row->ClearChildren();
        for(int32 Number:WantedOrder)Row->AddChildToWrapBox(Icons[Number]);
        DisplayedOrder=MoveTemp(WantedOrder);
    }
    SetVisibility(Icons.IsEmpty()?ESlateVisibility::Collapsed:ESlateVisibility::SelfHitTestInvisible);
    if(Icons.IsEmpty())GetWorld()->GetTimerManager().ClearTimer(CountdownTimer);
    else if(!GetWorld()->GetTimerManager().IsTimerActive(CountdownTimer))
        GetWorld()->GetTimerManager().SetTimer(CountdownTimer,this,&UCelestBuffStrip::Refresh,.25f,true);
}
