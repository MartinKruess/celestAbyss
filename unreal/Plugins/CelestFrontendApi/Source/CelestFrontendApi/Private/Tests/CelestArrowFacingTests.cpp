#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "CelestArrowFacing.h"
#include "CelestCharacter.h"
#include "CelestPlayerController.h"
#include "CelestPlayerState.h"
#include "CelestAncestorVisual.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/World.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FCelestArrowFacingTest,"Celest.Hunter.SmoothFacing",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FCelestArrowFacingTest::RunTest(const FString&)
{
    const double First=CelestArrowFacing::Step(0,90,1./60.);
    TestTrue(TEXT("A target switch does not snap"),First>0&&First<30);
    const double Wrapped=CelestArrowFacing::Step(179,-179,1./60.);
    TestTrue(TEXT("Crossing 180 degrees uses the short arc"),FMath::Abs(FMath::FindDeltaAngleDegrees(179,Wrapped))<1);
    double Thirty=0,OneTwenty=0;
    for(int32 I=0;I<9;++I)Thirty=CelestArrowFacing::Step(Thirty,90,1./30.);
    for(int32 I=0;I<36;++I)OneTwenty=CelestArrowFacing::Step(OneTwenty,90,1./120.);
    TestTrue(TEXT("Turn does not depend on frame rate"),FMath::Abs(Thirty-OneTwenty)<.001);
    TestTrue(TEXT("At 300ms the figure is within three degrees"),FMath::Abs(90-Thirty)<3);
    const double Retarget=CelestArrowFacing::Step(First,-90,1./60.);
    TestTrue(TEXT("Retargeting during a turn starts from its current orientation"),Retarget<First&&Retarget>-90);
    TestEqual(TEXT("Zero delta preserves orientation"),CelestArrowFacing::Step(30,90,0),30.);
    auto* W=UWorld::CreateWorld(EWorldType::Game,false);W->TimeSeconds=10;
    auto* C=W->SpawnActor<ACelestCharacter>();auto* PC=W->SpawnActor<ACelestPlayerController>();auto* S=W->SpawnActor<ACelestPlayerState>();
    PC->SetPlayerState(S);PC->Possess(C);C->SetPlayerState(S);
    S->bCharacterLoaded=true;S->Health=CelestStats::ClampVital(100,100);S->Character.ClassKey=TEXT("hunter");
    C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
    FCelestActiveBuff Buff;Buff.Number=157;Buff.Until=100;S->ActiveBuffs.Add(Buff);
    auto* Ancestors=W->SpawnActor<ACelestAncestorVisual>();Ancestors->Start(C,90);Ancestors->Tick(0);
    TArray<USkeletalMeshComponent*> Meshes;Ancestors->GetComponents(Meshes);
    const FVector Before=Meshes[0]->GetComponentLocation();
    C->MulticastArrowFacing_Implementation(C->GetActorLocation()+FVector(0,1000,0));
    TestEqual(TEXT("Multicast changes the goal without snapping the character"),C->GetActorRotation().Yaw,0.);
    C->Tick(1.f/60.f);Ancestors->Tick(1.f/60.f);
    TestTrue(TEXT("Character actually advances toward the target"),C->GetActorRotation().Yaw>0&&C->GetActorRotation().Yaw<30);
    TestTrue(TEXT("Ancestor formation follows a short arc rather than jumping sides"),FVector::Dist(Before,Meshes[0]->GetComponentLocation())<50);
    C->MulticastArrowFacing_Implementation(C->GetActorLocation());
    TestEqual(TEXT("Degenerate aim cannot replace a valid goal"),C->ArrowFacingYaw,90.);
    C->GetCharacterMovement()->Velocity=FVector(100,0,0);C->Tick(1.f/60.f);
    TestFalse(TEXT("Movement takes ownership of orientation again"),C->bArrowFacingActive);
    W->DestroyWorld(false);
    return true;
}
#endif
