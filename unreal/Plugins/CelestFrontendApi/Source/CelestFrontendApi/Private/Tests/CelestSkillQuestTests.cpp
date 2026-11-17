#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestPlayerState.h"
#include "CelestClassIdentity.h"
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
    for(int32 Level=1;Level<Admission.StatProfile.MaximumLevel;++Level) Admission.StatProfile.ExperienceToNext.Add(Level,100);
    Admission.State.Level=9;Admission.State.Skillpoints=50;
    Admission.Character.ClassKey=TEXT("Healer");
    for (int32 Min:{25,40,42,60})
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
    TestFalse(TEXT("Level forty alone is not advancement"),State->Character.bAdvancedClass);
    TestEqual(TEXT("Exactly forty completes specialization"),State->CompleteTestSkillQuests(),1);
    TestTrue(TEXT("Quest advances class"),State->Character.bAdvancedClass);
    TestEqual(TEXT("Advanced localized name"),CelestClasses::DisplayName(State->Character.ClassKey,true),FString(TEXT("Erzbischof")));
    TestEqual(TEXT("Only level forty unlocked, forty-two remains hidden"),State->Skills.Num(),2);
    State->Progress.Level=41; State->Progress.Experience=99; TestTrue(TEXT("Experience update applies discovery"),State->GrantExperience(1));
    TestEqual(TEXT("Forty-two discovered at forty-two"),State->Skills.Num(),3);
    State->Progress.Level=58; State->Progress.Experience=99; TestTrue(TEXT("Experience update applies discovery"),State->GrantExperience(1));
    TestEqual(TEXT("Sixty hidden at fifty-nine"),State->Skills.Num(),3);
    State->Progress.Experience=99; TestTrue(TEXT("Experience update applies discovery"),State->GrantExperience(1));
    TestEqual(TEXT("Sixty discovered on reaching sixty"),State->Skills.Num(),4);
    TestEqual(TEXT("Points unchanged"),State->Progress.Skillpoints,50);
    TestEqual(TEXT("No learned ranks granted"),State->Progress.LearnedSkills.Num(),0);
    auto* Reloaded=World->SpawnActor<ACelestPlayerState>();
    FCelestAdmission Saved=Admission; Saved.State=State->Snapshot(); Saved.State.Level=39;
    for(auto& Skill:Saved.Skills) Skill.DiscoveryLevel=Skill.MinimumCharacterLevel;
    Reloaded->Load(Saved);
    TestTrue(TEXT("Advancement survives level loss and reload"),Reloaded->Character.bAdvancedClass);
    TestEqual(TEXT("Discovered sixty remains visible after reload below forty"),Reloaded->Skills.Num(),4);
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
