#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestPlayTypes.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestToolbarSwapTest,"Celest.Toolbar.Swapping",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestToolbarSwapTest::RunTest(const FString&)
{
    FCelestPlayState S;TArray<FCelestSkillSummary> Catalog;
    for(int32 Number:{11,19,94,133}){FCelestSkillSummary Skill;Skill.Number=Number;Skill.Type=TEXT("skill");Skill.bLearnedLevelKnown=true;Skill.LearnedLevel=1;Catalog.Add(Skill);}
    auto Assign=[&](int32 N,int32 B,int32 I){return CelestToolbarSkills::Assign(S,Catalog,N,B,I);};
    auto At=[&](int32 B,int32 I){const auto* P=S.ToolbarSkills.FindByPredicate([=](const auto& V){return V.Bar==B&&V.Index==I;});return P?P->Number:0;};
    TestTrue(TEXT("Place first skill"),Assign(11,1,0));TestTrue(TEXT("Place second skill"),Assign(19,1,1));
    TestTrue(TEXT("Occupied skill slots swap"),Assign(11,1,1));TestEqual(TEXT("Displaced skill moves to source"),At(1,0),19);TestEqual(TEXT("Dragged skill moves to destination"),At(1,1),11);
    TestEqual(TEXT("Both bindings retained"),S.ToolbarSkills.Num(),2);
    TestTrue(TEXT("Repeated request is idempotent"),Assign(11,1,1));TestEqual(TEXT("Repeat does not swap back"),At(1,0),19);
    TestTrue(TEXT("Swap back"),Assign(19,1,1));TestEqual(TEXT("First skill restored"),At(1,0),11);
    TestTrue(TEXT("Move to empty slot"),Assign(11,0,0));TestEqual(TEXT("Source becomes empty"),At(1,0),0);
    TestTrue(TEXT("Cross-row swap"),Assign(19,0,0));TestEqual(TEXT("Displaced F-row skill survives in number row"),At(1,1),11);
    S.ToolbarSettings.bIsLocked=true;TestFalse(TEXT("Lock forbids swapping"),Assign(11,0,0));TestEqual(TEXT("Lock leaves target unchanged"),At(0,0),19);S.ToolbarSettings.bIsLocked=false;
    TestTrue(TEXT("Pet command placed in restricted dock"),Assign(133,2,0));
    TestFalse(TEXT("Swap rejected if displaced normal skill cannot enter restricted source dock"),Assign(133,0,0));
    TestEqual(TEXT("Rejected swap retains pet command"),At(2,0),133);TestEqual(TEXT("Rejected swap retains normal skill"),At(0,0),19);
    TestTrue(TEXT("New skill from tree still replaces destination"),Assign(94,0,0));TestEqual(TEXT("New skill bound"),At(0,0),94);
    return true;
}
#endif
