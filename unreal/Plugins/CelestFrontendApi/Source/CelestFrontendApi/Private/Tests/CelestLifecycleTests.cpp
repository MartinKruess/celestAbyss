#include "CelestGameMode.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestMagicProjectile.h"
#include "CelestTrainingTarget.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"
#include "GameFramework/DefaultPawn.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "CelestStorageWatchdog.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestStorageWatchdogTest,"Celest.FrontendApi.StorageWatchdog",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCelestStorageWatchdogTest::RunTest(const FString&)
{
    FCelestStorageWatchdog Outage; Outage.Probe(false,0);
    TestEqual(TEXT("A transient outage does not start a countdown"),Outage.Tick(119),-1);
    TestEqual(TEXT("Two minutes without writes starts a two-minute warning"),Outage.Tick(120),120);
    TestEqual(TEXT("Countdown reaches its last second"),Outage.Tick(239),1);
    TestEqual(TEXT("Announced deadline requests the controlled restart"),Outage.Tick(240),0);
    FCelestStorageWatchdog Recovery; Recovery.Probe(false,0);Recovery.Probe(true,119);
    TestEqual(TEXT("Recovery before the threshold avoids a restart"),Recovery.Tick(240),-1);
    FCelestStorageWatchdog Partial;const FGuid Bad=FGuid::NewGuid(),Good=FGuid::NewGuid();Partial.Save(Bad,false,true,0);
    for (int32 Now=30;Now<=90;Now+=30) { Partial.Save(Good,true,false,Now);TestEqual(TEXT("Transient per-character failure gets a grace period"),Partial.Tick(Now),-1); }
    Partial.Save(Good,true,false,120);
    TestEqual(TEXT("Other character saves cannot hide a persistent failure"),Partial.Tick(120),120);
    TestEqual(TEXT("Per-character failure reaches controlled shutdown"),Partial.Tick(240),0);
    FCelestStorageWatchdog Healed;Healed.Save(Bad,false,true,0);Healed.Save(Bad,true,false,119);
    TestEqual(TEXT("Only the affected character success clears its failure"),Healed.Tick(240),-1);
    FCelestStorageWatchdog Invalid;Invalid.Save(Bad,false,false,0);
    TestEqual(TEXT("Permanent save rejection starts bounded shutdown immediately"),Invalid.Tick(0),120);
    TestEqual(TEXT("Permanent rejection never hangs departure indefinitely"),Invalid.Tick(120),0);
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestLifecycleTest,"Celest.FrontendApi.ServerLogout",EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FCelestLifecycleTest::RunTest(const FString&)
{
    auto* World=UWorld::CreateWorld(EWorldType::Game,false);
    auto* Instance=NewObject<UGameInstance>(); World->SetGameInstance(Instance);
    auto* Mode=World->SpawnActor<ACelestGameMode>();
    auto* Controller=World->SpawnActor<ACelestPlayerController>();
    auto* State=World->SpawnActor<ACelestPlayerState>();Controller->SetPlayerState(State);
    State->bCharacterLoaded=true;State->Health.Current=350;
    auto* Pawn=World->SpawnActor<ADefaultPawn>();Controller->Possess(Pawn);
    auto* Projectile=World->SpawnActor<ACelestMagicProjectile>();Projectile->SetOwner(Pawn);
    FCelestGameConnection Record;Record.Handle=FGuid::NewGuid();Mode->Connections.Add(Controller,Record);
    // Simulate a client that never acknowledges or follows the return-to-menu RPC.
    Mode->EndParticipation(Controller,true,false,TEXT(""),false);
    TestNull(TEXT("Server has unpossessed the pawn without client cooperation"),Controller->GetPawn());
    TestTrue(TEXT("World pawn is destroyed on the server"),Pawn->IsActorBeingDestroyed());
    TestFalse(TEXT("Already launched projectile may finish after departure"),Projectile->IsActorBeingDestroyed());
    TestFalse(TEXT("Player state no longer authorizes gameplay"),State->bCharacterLoaded);
    TestTrue(TEXT("This connection cannot submit a new admission"),Controller->HasEndedGameSession());
    TestFalse(TEXT("Game connection removed immediately"),Mode->Connections.Contains(Controller));
    const int32 OriginalMode=State->Progress.ToolbarSettings.Mode;
    Controller->ServerSetToolbarSettings_Implementation((OriginalMode+1)%4,false);
    TestEqual(TEXT("Late toolbar RPC cannot mutate an unloaded character"),State->Progress.ToolbarSettings.Mode,OriginalMode);
    auto* Target=World->SpawnActor<ACelestTrainingTarget>();
    const FString OldCommand=FCommandLine::Get();FCommandLine::Append(TEXT(" -CelestInventoryTestPickups"));
    Controller->ServerTrainingAttack_Implementation(Target,false);
    FCommandLine::Set(*OldCommand);
    TestEqual(TEXT("Late attack RPC cannot damage another actor"),Target->Hits.Count,0);
    Mode->Disconnect(Controller); // Repeated cleanup must be harmless.
    World->DestroyWorld(false);
    return true;
}
#endif
