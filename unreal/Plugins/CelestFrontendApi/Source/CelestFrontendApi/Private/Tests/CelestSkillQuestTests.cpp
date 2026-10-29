#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestPlayerState.h"
#include "CelestStatsTestData.h"
#include "Serialization/JsonSerializer.h"
#include "Engine/World.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestSkillQuestTest,"Celest.SkillQuests.Completion",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestSkillQuestTest::RunTest(const FString&)
{
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    auto* State=World->SpawnActor<ACelestPlayerState>();
    FCelestAdmission Admission;TSharedPtr<FJsonObject> Json;
    FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(CelestStatsFixture()),Json);
    TestTrue(TEXT("Fixture profile parses"),CelestStats::Parse(Json,Admission.StatProfile));
    Admission.State.Level=9;Admission.State.Skillpoints=50;
    for (int32 Min:{25,42,60})
    {
        FCelestSkillSummary S;S.Number=Min;S.MinimumCharacterLevel=Min;S.DiscoveryLevel=-1;
        S.LearnedLevel=0;S.bLearnedLevelKnown=true;Admission.Skills.Add(S);
    }
    State->Load(Admission);
    TestTrue(TEXT("Character loaded"),State->bCharacterLoaded);
    TestEqual(TEXT("Below ten does not complete"),State->CompleteTestSkillQuests(),0);
    State->Progress.Level=10;
    TestEqual(TEXT("Exactly ten completes foundation"),State->CompleteTestSkillQuests(),1);
    TestEqual(TEXT("Foundation reveals tier even before learning level"),State->Skills.Num(),1);
    TestEqual(TEXT("Revealed skill remains unlearned"),State->Skills[0].LearnedLevel,0);
    TestEqual(TEXT("Repeated use grants nothing"),State->CompleteTestSkillQuests(),0);
    State->Progress.Level=39;
    TestEqual(TEXT("Below forty cannot complete specialization"),State->CompleteTestSkillQuests(),0);
    State->Progress.Level=40;
    TestEqual(TEXT("Exactly forty completes specialization"),State->CompleteTestSkillQuests(),1);
    TestEqual(TEXT("Confirmed rank-42 discovery exception retained"),State->Skills.Num(),2);
    TestEqual(TEXT("Points unchanged"),State->Progress.Skillpoints,50);
    TestEqual(TEXT("No learned ranks granted"),State->Progress.LearnedSkills.Num(),0);
    FString Body;
    TestTrue(TEXT("Both quest markers serialize"),CelestPlayProtocol::SaveBody(FString::ChrN(43,'x'),1,TEXT("quest-fixture-0001"),false,State->Snapshot(),Body));
    TestTrue(TEXT("Foundation saved"),Body.Contains(TEXT("foundation")));
    TestTrue(TEXT("Specialization saved"),Body.Contains(TEXT("specialization")));
    auto* Fresh=World->SpawnActor<ACelestPlayerState>();Admission.State.Level=40;Fresh->Load(Admission);
    TestEqual(TEXT("New character can complete both in one interaction"),Fresh->CompleteTestSkillQuests(),2);
    auto* NewCharacter=World->SpawnActor<ACelestPlayerState>();Admission.State.Level=1;NewCharacter->Load(Admission);
    TestEqual(TEXT("Other characters do not inherit completion"),NewCharacter->Progress.CompletedSkillQuests.Num(),0);
    State->Health.Current=0;State->Progress.CompletedSkillQuests.Reset();
    TestEqual(TEXT("Dead character cannot complete"),State->CompleteTestSkillQuests(),0);
    World->DestroyWorld(false);return true;
}
#endif
