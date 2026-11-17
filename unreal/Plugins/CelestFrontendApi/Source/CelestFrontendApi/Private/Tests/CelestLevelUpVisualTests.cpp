#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestLevelUpVisual.h"
#include "CelestPlayerController.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestLevelUpVisualTest,"Celest.LevelUp.Threshold",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestLevelUpVisualTest::RunTest(const FString&)
{
    TestFalse(TEXT("Small early variant remains deferred"),CelestLevelUp::ShouldCelebrate(13,14));
    TestTrue(TEXT("First large celebration is 14 to 15"),CelestLevelUp::ShouldCelebrate(14,15));
    TestTrue(TEXT("Every following level celebrates"),CelestLevelUp::ShouldCelebrate(15,16));
    TestTrue(TEXT("Quest award crossing threshold celebrates final level"),CelestLevelUp::ShouldCelebrate(13,17));
    TestFalse(TEXT("Loading same level never celebrates"),CelestLevelUp::ShouldCelebrate(45,45));
    TestFalse(TEXT("XP loss never celebrates"),CelestLevelUp::ShouldCelebrate(45,44));
    TestTrue(TEXT("Maximum level still celebrates"),CelestLevelUp::ShouldCelebrate(199,200));
    TestFalse(TEXT("Invalid level cannot celebrate"),CelestLevelUp::ShouldCelebrate(0,15));
    auto* W=UWorld::CreateWorld(EWorldType::Game,false);
    auto* PC=W->SpawnActor<ACelestPlayerController>();auto* C=W->SpawnActor<ACelestCharacter>();
    auto* State=W->SpawnActor<ACelestPlayerState>();State->SetOwner(PC);PC->Possess(C);
    FCelestAdmission Admission;Admission.State.Level=14;Admission.StatProfile.MaximumLevel=200;
    FCelestStatValue HP;HP.Key=TEXT("maxHealth");HP.Value=200;HP.bKnown=true;Admission.StatProfile.Base.Add(HP);
    FCelestStatValue MP;MP.Key=TEXT("maxMana");MP.Value=50;MP.bKnown=true;Admission.StatProfile.Base.Add(MP);
    Admission.StatProfile.ExperienceToNext.Add(14,10);Admission.StatProfile.ExperienceToNext.Add(15,10);
    Admission.StatProfile.ExperienceToNext.Add(16,10);
    Admission.StatProfile.ExperienceToNext.Add(17,10);
    State->Load(Admission);
    auto Count=[&](){int32 N=0;for(TActorIterator<ACelestLevelUpVisual> It(W);It;++It)++N;return N;};
    TestEqual(TEXT("Loading character does not play effect"),Count(),0);
    TestTrue(TEXT("Partial XP accepted"),State->GrantExperience(1));
    TestEqual(TEXT("XP without level does not play effect"),Count(),0);
    TestTrue(TEXT("Threshold XP accepted"),State->GrantExperience(9));
    TestEqual(TEXT("14 to 15 spawns one celebration"),Count(),1);
    for(TActorIterator<ACelestLevelUpVisual> It(W);It;++It)
    {
        TestTrue(TEXT("Effect replicated to recipient owner"),It->GetIsReplicated()&&It->bOnlyRelevantToOwner&&It->GetOwner()==PC);
        TestTrue(TEXT("Effect has finite cleanup time"),It->GetLifeSpan()>4.75&&It->GetLifeSpan()<5);
    }
    TestTrue(TEXT("Multi-level quest-sized award accepted"),State->GrantExperience(20));
    TestEqual(TEXT("Multi-level award shows final level once without stacked effects"),Count(),2);
    W->DestroyWorld(false);
    return true;
}
#endif
