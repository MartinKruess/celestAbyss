#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestBuffStrip.h"
#include "CelestBuffTooltip.h"
#include "CelestCreature.h"
#include "CelestTargetWidget.h"
#include "CelestCharacterWidget.h"
#include "CelestPlayerState.h"
#include "CelestCharacterHudLayout.h"
#include "Components/WrapBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "WidgetBlueprint.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Engine/World.h"
#include "TimerManager.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestBuffStripTest,"Celest.BuffStrip.Display",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestBuffStripTest::RunTest(const FString&)
{
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    auto* BP=Cast<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(UCelestBuffStrip::StaticClass(),GetTransientPackage(),MakeUniqueObjectName(GetTransientPackage(),UWidgetBlueprint::StaticClass(),TEXT("BuffStripFixture")),BPTYPE_Normal,UWidgetBlueprint::StaticClass(),UWidgetBlueprintGeneratedClass::StaticClass()));
    BP->bCanCallInitializedWithoutPlayerContext=true;FKismetEditorUtilities::CompileBlueprint(BP);
    auto* Strip=CreateWidget<UCelestBuffStrip>(World,BP->GeneratedClass.Get());Strip->TakeWidget();
    auto* State=World->SpawnActor<ACelestPlayerState>();State->bCharacterLoaded=true;Strip->BindState(State);
    TestEqual(TEXT("No placeholders when no buffs are active"),Strip->Row->GetChildrenCount(),0);
    TestEqual(TEXT("Empty strip is hidden"),Strip->GetVisibility(),ESlateVisibility::Collapsed);
    FCelestSkillSummary Skill;Skill.Number=191;Skill.Name=TEXT("Flinke Füße");Skill.LearnedLevel=2;
    Skill.TooltipCategory=TEXT("Gruppenbuff");
    Skill.Description=TEXT("Erhöht vorübergehend die physische und magische Verteidigung naher Verbündeter.");
    FCelestSkillValueColumn Speed;Speed.Key=TEXT("stat.movementSpeed");Speed.Label=TEXT("Lauftempo");
    Speed.Values={TEXT("+1 cm/s"),TEXT("+5,5 cm/s")};Skill.TooltipRows.Add(Speed);
    FCelestSkillValueColumn Defense;Defense.Key=TEXT("stat.pdef");Defense.Label=TEXT("Physische Verteidigung");
    Defense.Values={TEXT("-5 %"),TEXT("-10 %")};Skill.TooltipRows.Add(Defense);
    FCelestSkillValueColumn Cost;Cost.Key=TEXT("cost.mana");Cost.Label=TEXT("Manakosten");
    Cost.Values={TEXT("10 MP"),TEXT("20 MP")};Skill.TooltipRows.Add(Cost);State->Skills.Add(Skill);
    FCelestActiveBuff B;B.Number=191;B.Level=1;B.Until=World->GetTimeSeconds()+65;State->ActiveBuffs.Add(B);
    State->StatsChanged.Broadcast();
    TestEqual(TEXT("Replicated change displays the buff"),Strip->Row->GetChildrenCount(),1);
    TestEqual(TEXT("Hover can reach the icons"),Strip->GetVisibility(),ESlateVisibility::SelfHitTestInvisible);
    auto* Tooltip=Strip->Tooltips[191].Get();
    TestEqual(TEXT("Title is displayed separately"),Tooltip->Title->GetText().ToString(),Skill.Name);
    TestEqual(TEXT("Group buffs have their own label"),Tooltip->Category->GetText().ToString(),Skill.TooltipCategory);
    TestEqual(TEXT("Description reuses the catalog summary"),Tooltip->Description->GetText().ToString(),Skill.Description);
    TestEqual(TEXT("Countdown is displayed separately"),Tooltip->Timer->GetText().ToString(),FString(TEXT("01:05")));
    TestEqual(TEXT("Activation cost is excluded"),Tooltip->Rows->GetChildrenCount(),2);
    auto* Positive=CastChecked<UTextBlock>(Tooltip->Rows->GetChildAt(0));
    auto* Negative=CastChecked<UTextBlock>(Tooltip->Rows->GetChildAt(1));
    Tooltip->TakeWidget();
    Tooltip->ForceLayoutPrepass();
    TestTrue(TEXT("Wrapped summary reserves height above the first effect row"),
        Tooltip->Description->GetDesiredSize().Y > Positive->GetDesiredSize().Y);
    TestEqual(TEXT("Positive value uses the active rank"),Positive->GetText().ToString(),FString(TEXT("+1 cm/s Lauftempo")));
    TestEqual(TEXT("Negative value retains its sign"),Negative->GetText().ToString(),FString(TEXT("−5 % Physische Verteidigung")));
    const auto PositiveColor=Positive->GetColorAndOpacity().GetSpecifiedColor();
    const auto NegativeColor=Negative->GetColorAndOpacity().GetSpecifiedColor();
    TestTrue(TEXT("Positive is green and negative is red"),PositiveColor.G>PositiveColor.R && NegativeColor.R>NegativeColor.G);
    const auto* ExistingIcon=Strip->Icons[191].Get();
    State->ActiveBuffs[0].Until=World->GetTimeSeconds()+600;State->StatsChanged.Broadcast();
    TestTrue(TEXT("Refresh retains the hovered icon"),Strip->Icons[191].Get()==ExistingIcon);
    TestEqual(TEXT("Refresh updates the visible tooltip"),Tooltip->Timer->GetText().ToString(),FString(TEXT("10:00")));
    TestTrue(TEXT("Countdown updates retain the value widgets"),Tooltip->Rows->GetChildAt(0)==Positive);
    TestTrue(TEXT("Clicks are consumed rather than sent to gameplay"),Strip->NativeOnMouseButtonDown(FGeometry(),FPointerEvent()).IsEventHandled());
    TestTrue(TEXT("Double clicks are consumed"),Strip->NativeOnMouseButtonDoubleClick(FGeometry(),FPointerEvent()).IsEventHandled());
    TestEqual(TEXT("Clicks cannot dismiss the buff"),State->ActiveBuffs.Num(),1);
    State->ActiveBuffs[0].Until=World->GetTimeSeconds()-1;Strip->Refresh();
    TestEqual(TEXT("Expiry removes the icon"),Strip->Icons.Num(),0);
    TestFalse(TEXT("Empty strip stops its countdown timer"),World->GetTimerManager().IsTimerActive(Strip->CountdownTimer));
    State->ActiveBuffs.Reset();
    FCelestSkillSummary Permafrost;Permafrost.Number=240;Permafrost.Name=TEXT("Permafrost");
    FCelestSkillValueColumn Freeze;Freeze.Key=TEXT("effect.1");Freeze.Label=TEXT("Zusätzliche Einfrierchance");
    Freeze.Values={TEXT("1 %")};Permafrost.TooltipRows.Add(Freeze);State->Skills.Add(Permafrost);
    FCelestActiveBuff Toggle;Toggle.Number=240;Toggle.Level=1;Toggle.Until=MAX_dbl;State->ActiveBuffs.Add(Toggle);
    State->StatsChanged.Broadcast();
    const auto* ToggleTooltip=Strip->Tooltips[240].Get();
    TestEqual(TEXT("Toggle uses the infinity marker"),ToggleTooltip->Timer->GetText().ToString(),FString(TEXT("∞")));
    TestEqual(TEXT("Toggle defaults to self buff"),ToggleTooltip->Category->GetText().ToString(),FString(TEXT("Selbstbuff")));
    TestEqual(TEXT("Unspecified description takes up no space"),ToggleTooltip->Description->GetVisibility(),ESlateVisibility::Collapsed);
    TestEqual(TEXT("Toggle still shows its effect"),CastChecked<UTextBlock>(ToggleTooltip->Rows->GetChildAt(0))->GetText().ToString(),
        FString(TEXT("+1 % Einfrieren")));
    State->ActiveBuffs.Reset();
    for(int32 I=1;I<=18;++I){B.Number=I;B.Until=World->GetTimeSeconds()+200-I;State->ActiveBuffs.Add(B);}
    State->StatsChanged.Broadcast();
    TestEqual(TEXT("Two rows of eight, with no extra row"),Strip->Row->GetChildrenCount(),16);
    TestEqual(TEXT("Eight larger icon widths and seven gaps"),Strip->Row->GetWrapSize(),298.f);
    TestEqual(TEXT("Six unit horizontal and two unit row spacing"),Strip->Row->GetInnerSlotPadding(),FVector2D(6,2));
    for(const auto& Pair:Strip->Icons){TestEqual(TEXT("Slightly larger icon width"),Pair.Value->GetWidthOverride(),32.f);TestEqual(TEXT("Slightly larger icon height"),Pair.Value->GetHeightOverride(),32.f);}
    TestEqual(TEXT("Shortest remaining buff is first despite input order"),Strip->DisplayedOrder[0],18);
    TestFalse(TEXT("Longest two buffs stay outside the visible sixteen"),Strip->Icons.Contains(1)||Strip->Icons.Contains(2));
    TestTrue(TEXT("First row starts with shortest icon"),Strip->Row->GetChildAt(0)==Strip->Icons[18]);
    State->ActiveBuffs.Last().Until=World->GetTimeSeconds()+600;State->StatsChanged.Broadcast();
    TestEqual(TEXT("Recasting moves the next expiring buff to the front"),Strip->DisplayedOrder[0],17);
    TestFalse(TEXT("Renewed long buff leaves visible subset"),Strip->Icons.Contains(18));
    TestTrue(TEXT("Next shortest hidden buff fills the released space"),Strip->Icons.Contains(2));
    auto OrderBeforeTick=Strip->DisplayedOrder;Strip->Refresh();TestTrue(TEXT("Countdown alone never reshuffles icons"),OrderBeforeTick==Strip->DisplayedOrder);
    for(auto& Buff:State->ActiveBuffs)Buff.Until=World->GetTimeSeconds()+60;
    State->StatsChanged.Broadcast();TestEqual(TEXT("Equal expiry is ordered deterministically"),Strip->DisplayedOrder[0],1);
    TestEqual(TEXT("Fractional seconds round up"),UCelestBuffTooltip::FormatRemaining(.1),FString(TEXT("00:01")));
    TestEqual(TEXT("No negative duration"),UCelestBuffTooltip::FormatRemaining(-2),FString(TEXT("00:00")));
    State->ActiveBuffs.Reset();
    FCelestCreatureDebuff D;D.Number=191;D.Until=World->GetTimeSeconds()+5;State->Debuffs.Add(D);
    D.Key=TEXT("second-effect");D.Until+=1;State->Debuffs.Add(D);State->StatsChanged.Broadcast();
    TestEqual(TEXT("Player debuffs appear once per skill"),Strip->Icons.Num(),1);
    TestTrue(TEXT("Debuff cannot collide with buff icon identity"),Strip->Icons.Contains(-191)&&!Strip->Icons.Contains(191));
    const auto* DebuffTooltip=Strip->Tooltips[-191].Get();
    TestEqual(TEXT("Player debuff tooltip uses skill name"),DebuffTooltip->Title->GetText().ToString(),Skill.Name);
    TestEqual(TEXT("Player debuff does not display skill-catalog buff rows"),DebuffTooltip->Rows->GetChildrenCount(),0);
    State->Debuffs.Reset();State->StatsChanged.Broadcast();TestTrue(TEXT("Removed player debuff disappears"),Strip->Icons.IsEmpty());
    Strip->BindState(nullptr);TestEqual(TEXT("Departure clears the strip"),Strip->Icons.Num(),0);
    auto* TargetBP=Cast<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(UCelestTargetWidget::StaticClass(),
        GetTransientPackage(),MakeUniqueObjectName(GetTransientPackage(),UWidgetBlueprint::StaticClass(),TEXT("TargetDebuffFixture")),
        BPTYPE_Normal,UWidgetBlueprint::StaticClass(),UWidgetBlueprintGeneratedClass::StaticClass()));
    TargetBP->bCanCallInitializedWithoutPlayerContext=true;FKismetEditorUtilities::CompileBlueprint(TargetBP);
    auto* TargetHud=CreateWidget<UCelestTargetWidget>(World,TargetBP->GeneratedClass.Get());TargetHud->TakeWidget();
    auto* Creature=World->SpawnActor<ACelestCreature>();Creature->InitializeCreature(1,100,0,0);
    FCelestCreatureDebuff Slow;Slow.Number=239;Slow.Kind=TEXT("stat");Slow.Stat=TEXT("movementSpeed");
    Slow.Value=.1;Slow.Until=World->GetTimeSeconds()+3;
    FCelestCreatureDebuff TargetFreeze=Slow;TargetFreeze.Kind=TEXT("freeze");TargetFreeze.Until=World->GetTimeSeconds()+1;
    Creature->Debuffs={Slow,TargetFreeze};
    TargetHud->BindTarget(Creature);
    if(TestEqual(TEXT("Effects from one source and skill share a card"),TargetHud->DebuffCards.Num(),1))
    {
        auto* Card=TargetHud->DebuffCards[0].Get();
        TestEqual(TEXT("Target hover uses the longest remaining duration"),Card->Timer->GetText().ToString(),FString(TEXT("00:03")));
        if(TestEqual(TEXT("Both independent effects are visible"),Card->Rows->GetChildrenCount(),2))
        {
            TestEqual(TEXT("Target hover shows the applied slow"),CastChecked<UTextBlock>(Card->Rows->GetChildAt(0))->GetText().ToString(),
                FString(TEXT("−10 % Bewegungstempo")));
            TestEqual(TEXT("Shorter effects have their own remaining time"),CastChecked<UTextBlock>(Card->Rows->GetChildAt(1))->GetText().ToString(),
                FString(TEXT("Eingefroren · 00:01")));
        }
        Creature->Debuffs.Pop();TargetHud->RefreshDebuffs();
        TestTrue(TEXT("Expiring one effect updates the open card in place"),TargetHud->DebuffCards[0].Get()==Card);
        TestEqual(TEXT("Expired effect is removed from the card"),Card->Rows->GetChildrenCount(),1);
    }
    World->DestroyWorld(false);return true;
}
#endif
