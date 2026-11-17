#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestCombatRange.h"
#include "CelestCreature.h"
#include "CelestCharacter.h"
#include "CelestPlayerState.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestCombatRangeTest,"Celest.CombatRange.Surface",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestCombatRangeTest::RunTest(const FString&)
{
    auto* W=UWorld::CreateWorld(EWorldType::Game,false);
    auto* Pawn=W->SpawnActor<ACelestCharacter>(FVector(0,0,150),FRotator::ZeroRotator);
    auto* S=W->SpawnActor<ACelestPlayerState>();Pawn->SetPlayerState(S);S->Character.ClassKey=TEXT("Hunter");
    auto* Boss=W->SpawnActor<ACelestCreature>(FVector(2000,0,150),FRotator::ZeroRotator);
    Boss->InitializeCreature(1,1000,0,0);Boss->SetActorScale3D(FVector(20,2,2));
    FVector Surface;
    TestTrue(TEXT("Large boss has an actual facing collision surface"),CelestCombatRange::FacingSurface(Boss,Pawn->GetActorLocation(),Surface));
    TestTrue(TEXT("Surface is ten metres away while centre is twenty"),Surface.Equals(FVector(1000,0,150),.01));
    TestTrue(TEXT("Magic accepts ten metres to boss skin"),Pawn->ValidateMagicTarget(Boss));
    Boss->SetActorLocation(FVector(2001,0,150));
    TestFalse(TEXT("Magic rejects ten metres plus one centimetre to skin"),Pawn->ValidateMagicTarget(Boss));
    TestTrue(TEXT("Bow autoattack and skills accept the longer surface range"),Pawn->ValidateSkillTarget(Boss));
    Boss->SetActorLocation(FVector(2200,0,150));
    TestTrue(TEXT("Bow includes exactly twelve metres to boss surface"),Pawn->ValidateSkillTarget(Boss));
    Boss->SetActorLocation(FVector(2201,0,150));
    TestFalse(TEXT("Bow rejects beyond twelve metres to surface"),Pawn->ValidateSkillTarget(Boss));
    TestEqual(TEXT("Crossbow policy remains ten metres"),CelestCombatRange::Crossbow,1000.);
    S->Character.ClassKey=TEXT("healer");Boss->SetActorLocation(FVector(2200,0,150));
    TestFalse(TEXT("Magic skill does not inherit bow range"),Pawn->ValidateSkillTarget(Boss));
    Boss->SetActorLocation(FVector(2000,0,150));Pawn->SetActorLocation(FVector(4000,0,150));
    TestTrue(TEXT("Opposite side measures the facing side rather than the far face"),Pawn->ValidateMagicTarget(Boss));
    Pawn->SetActorLocation(FVector(2000,-1100,150));
    TestTrue(TEXT("Side approach uses the narrow side of the same boss"),Pawn->ValidateMagicTarget(Boss));
    Pawn->SetActorLocation(FVector(2000,-1101,150));
    TestFalse(TEXT("Side approach respects its own exact boundary"),Pawn->ValidateMagicTarget(Boss));
    Pawn->SetActorLocation(FVector(0,0,150));
    auto* Obstacle=W->SpawnActor<AActor>();auto* Box=NewObject<UBoxComponent>(Obstacle);Obstacle->SetRootComponent(Box);
    Box->InitBoxExtent(FVector(10,100,100));Box->SetCollisionProfileName(TEXT("BlockAll"));Box->RegisterComponent();Obstacle->SetActorLocation(FVector(500,0,150));
    TestFalse(TEXT("Surface distance cannot shoot through an intervening wall"),Pawn->ValidateMagicTarget(Boss));
    Obstacle->Destroy();Boss->SetActorEnableCollision(false);
    TestFalse(TEXT("Missing target collision cannot silently fall back to centre range"),Pawn->ValidateMagicTarget(Boss));
    W->DestroyWorld(false);return true;
}
#endif
