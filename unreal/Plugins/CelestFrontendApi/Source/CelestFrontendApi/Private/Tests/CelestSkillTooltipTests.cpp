#include "CelestSkillTooltipWidget.h"
#include "CelestUiStyle.h"
#include "Blueprint/WidgetTree.h"
#include "Components/TextBlock.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestSkillTooltipTest,"Celest.FrontendApi.SkillTooltip",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestSkillTooltipTest::RunTest(const FString&)
{
    auto* Widget=NewObject<UCelestSkillTooltipWidget>(); Widget->Initialize(); const auto Slate=Widget->TakeWidget();
    FCelestSkillSummary Skill; Skill.Number=1; Skill.Name=TEXT("Erleuchtung"); Skill.Type=TEXT("passive");
    Skill.Description=TEXT("Stärkt dauerhaft Intelligenz, Willenskraft und Manaregeneration."); Skill.TooltipCategory=TEXT("Passiv · Aurora");
    Skill.MaximumLevel=20; Skill.MinimumCharacterLevel=1; Skill.bLearnedLevelKnown=true; Skill.RankCosts.Init(1,20);
    FCelestSkillValueColumn Int; Int.Key=TEXT("stat.int"); Int.Label=TEXT("Intelligenz");
    for(int32 I=1;I<=20;++I) Int.Values.Add(I%2?FString::Printf(TEXT("+%d,5"),I/2):FString::Printf(TEXT("+%d"),I/2));
    Skill.TooltipRows.Add(Int);
    FCelestSkillSummary Parent; Parent.Number=201; Parent.Name=TEXT("Waffentraining"); Parent.bLearnedLevelKnown=true; Parent.LearnedLevel=1;
    FCelestLearnedSkill Need; Need.Number=201; Need.Level=2; Skill.Requirements.Add(Need);
    Widget->Configure(Skill,1,0,{Parent});
    TestTrue(TEXT("Unlearned tooltip previews rank one"),Widget->PlainText().Contains(TEXT("Vorschau auf Stufe 1"))&&Widget->PlainText().Contains(TEXT("Intelligenz: +0,5")));
    TestTrue(TEXT("Missing predecessor is marked unmet"),Widget->PlainText().Contains(TEXT("✗ Waffentraining Stufe 2")));
    TestTrue(TEXT("Missing points are marked unmet"),Widget->PlainText().Contains(TEXT("✗ 1 Skillpunkte")));
    bool bRed=false; Widget->WidgetTree->ForEachWidget([&bRed](UWidget* W){if(auto* T=Cast<UTextBlock>(W);T&&T->GetText().ToString()==TEXT("Nicht erfüllt")) bRed|=T->GetColorAndOpacity().GetSpecifiedColor().Equals(CelestUi::Error());});
    TestTrue(TEXT("Unmet requirements actually render red"),bRed);
    Skill.LearnedLevel=7; Parent.LearnedLevel=2; Widget->Configure(Skill,1,10,{Parent});
    TestTrue(TEXT("Learned tooltip displays current rank"),Widget->PlainText().Contains(TEXT("Aktuelle Skillwerte"))&&Widget->PlainText().Contains(TEXT("Intelligenz: +3,5")));
    TestTrue(TEXT("Next rank shows the actual change"),Widget->PlainText().Contains(TEXT("Nächste Stufe (8)"))&&Widget->PlainText().Contains(TEXT("+3,5 → +4")));
    TestTrue(TEXT("Learned predecessor is green and fulfilled"),Widget->PlainText().Contains(TEXT("✓ Waffentraining Stufe 2")));
    bool bGreen=false; Widget->WidgetTree->ForEachWidget([&bGreen](UWidget* W){if(auto* T=Cast<UTextBlock>(W);T&&T->GetText().ToString()==TEXT("Erfüllt")) bGreen|=T->GetColorAndOpacity().GetSpecifiedColor().Equals(CelestUi::Accent());});
    TestTrue(TEXT("Met requirements actually render green"),bGreen);
    Skill.LearnedLevel=20; Widget->Configure(Skill,1,10,{Parent});
    TestTrue(TEXT("Maximum rank shows its final bonus"),Widget->PlainText().Contains(TEXT("Intelligenz: +10")));
    TestTrue(TEXT("Maximum rank has an explicit completion state"),Widget->PlainText().Contains(TEXT("Maximale Skillstufe erreicht")));
    TestFalse(TEXT("Maximum rank hides next-rank section"),Widget->PlainText().Contains(TEXT("Nächste Stufe")));
    TestFalse(TEXT("Maximum rank hides purchase requirements"),Widget->PlainText().Contains(TEXT("Voraussetzungen")));
    return true;
}
#endif
