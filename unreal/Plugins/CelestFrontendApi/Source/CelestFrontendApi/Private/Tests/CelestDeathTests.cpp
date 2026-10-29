#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestPlayerState.h"
#include "CelestCharacter.h"
#include "CelestCreature.h"
#include "CelestArrowProjectile.h"
#include "CelestPlayTypes.h"
#include "CelestStatsTestData.h"
#include "Serialization/JsonSerializer.h"
#include "Engine/World.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/CharacterMovementComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestDeathStateTest,"Celest.Death.State",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestDeathStateTest::RunTest(const FString&)
{
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    auto* PS=World->SpawnActor<ACelestPlayerState>();FCelestAdmission A;TSharedPtr<FJsonObject> Json;
    FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(CelestStatsFixture()),Json);CelestStats::Parse(Json,A.StatProfile);
    A.StatProfile.ExperienceToNext={{1,1000},{2,100000},{3,200000}};A.StatProfile.SkillPointsOnReach={{2,5},{3,10}};
    A.State.Level=2;A.State.HighestLevel=2;A.State.Experience=200;A.State.Skillpoints=7;
    A.State.bHasRespawnPoint=true;A.State.RespawnPoint=FVector(50,60,150);
    PS->Load(A);PS->Health.Current=1;
    PS->ChangeHealth(-100000);
    TestTrue(TEXT("Lethal damage enters persistent death"),PS->bDead&&PS->Progress.bDead);
    TestEqual(TEXT("Penalty is 0.5 percent of level requirement"),PS->DeathExperienceLost,int64(500));
    TestEqual(TEXT("Death can lose a level"),PS->Progress.Level,1);
    TestEqual(TEXT("Debt carried into previous level"),PS->Progress.Experience,int64(700));
    TestEqual(TEXT("High-water level preserved"),PS->Progress.HighestLevel,2);
    const auto Dead=PS->Snapshot();PS->EnterDeath();PS->ChangeHealth(100);PS->RegenerateVitals();
    TestEqual(TEXT("No duplicate penalty"),PS->Progress.Experience,int64(700));TestEqual(TEXT("Ordinary healing cannot revive"),PS->Health.Current,0.);
    TestFalse(TEXT("Cannot revive before death animation plus delay"),PS->ReviveAtCheckpoint());
    auto Reload=A;Reload.State=Dead;PS->Load(Reload);
    TestTrue(TEXT("Rejoin restores death"),PS->bDead);
    TestEqual(TEXT("Rejoin keeps penalized XP"),PS->Progress.Experience,int64(700));
    TestEqual(TEXT("Rejoin skips animation wait"),PS->DeathScreenAt,0.);
    TestEqual(TEXT("Checkpoint persists"),PS->Progress.RespawnPoint,FVector(50,60,150));
    TestTrue(TEXT("Checkpoint revival succeeds"),PS->ReviveAtCheckpoint());
    TestEqual(TEXT("Revived at full HP"),PS->Health.Current,PS->Health.Maximum);
    TestFalse(TEXT("Repeated revival rejected"),PS->ReviveAtCheckpoint());
    TestTrue(TEXT("Regaining lost level succeeds"),PS->GrantExperience(300));
    TestEqual(TEXT("No repeated skillpoint award"),PS->Progress.Skillpoints,7);
    TestEqual(TEXT("Regained level"),PS->Progress.Level,2);
    PS->GrantExperience(100000);TestEqual(TEXT("New highest level still earns points"),PS->Progress.Skillpoints,17);
    A.State.Level=1;A.State.HighestLevel=1;A.State.Experience=0;PS->Load(A);PS->Health.Current=1;PS->ChangeHealth(-100000);
    TestEqual(TEXT("Level one is floor"),PS->Progress.Level,1);TestEqual(TEXT("XP never negative"),PS->Progress.Experience,int64(0));
    auto* Pawn=World->SpawnActor<ACelestCharacter>();Pawn->SetPlayerState(PS);Pawn->GetCharacterMovement()->Velocity=FVector(100,0,0);Pawn->Tick(.01f);
    TestEqual(TEXT("Dead pawn movement disabled"),Pawn->GetCharacterMovement()->MovementMode,uint8(MOVE_None));
    TestTrue(TEXT("Dead velocity stopped"),Pawn->GetVelocity().IsNearlyZero());
    World->DestroyWorld(false);return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestCreatureRespawnTest,"Celest.Death.Creature",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestCreatureRespawnTest::RunTest(const FString&)
{
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);auto* Creature=World->SpawnActor<ACelestCreature>();
    Creature->InitializeCreature(1,80,100,25);FDamageEvent Event;
    auto* Embedded=World->SpawnActor<ACelestArrowProjectile>();
    Embedded->AttachToActor(Creature,FAttachmentTransformRules::KeepWorldTransform);Embedded->SetLifeSpan(20);
    auto* GroundArrow=World->SpawnActor<ACelestArrowProjectile>();
    TestEqual(TEXT("Lethal damage capped at remaining HP"),Creature->TakeDamage(100,Event,nullptr,nullptr),80.f);
    TestTrue(TEXT("Dead creature has no collision"),Creature->bDead&&!Creature->GetActorEnableCollision());
    TestEqual(TEXT("No repeated kill while dead"),Creature->TakeDamage(100,Event,nullptr,nullptr),0.f);
    TestFalse(TEXT("Arrow stays in the visible corpse"),Embedded->IsActorBeingDestroyed());
    Creature->DespawnCorpse();
    TestTrue(TEXT("Corpse despawn removes embedded arrow before its lifetime"),Embedded->IsActorBeingDestroyed());
    TestFalse(TEXT("Arrows elsewhere are preserved"),GroundArrow->IsActorBeingDestroyed());
    auto* EarlyArrow=World->SpawnActor<ACelestArrowProjectile>();
    EarlyArrow->AttachToActor(Creature,FAttachmentTransformRules::KeepWorldTransform);
    Creature->RespawnCreature();TestTrue(TEXT("Respawn restores a living creature"),Creature->IsAlive()&&Creature->GetActorEnableCollision());
    TestTrue(TEXT("Early respawn also cleans embedded arrows"),EarlyArrow->IsActorBeingDestroyed());
    TestEqual(TEXT("Respawn full HP"),Creature->Health,Creature->MaxHealth);
    Creature->TakeDamage(100,Event,nullptr,nullptr);TestTrue(TEXT("Next life can die normally"),Creature->bDead);
    World->DestroyWorld(false);return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestDeathProtocolTest,"Celest.Death.Persistence",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestDeathProtocolTest::RunTest(const FString&)
{
    const FString Lease=FString::ChrN(43,'x');
    const FString Json=FString::Printf(TEXT(R"({"playSessionId":"%s","sequence":0,"character":{"_id":"0123456789abcdef01234567","charName":"DeadFixture","class":"Hunter","race":"Human","server":"Asgard","level":1,"highestLevel":2,"experience":700,"skillpoints":7,"moral":0,"position":"1,2,150","isDead":true,"currentHealth":0,"currentMana":20,"respawnPoint":[50,60,150]},"skillCatalog":[],"statProfile":%s})"),*Lease,*CelestStatsFixture());
    FCelestAdmission A;TestTrue(TEXT("Saved corpse admission parses"),CelestPlayProtocol::ParseAdmission(Json,A));
    TestTrue(TEXT("Death remains explicit in admission"),A.State.bDead);
    TestEqual(TEXT("High-water level parses"),A.State.HighestLevel,2);
    FString Saved;TestTrue(TEXT("Dead snapshot serializes"),CelestPlayProtocol::SaveBody(Lease,1,TEXT("death-save-fixture-001"),true,A.State,Saved));
    TSharedPtr<FJsonObject> SavedJson;FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Saved),SavedJson);
    TestTrue(TEXT("Explicit death saved"),SavedJson.IsValid()&&SavedJson->GetObjectField(TEXT("state"))->GetBoolField(TEXT("isDead")));
    TestTrue(TEXT("Checkpoint saved"),Saved.Contains(TEXT("\"respawnPoint\"")));
    TestFalse(TEXT("Dead admission with positive HP rejected"),CelestPlayProtocol::ParseAdmission(Json.Replace(TEXT("\"currentHealth\":0"),TEXT("\"currentHealth\":1")),A));
    TestFalse(TEXT("Invalid checkpoint rejected"),CelestPlayProtocol::ParseAdmission(Json.Replace(TEXT("[50,60,150]"),TEXT("[50,60]")),A));
    return true;
}
#endif
