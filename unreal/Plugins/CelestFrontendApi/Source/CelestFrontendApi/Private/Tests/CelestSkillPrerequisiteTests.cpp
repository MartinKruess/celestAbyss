#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestPlayTypes.h"
#include "CelestSkillTooltipWidget.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestSkillPrerequisiteTest,"Celest.Skills.FractionalPrerequisites",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestSkillPrerequisiteTest::RunTest(const FString&)
{
    FCelestSkillSummary Parent;Parent.Number=1;Parent.MaximumLevel=20;Parent.bLearnedLevelKnown=true;
    FCelestSkillSummary Child;Child.Number=2;Child.MaximumLevel=10;Child.bLearnedLevelKnown=true;Child.bFractionalPrerequisites=true;
    Child.MinimumCharacterLevel=6;Child.DefinedLearningRanks=10;Child.RankCosts.Init(1,10);
    FCelestLearnedSkill R;R.Number=1;R.Level=5;Child.Requirements.Add(R);
    for(int32 Max:{1,2,3,5,6,10,15,20})
    {
        Parent.MaximumLevel=Max;Parent.bRaceCore=false;Child.LearnedLevel=0;
        TestEqual(TEXT("Quarter is rounded up"),Child.RequiredRank(R,{Parent}),(Max+3)/4);
        Parent.LearnedLevel=(Max+3)/4-1;TestFalse(TEXT("Below quarter remains locked"),Child.PrerequisitesMet({Parent}));
        Parent.LearnedLevel=(Max+3)/4;TestTrue(TEXT("Quarter unlocks first rank"),Child.PrerequisitesMet({Parent}));
        Child.LearnedLevel=4;TestEqual(TEXT("Rank five stays in lower half"),Child.RequiredRank(R,{Parent}),(Max+3)/4);
        Child.LearnedLevel=5;TestEqual(TEXT("Rank six requires parent half"),Child.RequiredRank(R,{Parent}),(Max+1)/2);
        Parent.LearnedLevel=(Max+1)/2-1;TestFalse(TEXT("Upper half stays locked below required parent rank"),Child.PrerequisitesMet({Parent}));
        Parent.LearnedLevel=(Max+1)/2;TestTrue(TEXT("Parent half opens full child progression"),Child.PrerequisitesMet({Parent}));
    }
    Parent.MaximumLevel=20;Parent.bRaceCore=true;Parent.LearnedLevel=1;Child.MaximumLevel=20;
    Child.LearnedLevel=4;TestTrue(TEXT("Race one permits weapon five"),Child.PrerequisitesMet({Parent}));
    Child.LearnedLevel=9;TestTrue(TEXT("Race one permits weapon ten"),Child.PrerequisitesMet({Parent}));
    Child.LearnedLevel=10;TestFalse(TEXT("Weapon eleven needs race half"),Child.PrerequisitesMet({Parent}));
    Parent.LearnedLevel=10;TestTrue(TEXT("Race ten permits weapon eleven"),Child.PrerequisitesMet({Parent}));
    Parent.bRaceCore=false;Parent.LearnedLevel=5;Child.MaximumLevel=1;Child.LearnedLevel=0;
    TestTrue(TEXT("One-rank child is learnable at predecessor quarter"),Child.PrerequisitesMet({Parent}));
    TestFalse(TEXT("Missing parent cannot bypass learning rule"),Child.PrerequisitesMet({}));
    Child.MaximumLevel=10;Child.LearnedLevel=5;Child.Name=TEXT("Testangriff");Parent.Name=TEXT("Waffentraining");
    auto* Tooltip=NewObject<UCelestSkillTooltipWidget>();Tooltip->Initialize();Tooltip->TakeWidget();
    Tooltip->Configure(Child,5,100,{Parent});
    TestTrue(TEXT("Tooltip explicitly labels the next rank"),Tooltip->PlainText().Contains(TEXT("Voraussetzungen für Stufe 6")));
    TestTrue(TEXT("Tooltip shows half-gate predecessor red"),Tooltip->PlainText().Contains(TEXT("✗ Waffentraining Stufe 10")));
    TestTrue(TEXT("Tooltip independently shows missing character level"),Tooltip->PlainText().Contains(TEXT("✗ Charakterlevel 6")));
    TestFalse(TEXT("Enough points cannot bypass character level"),Child.CanLearn(5,100));
    Parent.LearnedLevel=10;Tooltip->Configure(Child,6,100,{Parent});
    TestTrue(TEXT("Tooltip refreshes after parent upgrade"),Tooltip->PlainText().Contains(TEXT("✓ Waffentraining Stufe 10")));
    TestTrue(TEXT("Server accepts satisfied requirements"),Child.PrerequisitesMet({Parent})&&Child.CanLearn(6,100));
    TestFalse(TEXT("Points are still required"),Child.CanLearn(6,0));

    FString Path,Text;TArray<TSharedPtr<FJsonValue>> Cases;
    if(!FParse::Value(FCommandLine::Get(),TEXT("CelestLearningFixtures="),Path)||!FFileHelper::LoadFileToString(Text,*Path)
        ||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Cases))
    {AddError(TEXT("Missing full learning fixtures"));return false;}
    TestEqual(TEXT("All thirteen class catalogs supplied"),Cases.Num(),13);
    for(const auto& Value:Cases)
    {
        FString Json;FJsonSerializer::Serialize(Value->AsObject().ToSharedRef(),TJsonWriterFactory<>::Create(&Json));
        FCelestAdmission Admission;if(!CelestPlayProtocol::ParseAdmission(Json,Admission)){AddError(TEXT("Full current class admission rejected"));continue;}
        TestEqual(TEXT("All class skills parse"), Admission.Skills.Num(), 32);
        if (Admission.Character.ClassKey == TEXT("butcher"))
            TestTrue(TEXT("Butcher catalogue includes the newly available dodge roll"),
                Admission.Skills.ContainsByPredicate([](const auto& Skill) { return Skill.Number == 14; }));
        for(const auto& Skill:Admission.Skills)
        {
            TestTrue(TEXT("New prerequisite policy reaches native transport"),Skill.bFractionalPrerequisites);
            if(Skill.Number==83)
            {
                TestEqual(TEXT("Actual backend exports all sacrifice ranks"),Skill.SacrificeHealthFractions.Num(),10);
                if(Skill.SacrificeHealthFractions.Num()==10)TestEqual(TEXT("Actual max-rank sacrifice cost"),Skill.SacrificeHealthFractions[9],.005);
                if(Skill.SacrificeDamageFractions.Num()==10)TestEqual(TEXT("Actual max-rank sacrifice damage fraction"),Skill.SacrificeDamageFractions[9],.01);
            }
            for(const auto& Req:Skill.Requirements)
            {
                const auto* Source=Admission.Skills.FindByPredicate([&](const auto& S){return S.Number==Req.Number;});
                TestNotNull(TEXT("Reviewed parent is present"),Source);if(!Source)continue;
                TestEqual(TEXT("Backend threshold matches native initial threshold"),Req.Level,Skill.RequiredRank(Req,Admission.Skills));
            }
        }
    }
    return true;
}
#endif
